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

	void PressKey(const FKey& Key, bool bRepeat = false)
	{
		FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(Key, FModifierKeysState(), 0, bRepeat, 0, 0));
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
		PressKey(EKeys::Escape, true);
		TestEqual(TEXT("a held Back does not fire OnBackRequested again"), F->Modal->BackCount, 2);
		F->Modal->OnBackRequested.Clear();
		PressKey(EKeys::Escape, true);
		TestTrue(TEXT("a held Back does not close the modal"), F->Modal->IsOpen());
		TestEqual(TEXT("a held Back does not cancel"), F->Modal->CancelCount, 0);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELMTModalChainTest, "UIKT.Modal.ChainedModalKeepsFocus", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FELMTModalChainTest::RunTest(const FString&)
{
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!TestNotNull(TEXT("game world"), World)) return false;
	UELMTTestScreen* Screen = CreateWidget<UELMTTestScreen>(World);
	Screen->AddToRoot();
	UVerticalBox* Root = Screen->WidgetTree->ConstructWidget<UVerticalBox>();
	Screen->WidgetTree->RootWidget = Root;
	UELMTButton* Under = Screen->WidgetTree->ConstructWidget<UELMTButton>();
	Root->AddChild(Under);
	UELMTTestModal* M[2]; UELMTButton* B[2];
	for (int32 i = 0; i < 2; ++i)
	{
		M[i] = Screen->WidgetTree->ConstructWidget<UELMTTestModal>();
		UVerticalBox* Body = M[i]->WidgetTree->ConstructWidget<UVerticalBox>();
		M[i]->WidgetTree->RootWidget = Body;
		B[i] = M[i]->WidgetTree->ConstructWidget<UELMTButton>();
		Body->AddChild(B[i]);
		M[i]->SetVisibility(ESlateVisibility::Collapsed);
		Root->AddChild(M[i]);
	}
	M[0]->Next = M[1];
	M[0]->OnConfirmed.AddDynamic(M[0], &UELMTTestModal::OpenNext);
	Screen->AddToViewport();
	auto Focused = [](UWidget* W) { return W->GetCachedWidget().IsValid() && FSlateApplication::Get().GetUserFocusedWidget(0) == W->GetCachedWidget(); };
	auto Step = [](TFunction<void()> Fn) { ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Fn] { Fn(); return true; })); ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(0.5f)); };
	UELMTTestModal* M0 = M[0]; UELMTTestModal* M1 = M[1]; UELMTButton* B0 = B[0]; UELMTButton* B1 = B[1];
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(1.f));
	Step([=] { Under->SetFocus(); });
	Step([=] { M0->Open(); });
	Step([=, this] { TestTrue(TEXT("first modal has focus"), Focused(B0)); M0->Confirm(); });
	Step([=, this]
	{
		TestFalse(TEXT("first modal closed"), M0->IsOpen());
		TestTrue(TEXT("second modal open"), M1->IsOpen());
		TestTrue(TEXT("second modal keeps focus"), Focused(B1));
		TestFalse(TEXT("focus is not on the widget under the modals"), Focused(Under));
		M1->Close();
	});
	Step([=, this]
	{
		TestTrue(TEXT("focus returns to the screen after the second modal"), Focused(Under));
		Screen->RemoveFromParent(); Screen->RemoveFromRoot();
	});
	return true;
}

#endif
