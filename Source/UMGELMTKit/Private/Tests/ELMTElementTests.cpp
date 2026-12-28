#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ELMTButton.h"
#include "ELMTFocusPanel.h"
#include "Components/Image.h"
#include "Components/VerticalBox.h"
#include "Widgets/SBoxPanel.h"
#include "ELMTProgressBar.h"
#include "ELMTTabBar.h"
#include "ELMTTestScreen.h"
#include "Widgets/Input/SButton.h"

#define ELMT_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELMTMeterFillTest, "UIKT.Meter.FillColorAppliedOnce", ELMT_TEST_FLAGS)

bool FELMTMeterFillTest::RunTest(const FString&)
{
	UELMTProgressBarStyle* StyleCDO = GetMutableDefault<UELMTProgressBarStyle>();
	const FProgressBarStyle Saved = StyleCDO->Style;
	const FLinearColor Token(0.5f, 0.25f, 0.75f, 1.f);
	StyleCDO->Style.FillImage.TintColor = FSlateColor(Token);

	UELMTProgressBar* Bar = NewObject<UELMTProgressBar>();
	Bar->ProgressBarStyle = UELMTProgressBarStyle::StaticClass();
	Bar->SynchronizeProperties();

	// SProgressBar multiplies FillColorAndOpacity by the brush tint.
	const FLinearColor Drawn = Bar->GetFillColorAndOpacity() * Bar->GetWidgetStyle().FillImage.TintColor.GetSpecifiedColor();
	TestEqual(TEXT("drawn fill colour"), Drawn, Token);

	StyleCDO->Style = Saved;
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELMTTabClickTest, "UIKT.Tabs.ClickSelects", ELMT_TEST_FLAGS)

bool FELMTTabClickTest::RunTest(const FString&)
{
	UELMTTabBar* Bar = NewObject<UELMTTabBar>();
	TArray<UELMTButton*> Tabs;
	for (int32 i = 0; i < 3; ++i)
	{
		Tabs.Add(NewObject<UELMTButton>(Bar));
		Bar->AddChild(Tabs.Last());
	}
	const TSharedRef<SWidget> Root = Bar->TakeWidget();

	auto Click = [](UELMTButton* Button) { StaticCastSharedRef<SButton>(Button->TakeWidget())->SimulateClick(); };

	Click(Tabs[1]);
	TestEqual(TEXT("active tab after click on tab 1"), Bar->GetActiveTabIndex(), 1);
	TestTrue(TEXT("tab 1 Selected"), Tabs[1]->HasStateFlag(EELMTState::Selected));
	TestFalse(TEXT("tab 0 not Selected"), Tabs[0]->HasStateFlag(EELMTState::Selected));

	Click(Tabs[2]);
	TestEqual(TEXT("active tab after click on tab 2"), Bar->GetActiveTabIndex(), 2);
	TestTrue(TEXT("tab 2 Selected"), Tabs[2]->HasStateFlag(EELMTState::Selected));
	TestFalse(TEXT("tab 1 cleared"), Tabs[1]->HasStateFlag(EELMTState::Selected));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELMTFocusPanelContentTest, "UIKT.FocusPanel.ShowsContentAndTargetsFirstFocusable", ELMT_TEST_FLAGS)

bool FELMTFocusPanelContentTest::RunTest(const FString&)
{
	UELMTFocusPanel* Panel = NewObject<UELMTFocusPanel>();
	UVerticalBox* Box = NewObject<UVerticalBox>(Panel);
	UELMTButton* Button = NewObject<UELMTButton>(Panel);
	Box->AddChild(Button);
	Panel->SetContent(Box);

	const TSharedRef<SWidget> Root = Panel->TakeWidget();
	const TSharedRef<SWidget> BoxWidget = Box->TakeWidget();
	TestTrue(TEXT("content widget is inside the panel widget"), BoxWidget->GetParentWidget().IsValid());
	TestTrue(TEXT("focus target is the button"), Panel->GetDesiredFocusTarget() == Button);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELMTButtonColorTest, "UIKT.Button.StyleColors", ELMT_TEST_FLAGS)

bool FELMTButtonColorTest::RunTest(const FString&)
{
	UELMTButtonStyle* Style = GetMutableDefault<UELMTTestButtonStyle>();

	UELMTButton* Untouched = NewObject<UELMTButton>();
	const FLinearColor Before = Untouched->GetStyle().Normal.TintColor.GetSpecifiedColor();
	Style->bUseStyleColors = false;
	Untouched->ButtonStyle = UELMTTestButtonStyle::StaticClass();
	Untouched->SynchronizeProperties();
	TestEqual(TEXT("bUseStyleColors false keeps the brush colour"), Untouched->GetStyle().Normal.TintColor.GetSpecifiedColor(), Before);

	Style->bUseStyleColors = true;
	Style->NormalColor = FLinearColor::Red;
	Style->HoverColor = FLinearColor::Green;
	Style->PressColor = FLinearColor::Blue;
	Style->DisabledColor = FLinearColor::Gray;
	Style->CornerRadii = FVector4(4, 4, 4, 4);
	Style->ContentPadding = FMargin(8.f, 4.f);
	UELMTButton* Button = NewObject<UELMTButton>();
	Button->ButtonStyle = UELMTTestButtonStyle::StaticClass();
	Button->SynchronizeProperties();
	const FButtonStyle Applied = Button->GetStyle();
	TestEqual(TEXT("normal"), Applied.Normal.TintColor.GetSpecifiedColor(), FLinearColor::Red);
	TestEqual(TEXT("hover"), Applied.Hovered.TintColor.GetSpecifiedColor(), FLinearColor::Green);
	TestEqual(TEXT("press"), Applied.Pressed.TintColor.GetSpecifiedColor(), FLinearColor::Blue);
	TestEqual(TEXT("disabled"), Applied.Disabled.TintColor.GetSpecifiedColor(), FLinearColor::Gray);
	TestEqual(TEXT("corner radius"), Applied.Normal.OutlineSettings.CornerRadii, Style->CornerRadii);
	TestTrue(TEXT("padding"), Applied.NormalPadding == Style->ContentPadding);

	Style->bUseStyleColors = false;
	return true;
}

