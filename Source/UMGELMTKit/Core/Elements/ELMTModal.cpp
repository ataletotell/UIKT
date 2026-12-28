// Fill out your copyright notice in the Description page of Project Settings.

#include "ELMTModal.h"
#include "ELMTFocusPanel.h"
#include "Framework/Application/SlateApplication.h"

void UELMTModal::NativeConstruct()
{
	Super::NativeConstruct();

	// A modal that is part of a screen starts Collapsed. It takes focus at Open(), not now.
	if (IsOpen())
	{
		FocusInitialTarget();
	}
}

void UELMTModal::Open()
{
	if (!IsOpen() && FSlateApplication::IsInitialized())
	{
		FocusBeforeOpen = FSlateApplication::Get().GetUserFocusedWidget(0);
	}
	SetVisibility(ESlateVisibility::Visible);
	FocusInitialTarget();
}

void UELMTModal::Close()
{
	if (!IsOpen()) return;

	// Read before the collapse. Focus that has moved elsewhere (a second modal) is left there.
	const TSharedPtr<SWidget> Self = GetCachedWidget();
	const bool bHadFocus = Self.IsValid() && (Self->HasUserFocus(0).IsSet() || Self->HasUserFocusedDescendants(0));

	SetVisibility(ESlateVisibility::Collapsed);
	const TSharedPtr<SWidget> Previous = FocusBeforeOpen.Pin();
	if (bHadFocus && Previous.IsValid())
	{
		FSlateApplication::Get().SetUserFocus(0, Previous);
	}
	FocusBeforeOpen.Reset();
}

bool UELMTModal::IsOpen() const
{
	const ESlateVisibility Vis = GetVisibility();
	return Vis != ESlateVisibility::Collapsed && Vis != ESlateVisibility::Hidden;
}

UWidget* UELMTModal::GetInitialFocusTarget()
{
	if (UELMTFocusPanel* FocusPanel = GetModalFocusPanel())
	{
		return UELMTFocusPanel::FindFirstFocusable(FocusPanel->GetContent());
	}
	return UELMTFocusPanel::FindFirstFocusable(this);
}

void UELMTModal::FocusInitialTarget()
{
	if (UWidget* Target = GetInitialFocusTarget())
	{
		Target->SetFocus();
	}
}

FReply UELMTModal::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (IsOpen() && FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Back)
	{
		// A held key repeats. One press closes one modal.
		if (InKeyEvent.IsRepeat())
		{
			return FReply::Handled();
		}
		if (OnBackRequested.IsBound())
		{
			OnBackRequested.Broadcast();
		}
		else
		{
			Cancel();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UELMTModal::Confirm()
{
	OnModalConfirmed();
	// Close first: a handler can open another modal, which then keeps the focus.
	Close();
	OnConfirmed.Broadcast();
}

void UELMTModal::Cancel()
{
	OnModalCancelled();
	Close();
	OnCancelled.Broadcast();
}
