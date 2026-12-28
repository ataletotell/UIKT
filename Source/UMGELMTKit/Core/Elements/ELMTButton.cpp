// Fill out your copyright notice in the Description page of Project Settings.

#include "ELMTButton.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/Input/SButton.h"

void UELMTButton::SynchronizeProperties()
{
	if (UWorld* World = GetWorld(); World && World->IsGameWorld())
	{
		ClearFlags(RF_Transactional);
	}

	Super::SynchronizeProperties();

	// OnHovered/OnUnhovered are plain dynamic multicast delegates on UButton, not tied to Slate
	// construction, so binding here is enough - no RebuildWidget override needed. Guard with the
	// delegate's own IsAlreadyBound rather than a tracked bool: a bool can desync from the
	// delegate's real invocation list across a Blueprint recompile (the CDO/instance gets
	// re-synchronized without necessarily clearing a stale flag), which tripped a real
	// "InvocationList[CurFunctionIndex] != InDelegate" ensure when this widget was rendered
	// repeatedly during iteration - found by actually running it, not by inspection.
	if (!OnHovered.IsAlreadyBound(this, &UELMTButton::HandleNativeHoverBegin))
	{
		OnHovered.AddDynamic(this, &UELMTButton::HandleNativeHoverBegin);
	}
	if (!OnUnhovered.IsAlreadyBound(this, &UELMTButton::HandleNativeHoverEnd))
	{
		OnUnhovered.AddDynamic(this, &UELMTButton::HandleNativeHoverEnd);
	}

	if (ApplyButtonStyleAsset())
	{
		// SetStyle just replaced any state brush override; the new style is the clean base.
		bStateOverrideActive = false;
	}
	RefreshStateVisuals();
}

bool UELMTButton::ApplyButtonStyleAsset()
{
	if (!ButtonStyle) return false;

	const UELMTButtonStyle* StyleObj = ButtonStyle.GetDefaultObject();
	if (!StyleObj) return false;

	if (StyleObj->bUseStyleColors)
	{
		auto Box = [StyleObj](const FLinearColor& Fill)
		{
			return FSlateRoundedBoxBrush(Fill, StyleObj->CornerRadii, StyleObj->BorderColor, StyleObj->BorderWidth);
		};
		FButtonStyle ColorStyle;
		ColorStyle.SetNormal(Box(StyleObj->NormalColor));
		ColorStyle.SetHovered(Box(StyleObj->HoverColor));
		ColorStyle.SetPressed(Box(StyleObj->PressColor));
		ColorStyle.SetDisabled(Box(StyleObj->DisabledColor));
		ColorStyle.SetNormalPadding(StyleObj->ContentPadding);
		ColorStyle.SetPressedPadding(StyleObj->ContentPadding);
		SetStyle(ColorStyle);
		CachedStyleBeforeSimulation = ColorStyle;
		return true;
	}

	if (!StyleObj->CommonButtonStyle) return false;

	const UCommonButtonStyle* CommonStyle = StyleObj->CommonButtonStyle.GetDefaultObject();
	if (!CommonStyle) return false;

	FButtonStyle NewStyle;
	NewStyle.SetNormal(CommonStyle->NormalBase);
	NewStyle.SetHovered(CommonStyle->NormalHovered);
	NewStyle.SetPressed(CommonStyle->NormalPressed);
	NewStyle.SetDisabled(CommonStyle->Disabled);
	SetStyle(NewStyle);
	CachedStyleBeforeSimulation = NewStyle;
	return true;
}

TSharedRef<SWidget> UELMTButton::RebuildWidget()
{
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	if (MyButton.IsValid())
	{
		// UButton::SlateHandleClicked is non-virtual, so intercept at the Slate level. The unlocked
		// path reproduces it exactly (broadcast OnClicked, Handled). The focus handlers forward to
		// UButton's own OnReceivedFocus/OnLostFocus delegates first, so nothing is lost.
		MyButton->SetOnClicked(FOnClicked::CreateUObject(this, &UELMTButton::HandleSlateClicked));
		MyButton->SetOnFocusReceived(FSimpleDelegate::CreateUObject(this, &UELMTButton::HandleSlateFocusReceived));
		MyButton->SetOnFocusLost(FSimpleDelegate::CreateUObject(this, &UELMTButton::HandleSlateFocusLost));
	}
	return Result;
}

FReply UELMTButton::HandleSlateClicked()
{
	if (HasStateFlag(EELMTState::Locked))
	{
		OnLockedActivated.Broadcast(LockHint);
		return FReply::Handled();
	}
	OnClicked.Broadcast();
	return FReply::Handled();
}

void UELMTButton::HandleSlateFocusReceived()
{
	OnReceivedFocus.ExecuteIfBound();
	SetStateFlag(EELMTState::Focused, true);
}

void UELMTButton::HandleSlateFocusLost()
{
	OnLostFocus.ExecuteIfBound();
	SetStateFlag(EELMTState::Focused, false);
}

void UELMTButton::NotifyFocus(bool bFocused)
{
	SetStateFlag(EELMTState::Focused, bFocused);
}

bool UELMTButton::HasStateFlag(EELMTState State) const
{
	return (StateFlags & static_cast<int32>(State)) != 0;
}

