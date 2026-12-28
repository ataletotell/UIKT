// Fill out your copyright notice in the Description page of Project Settings.

#include "ELMTFocusPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SNullWidget.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"

TSharedRef<SWidget> UELMTFocusPanel::RebuildWidget()
{
	// UContentWidget has no Slate widget of its own. Host the content in an SBox, as UNamedSlot does.
	MyBox = SNew(SBox);
	if (UWidget* Content = GetContent())
	{
		MyBox->SetContent(Content->TakeWidget());
	}
	return MyBox.ToSharedRef();
}

void UELMTFocusPanel::OnSlotAdded(UPanelSlot* InSlot)
{
	if (MyBox.IsValid() && InSlot->Content)
	{
		MyBox->SetContent(InSlot->Content->TakeWidget());
	}
}

void UELMTFocusPanel::OnSlotRemoved(UPanelSlot* InSlot)
{
	if (MyBox.IsValid())
	{
		MyBox->SetContent(SNullWidget::NullWidget);
	}
}

void UELMTFocusPanel::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyBox.Reset();
}

void UELMTFocusPanel::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyNavigationRules();
}

UWidget* UELMTFocusPanel::GetDesiredFocusTarget() const
{
	if (UWidget* Content = GetContent())
	{
		UWidget* First = FindFirstFocusable(Content);
		return First ? First : Content;
	}
	return const_cast<UELMTFocusPanel*>(this);
}

void UELMTFocusPanel::FocusFirstChild()
{
	if (UWidget* Target = GetDesiredFocusTarget())
	{
		Target->SetFocus();
	}
}

UWidget* UELMTFocusPanel::FindFirstFocusable(UWidget* Root)
{
	if (!Root || !Root->GetIsEnabled()) return nullptr;

	const ESlateVisibility Vis = Root->GetVisibility();
	if (Vis == ESlateVisibility::Collapsed || Vis == ESlateVisibility::Hidden) return nullptr;

	const TSharedPtr<SWidget> Slate = Root->GetCachedWidget();
	if (Slate.IsValid() && Slate->SupportsKeyboardFocus()) return Root;

	if (const UUserWidget* User = Cast<UUserWidget>(Root))
	{
		return User->WidgetTree ? FindFirstFocusable(User->WidgetTree->RootWidget) : nullptr;
	}
	if (const UPanelWidget* Panel = Cast<UPanelWidget>(Root))
	{
		for (int32 i = 0; i < Panel->GetChildrenCount(); ++i)
		{
			if (UWidget* Found = FindFirstFocusable(Panel->GetChildAt(i))) return Found;
		}
	}
	return nullptr;
}

void UELMTFocusPanel::ApplyNavigationRules()
{
	if (!bContainFocus) return;
	SetNavigationRuleBase(EUINavigation::Up,    EUINavigationRule::Stop);
	SetNavigationRuleBase(EUINavigation::Down,  EUINavigationRule::Stop);
	SetNavigationRuleBase(EUINavigation::Left,  EUINavigationRule::Stop);
	SetNavigationRuleBase(EUINavigation::Right, EUINavigationRule::Stop);
}