// The Tas tab bar layout: a glyph, three tab buttons, a glyph.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELMTTabDecorationTest, "UIKT.Tabs.IgnoresNonButtonChildren", ELMT_TEST_FLAGS)

bool FELMTTabDecorationTest::RunTest(const FString&)
{
	UELMTTabBar* Bar = NewObject<UELMTTabBar>();
	TArray<UELMTButton*> Tabs;
	Bar->AddChild(NewObject<UImage>(Bar));
	for (int32 i = 0; i < 3; ++i)
	{
		Tabs.Add(NewObject<UELMTButton>(Bar));
		Bar->AddChild(Tabs.Last());
	}
	Bar->AddChild(NewObject<UImage>(Bar));
	const TSharedRef<SWidget> Root = Bar->TakeWidget();

	TestEqual(TEXT("tab count"), Bar->GetTabCount(), 3);
	StaticCastSharedRef<SButton>(Tabs[2]->TakeWidget())->SimulateClick();
	TestEqual(TEXT("index of the third tab button"), Bar->GetActiveTabIndex(), 2);
	Bar->SelectNext();
	TestEqual(TEXT("SelectNext wraps to the first tab"), Bar->GetActiveTabIndex(), 0);
	TestTrue(TEXT("first tab Selected"), Tabs[0]->HasStateFlag(EELMTState::Selected));
	TestFalse(TEXT("third tab cleared"), Tabs[2]->HasStateFlag(EELMTState::Selected));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELMTTabRemoveTest, "UIKT.Tabs.TabRemoveKeepsOneSelected", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FELMTTabRemoveTest::RunTest(const FString&)
{
	for (const int32 RemoveIndex : { 0, 1 })
	{
		UELMTTabBar* Bar = NewObject<UELMTTabBar>();
		TArray<UELMTButton*> Tabs;
		for (int32 i = 0; i < 3; ++i) { Tabs.Add(NewObject<UELMTButton>(Bar)); Bar->AddChild(Tabs.Last()); }
		const TSharedRef<SWidget> Root = Bar->TakeWidget();
		Bar->SelectTab(1);
		Bar->RemoveChild(Tabs[RemoveIndex]);
		Tabs.RemoveAt(RemoveIndex);
		int32 Selected = INDEX_NONE;
		for (int32 i = 0; i < Tabs.Num(); ++i) if (Tabs[i]->HasStateFlag(EELMTState::Selected)) Selected = i;
		TestEqual(FString::Printf(TEXT("removed %d: Selected flag matches ActiveTabIndex"), RemoveIndex), Selected, Bar->GetActiveTabIndex());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELMTTabFollowTest, "UIKT.Tabs.TabIndexFollowsActiveTab", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FELMTTabFollowTest::RunTest(const FString&)
{
	UELMTTabBar* Bar = NewObject<UELMTTabBar>();
	UELMTTestTabListener* Listener = NewObject<UELMTTestTabListener>();
	Bar->OnTabChanged.AddDynamic(Listener, &UELMTTestTabListener::CountChanged);
	const TSharedRef<SWidget> Root = Bar->TakeWidget();
	TArray<UELMTButton*> Tabs;
	Bar->AddChild(NewObject<UImage>(Bar));
	for (int32 i = 0; i < 3; ++i) { Tabs.Add(NewObject<UELMTButton>(Bar)); Bar->AddChild(Tabs.Last()); }
	TestEqual(TEXT("building a bar does not broadcast"), Listener->ChangedCount, 0);
	Bar->SelectTab(1);
	Listener->ChangedCount = 0;

	Bar->RemoveChild(Tabs[0]);
	TestEqual(TEXT("remove before: index follows"), Bar->GetActiveTabIndex(), 0);
	TestEqual(TEXT("no broadcast while the active tab stays"), Listener->ChangedCount, 0);
	Bar->RemoveChild(Tabs[1]);
	TestEqual(TEXT("remove active: one broadcast"), Listener->ChangedCount, 1);
	TestTrue(TEXT("remove active: next tab Selected"), Tabs[2]->HasStateFlag(EELMTState::Selected));
	Bar->ClearChildren();
	TestEqual(TEXT("empty bar index"), Bar->GetActiveTabIndex(), 0);
	return true;
}

#endif
