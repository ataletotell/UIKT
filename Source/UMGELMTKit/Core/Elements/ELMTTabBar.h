// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/HorizontalBox.h"
#include "ELMTTabBar.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnELMTTabChanged, int32, NewTabIndex);

class UELMTButton;
class UELMTTabBar;

/** UButton::OnClicked carries no sender, so the bar binds one of these per tab button. */
UCLASS()
class UMGELMTKIT_API UELMTTabClickProxy : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TObjectPtr<UELMTTabBar> TabBar;

	UPROPERTY()
	TObjectPtr<UELMTButton> Button;

	UFUNCTION()
	void HandleClicked();
};

/**
 * Manages tab selection across child tab buttons.
 * Add child ELMTButton widgets: a click on one selects it and sets its Selected state flag.
 * A tab index counts the ELMTButton children only, so glyphs and spacers in the bar are not tabs.
 * A bar with no ELMTButton child treats every child as a tab.
 * Call SelectNext/SelectPrevious from input actions or shoulder button bindings for gamepad support.
 */
UCLASS(meta=(DisplayName="ELMT Tab Bar", Category="ELMT|Navigation"))
class UMGELMTKIT_API UELMTTabBar : public UHorizontalBox
{
	GENERATED_BODY()

public:
	/** Fires when active tab changes. NewTabIndex is 0-based. */
	UPROPERTY(BlueprintAssignable, Category = "TabBar|Events")
	FOnELMTTabChanged OnTabChanged;

	/** Currently active tab index (0-based). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TabBar")
	int32 ActiveTabIndex = 0;

	/** If true, SelectNext wraps from last to first tab and vice-versa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TabBar")
	bool bWrapNavigation = true;

	virtual void SynchronizeProperties() override;

	/** Select a tab by 0-based index. Broadcasts OnTabChanged. */
	UFUNCTION(BlueprintCallable, Category = "TabBar")
	void SelectTab(int32 Index);

	/** Select next tab. Bind to gamepad right shoulder for standard tab navigation. */
	UFUNCTION(BlueprintCallable, Category = "TabBar")
	void SelectNext();

	/** Select previous tab. Bind to gamepad left shoulder for standard tab navigation. */
	UFUNCTION(BlueprintCallable, Category = "TabBar")
	void SelectPrevious();

	UFUNCTION(BlueprintPure, Category = "TabBar")
	int32 GetActiveTabIndex() const { return ActiveTabIndex; }

	UFUNCTION(BlueprintPure, Category = "TabBar")
	int32 GetTabCount() const;

	/** Tab index of a child, or INDEX_NONE when the child is not a tab. */
	UFUNCTION(BlueprintPure, Category = "TabBar")
	int32 GetTabIndex(const UWidget* Child) const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;

private:
	/** The widgets that tab indices refer to. */
	TArray<UWidget*> GetTabs() const;

	/** Binds a click proxy to each direct ELMTButton child that does not have one. */
	void BindTabButtons();

	/** Sets Selected on the tab button at ActiveTabIndex and clears it on the others. */
	void RefreshSelection();

	/** Keeps ActiveTabIndex on the same tab after a child is removed. */
	void FollowActiveTab();

	/** The tab that RefreshSelection() last treated as active, and its index then. */
	TWeakObjectPtr<UWidget> SelectedTab;
	int32 SelectedIndex = INDEX_NONE;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UELMTTabClickProxy>> ClickProxies;
};
