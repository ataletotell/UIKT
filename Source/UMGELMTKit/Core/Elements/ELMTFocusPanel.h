// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ContentWidget.h"
#include "ELMTFocusPanel.generated.h"

class SBox;

/**
 * Content widget that traps gamepad/keyboard focus within its boundary.
 * Use as root of modals and popups to prevent focus escaping to widgets behind.
 */
UCLASS(meta=(DisplayName="ELMT Focus Panel", Category="ELMT|Navigation"))
class UMGELMTKIT_API UELMTFocusPanel : public UContentWidget
{
	GENERATED_BODY()

public:
	/** Stop focus from leaving this panel on all 4 navigation directions. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation")
	bool bContainFocus = true;

	/** On NativeConstruct, move focus to first focusable child automatically. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation")
	bool bAutoFocusFirstChild = true;

	virtual void SynchronizeProperties() override;
	virtual UWidget* GetDesiredFocusTarget() const;

	UFUNCTION(BlueprintCallable, Category = "Navigation")
	void FocusFirstChild();

	/** First visible, enabled, keyboard focusable widget at or below Root. Null before Root has a Slate widget. */
	static UWidget* FindFirstFocusable(UWidget* Root);

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;

private:
	void ApplyNavigationRules();

	TSharedPtr<SBox> MyBox;
};
