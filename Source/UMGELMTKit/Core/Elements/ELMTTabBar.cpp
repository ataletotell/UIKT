// Fill out your copyright notice in the Description page of Project Settings.

#include "ELMTTabBar.h"
#include "Components/HorizontalBoxSlot.h"
#include "ELMTButton.h"

void UELMTTabClickProxy::HandleClicked()
{
	if (TabBar && Button)
	{
		TabBar->SelectTab(TabBar->GetTabIndex(Button));
	}
}

TSharedRef<SWidget> UELMTTabBar::RebuildWidget()
{
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	// Children loaded with the asset do not pass through OnSlotAdded.
	BindTabButtons();
	RefreshSelection();
	return Result;
}

void UELMTTabBar::OnSlotAdded(UPanelSlot* InSlot)
{
	Super::OnSlotAdded(InSlot);
	BindTabButtons();
	RefreshSelection();
}

void UELMTTabBar::OnSlotRemoved(UPanelSlot* InSlot)
{
	if (UELMTButton* Button = InSlot ? Cast<UELMTButton>(InSlot->Content) : nullptr)
	{
		for (int32 i = ClickProxies.Num() - 1; i >= 0; --i)
		{
			if (ClickProxies[i] && ClickProxies[i]->Button == Button)
			{
				Button->OnClicked.RemoveDynamic(ClickProxies[i].Get(), &UELMTTabClickProxy::HandleClicked);
				ClickProxies.RemoveAt(i);
				Button->SetStateFlag(EELMTState::Selected, false);
			}
		}
	}
	Super::OnSlotRemoved(InSlot);
	FollowActiveTab();
}

void UELMTTabBar::FollowActiveTab()
{
	bool bActiveRemoved = false;
	const UWidget* Previous = SelectedTab.Get();
	// An index that was written directly since the last refresh is kept as it is.
	if (!IsDesignTime() && Previous && ActiveTabIndex == SelectedIndex)
	{
		if (Previous->GetParent() != this)
		{
			const int32 Count = GetTabCount();
			ActiveTabIndex = FMath::Clamp(ActiveTabIndex, 0, FMath::Max(Count - 1, 0));
			bActiveRemoved = Count > 0;
		}
		else if (const int32 Index = GetTabIndex(Previous); Index != INDEX_NONE)
		{
			ActiveTabIndex = Index;
		}
	}
	if (bActiveRemoved)
	{
		OnTabChanged.Broadcast(ActiveTabIndex);
	}
	RefreshSelection();
}

void UELMTTabBar::BindTabButtons()
{
	// A binding made in the designer would be written into the widget asset.
	if (IsDesignTime()) return;

	for (int32 i = 0; i < GetChildrenCount(); ++i)
	{
		UELMTButton* Button = Cast<UELMTButton>(GetChildAt(i));
		if (!Button || ClickProxies.ContainsByPredicate([Button](const UELMTTabClickProxy* P) { return P && P->Button == Button; }))
		{
			continue;
		}
		UELMTTabClickProxy* Proxy = NewObject<UELMTTabClickProxy>(this, NAME_None, RF_Transient);
		Proxy->TabBar = this;
		Proxy->Button = Button;
		Button->OnClicked.AddDynamic(Proxy, &UELMTTabClickProxy::HandleClicked);
		ClickProxies.Add(Proxy);
	}
}

void UELMTTabBar::RefreshSelection()
{
	const TArray<UWidget*> Tabs = GetTabs();
	SelectedTab = Tabs.IsValidIndex(ActiveTabIndex) ? Tabs[ActiveTabIndex] : nullptr;
	SelectedIndex = ActiveTabIndex;
	for (int32 i = 0; i < Tabs.Num(); ++i)
	{
		if (UELMTButton* Button = Cast<UELMTButton>(Tabs[i]))
		{
			Button->SetStateFlag(EELMTState::Selected, i == ActiveTabIndex);
		}
	}
}

void UELMTTabBar::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	// Ensure active index is clamped to valid range on property sync
	int32 Count = GetTabCount();
	if (Count > 0)
	{
		int32 Clamped = FMath::Clamp(ActiveTabIndex, 0, Count - 1);
		if (Clamped != ActiveTabIndex)
		{
			ActiveTabIndex = Clamped;
			OnTabChanged.Broadcast(ActiveTabIndex);
		}
	}
	RefreshSelection();
}

void UELMTTabBar::SelectTab(int32 Index)
{
	int32 Count = GetTabCount();
	if (Count == 0) return;

	int32 ClampedIndex = FMath::Clamp(Index, 0, Count - 1);
	if (ClampedIndex == ActiveTabIndex)
	{
		RefreshSelection();
		return;
	}

	ActiveTabIndex = ClampedIndex;
	OnTabChanged.Broadcast(ActiveTabIndex);
	// After the broadcast: a handler can veto by writing ActiveTabIndex back.
	RefreshSelection();
}

void UELMTTabBar::SelectNext()
{
	int32 Count = GetTabCount();
	if (Count == 0) return;

	int32 Next = ActiveTabIndex + 1;
	if (bWrapNavigation)
	{
		Next = Next % Count;
	}
	else
	{
		Next = FMath::Min(Next, Count - 1);
	}
	SelectTab(Next);
}

void UELMTTabBar::SelectPrevious()
{
	int32 Count = GetTabCount();
	if (Count == 0) return;

	int32 Prev = ActiveTabIndex - 1;
	if (bWrapNavigation)
	{
		Prev = (Prev + Count) % Count;
	}
	else
	{
		Prev = FMath::Max(Prev, 0);
	}
	SelectTab(Prev);
}

int32 UELMTTabBar::GetTabCount() const
{
	return GetTabs().Num();
}

int32 UELMTTabBar::GetTabIndex(const UWidget* Child) const
{
	return GetTabs().IndexOfByKey(Child);
}

TArray<UWidget*> UELMTTabBar::GetTabs() const
{
	const TArray<UWidget*> Children = GetAllChildren();
	TArray<UWidget*> Buttons = Children.FilterByPredicate([](const UWidget* W) { return W && W->IsA<UELMTButton>(); });
	return Buttons.Num() > 0 ? Buttons : Children;
}
