// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ELMTModal.generated.h"

class UELMTFocusPanel;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnELMTModalConfirmed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnELMTModalCancelled);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnELMTModalBackRequested);

/**
 * Abstract base for modal dialogs (pause confirms, prompts, etc).
 * Subclass it, add your visual layout, call Open() to show it and Confirm()/Cancel() from buttons.
 * A closed modal is Collapsed and stays in its parent, so it can open again.
 * Pairs with ELMTFocusPanel to trap focus within the modal.
 */
UCLASS(Abstract, Blueprintable, meta=(DisplayName="ELMT Modal", Category="ELMT|Composites"))
class UMGELMTKIT_API UELMTModal : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Modal|Events")
	FOnELMTModalConfirmed OnConfirmed;

	UPROPERTY(BlueprintAssignable, Category = "Modal|Events")
	FOnELMTModalCancelled OnCancelled;

	/** Fires on the Slate Back action (Escape, gamepad B). If nothing is bound, the modal cancels itself. */
	UPROPERTY(BlueprintAssignable, Category = "Modal|Events")
	FOnELMTModalBackRequested OnBackRequested;

	/** Sets the modal Visible and focuses GetInitialFocusTarget(). The modal must be in a parent or the viewport. */
	UFUNCTION(BlueprintCallable, Category = "Modal")
	void Open();

	/** Sets the modal Collapsed. If the focus is in the modal, gives it back to the widget that had it at Open(). */
	UFUNCTION(BlueprintCallable, Category = "Modal")
	void Close();

	/** True while the modal is neither Collapsed nor Hidden. */
	UFUNCTION(BlueprintPure, Category = "Modal")
	bool IsOpen() const;

	/** Widget to focus on Open(). Default: first focusable widget in the focus panel, else in the modal. */
	virtual UWidget* GetInitialFocusTarget();

	/** Call from Confirm button OnClicked. Closes, then broadcasts OnConfirmed. */
	UFUNCTION(BlueprintCallable, Category = "Modal")
	void Confirm();

	/** Call from Cancel button OnClicked. Closes, then broadcasts OnCancelled. */
	UFUNCTION(BlueprintCallable, Category = "Modal")
	void Cancel();

	/**
	 * Override in Blueprint to return the ELMTFocusPanel that wraps the modal content.
	 * When provided, focus is moved into it on construct.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintPure, Category = "Modal")
	UELMTFocusPanel* GetModalFocusPanel() const;
	virtual UELMTFocusPanel* GetModalFocusPanel_Implementation() const { return nullptr; }

	/** Called after Confirm() before Close. Override in BP for close animation. */
	UFUNCTION(BlueprintNativeEvent, Category = "Modal")
	void OnModalConfirmed();
	virtual void OnModalConfirmed_Implementation() {}

	/** Called after Cancel() before Close. Override in BP for close animation. */
	UFUNCTION(BlueprintNativeEvent, Category = "Modal")
	void OnModalCancelled();
	virtual void OnModalCancelled_Implementation() {}

protected:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void FocusInitialTarget();

	TWeakPtr<SWidget> FocusBeforeOpen;
};
