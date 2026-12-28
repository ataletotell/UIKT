#include "ELMTTestScreen.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Framework/Application/SlateApplication.h"
#include "Tests/AutomationCommon.h"

namespace
{
	struct FModalFixture
	{
		UELMTTestScreen* Screen = nullptr;
		UELMTButton* Under = nullptr;
		UELMTTestModal* Modal = nullptr;
		UELMTButton* First = nullptr;
	};

	void PressKey(const FKey& Key)
	{
		FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(Key, FModifierKeysState(), 0, false, 0, 0));
		FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(Key, FModifierKeysState(), 0, false, 0, 0));
	}

	bool HasFocus(UWidget* Widget)
	{
		return Widget->GetCachedWidget().IsValid() && FSlateApplication::Get().GetUserFocusedWidget(0) == Widget->GetCachedWidget();
	}
}

// Needs a game viewport: run with -game.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELMTModalTest, "UIKT.Modal.OpenCloseBack", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FELMTModalTest::RunTest(const FString&)
{
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!TestNotNull(TEXT("game world"), World)) return false;

	const TSharedRef<FModalFixture> F = MakeShared<FModalFixture>();
	F->Screen = CreateWidget<UELMTTestScreen>(World);
	F->Screen->AddToRoot();
	UVerticalBox* Root = F->Screen->WidgetTree->ConstructWidget<UVerticalBox>();
	F->Screen->WidgetTree->RootWidget = Root;
	F->Under = F->Screen->WidgetTree->ConstructWidget<UELMTButton>();
	Root->AddChild(F->Under);

	F->Modal = F->Screen->WidgetTree->ConstructWidget<UELMTTestModal>();
	UVerticalBox* Body = F->Modal->WidgetTree->ConstructWidget<UVerticalBox>();
	F->Modal->WidgetTree->RootWidget = Body;
	F->First = F->Modal->WidgetTree->ConstructWidget<UELMTButton>();
	Body->AddChild(F->First);
	Body->AddChild(F->Modal->WidgetTree->ConstructWidget<UELMTButton>());
	F->Modal->SetVisibility(ESlateVisibility::Collapsed);
	Root->AddChild(F->Modal);
	F->Modal->OnCancelled.AddDynamic(F->Modal, &UELMTTestModal::CountCancel);
	F->Modal->OnConfirmed.AddDynamic(F->Modal, &UELMTTestModal::CountConfirm);
	F->Screen->AddToViewport();

	auto Step = [this](TFunction<void()> Fn)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Fn] { Fn(); return true; }));
		ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(0.5f));
	};

	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(1.f));
	Step([F] { F->Under->SetFocus(); });
	Step([this, F]
	{
		TestTrue(TEXT("a collapsed modal does not take focus when the screen opens"), HasFocus(F->Under));
		TestFalse(TEXT("closed before Open"), F->Modal->IsOpen());
		F->Modal->Open();
	});
	Step([this, F]
	{
		TestTrue(TEXT("open"), F->Modal->IsOpen());
		TestTrue(TEXT("Open focuses the first button in a box"), HasFocus(F->First));
		F->Modal->OnBackRequested.AddDynamic(F->Modal, &UELMTTestModal::CountBack);
		PressKey(EKeys::Escape);
		PressKey(EKeys::Gamepad_FaceButton_Right);
	});
	Step([this, F]
	{
		TestEqual(TEXT("OnBackRequested fired for Escape and gamepad B"), F->Modal->BackCount, 2);
		TestTrue(TEXT("a bound Back leaves the close to the owner"), F->Modal->IsOpen());
		F->Modal->Close();
	});
	Step([this, F]
	{
		TestFalse(TEXT("closed"), F->Modal->IsOpen());
		TestNotNull(TEXT("Close keeps the modal in its parent"), F->Modal->GetParent());
		TestTrue(TEXT("Close gives focus back"), HasFocus(F->Under));
		F->Modal->Open();
	});
	Step([this, F]
	{
		TestTrue(TEXT("focus again after reopen"), HasFocus(F->First));
		F->Modal->OnBackRequested.Clear();
		PressKey(EKeys::Escape);
	});
	Step([this, F]
	{
		TestFalse(TEXT("unbound Back closes"), F->Modal->IsOpen());
		TestEqual(TEXT("unbound Back cancels"), F->Modal->CancelCount, 1);
		TestNotNull(TEXT("Cancel keeps the modal in its parent"), F->Modal->GetParent());
		F->Modal->Open();
		F->Modal->Confirm();
		TestEqual(TEXT("OnConfirmed"), F->Modal->ConfirmCount, 1);
		TestFalse(TEXT("Confirm closes"), F->Modal->IsOpen());
		TestNotNull(TEXT("Confirm keeps the modal in its parent"), F->Modal->GetParent());
		F->Screen->RemoveFromParent();
		F->Screen->RemoveFromRoot();
	});
	return true;
}

#endif