void UELMTButton::SetStateFlag(EELMTState State, bool bSet)
{
	const int32 Mask = static_cast<int32>(State);
	if (Mask == 0) return;

	const int32 NewFlags = bSet ? (StateFlags | Mask) : (StateFlags & ~Mask);
	if (NewFlags == StateFlags) return;

	StateFlags = NewFlags;
	RefreshStateVisuals();
	OnStateChanged.Broadcast(StateFlags);
}

void UELMTButton::RefreshStateVisuals()
{
	// While hover is simulated the style is deliberately forced; SimulateHover(false) re-runs this.
	if (bIsHoverSimulated) return;

	const UELMTButtonStyle* StyleObj = ButtonStyle ? ButtonStyle.GetDefaultObject() : nullptr;

	// Brush: highest-priority set flag that has an entry.
	const FSlateBrush* StateBrush = nullptr;
	if (StyleObj && StyleObj->StateBrushes.Num() > 0)
	{
		static const EELMTState Priority[] = { EELMTState::Locked, EELMTState::Selected, EELMTState::Focused, EELMTState::New };
		for (const EELMTState Candidate : Priority)
		{
			if (!HasStateFlag(Candidate)) continue;
			if (const FSlateBrush* Found = StyleObj->StateBrushes.Find(Candidate))
			{
				StateBrush = Found;
				break;
			}
		}
	}

	if (StateBrush)
	{
		if (!bStateOverrideActive)
		{
			StateBaseStyle = GetStyle();
		}
		FButtonStyle Overridden = StateBaseStyle;
		Overridden.SetNormal(*StateBrush);
		SetStyle(Overridden);
		bStateOverrideActive = true;
	}
	else if (bStateOverrideActive)
	{
		SetStyle(StateBaseStyle);
		bStateOverrideActive = false;
	}

	// Tint: only when the style asks for a non-white StateTint and any flag is set.
	const bool bWantTint = StyleObj && StateFlags != 0 && !StyleObj->StateTint.Equals(FLinearColor::White, 0.f);
	if (bWantTint)
	{
		if (!bStateTintActive)
		{
			StateBaseBackground = GetBackgroundColor();
		}
		SetBackgroundColor(StateBaseBackground * StyleObj->StateTint);
		bStateTintActive = true;
	}
	else if (bStateTintActive)
	{
		SetBackgroundColor(StateBaseBackground);
		bStateTintActive = false;
	}
}

void UELMTButton::SimulateHover(bool bHover)
{
	if (bHover == bIsHoverSimulated) return;
	bIsHoverSimulated = bHover;

	if (bHover)
	{
		CachedStyleBeforeSimulation = bStateOverrideActive ? StateBaseStyle : GetStyle();
		FButtonStyle ForcedStyle = CachedStyleBeforeSimulation;
		ForcedStyle.Normal = ForcedStyle.Hovered;
		SetStyle(ForcedStyle);
		OnSimulatedHoverBegin.Broadcast();
	}
	else
	{
		SetStyle(CachedStyleBeforeSimulation);
		bStateOverrideActive = false;
		RefreshStateVisuals();
		OnSimulatedHoverEnd.Broadcast();
	}
}

void UELMTButton::ClearSimulatedHover()
{
	SimulateHover(false);
}

void UELMTButton::ReleaseSlateResources(bool bReleaseChildren)
{
	OnHovered.RemoveDynamic(this, &UELMTButton::HandleNativeHoverBegin);
	OnUnhovered.RemoveDynamic(this, &UELMTButton::HandleNativeHoverEnd);
	Super::ReleaseSlateResources(bReleaseChildren);
}

void UELMTButton::RestartHoverCurve()
{
	// Reset() first: it runs ~FCurveSequence, which is the only thing that removes the ticker the
	// last Play registered. Fresh sequence each time rather than resuming mid-flight on a rapid
	// re-hover - FCurveSequence::PlayReverse only has a widget-owned overload, not a ticker one,
	// so this is the one Play() form that works for a plain UWidget (no owned SWidget to hand it),
	// and a sequence needs at least one AddCurve'd curve before Play does anything. A tiny
	// discontinuity on interrupt, acceptable at a ~120 ms duration.
	HoverCurve.Reset();
	HoverCurve = MakeUnique<FCurveSequence>(0.0f, HoverAnimationDuration, ECurveEaseFunction::QuadOut);
	HoverCurve->Play(FTickerDelegate::CreateUObject(this, &UELMTButton::TickHoverCurve), false, 0.0f);
}

void UELMTButton::HandleNativeHoverBegin()
{
	bTargetHovered = true;
	RestartHoverCurve();
}

void UELMTButton::HandleNativeHoverEnd()
{
	bTargetHovered = false;
	RestartHoverCurve();
}

bool UELMTButton::TickHoverCurve(float DeltaTime)
{
	if (!HoverCurve)
	{
		return false;
	}

	const float Forward = HoverCurve->GetLerp();
	CurrentHoverAlpha = bTargetHovered ? Forward : 1.0f - Forward;
	OnHoverAlphaChanged.Broadcast(CurrentHoverAlpha);
	return HoverCurve->IsPlaying();
}


