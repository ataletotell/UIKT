// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "CommonButtonBase.h"
#include "Animation/CurveSequence.h"
#include "ELMTButton.generated.h"

/**
 * Gameplay-facing states a UELMTButton can carry on top of hover/press. Stored as a bitset
 * (UELMTButton::GetStateFlags) so several can be set at once.
 */
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EELMTState : uint8
{
	None     = 0,
	Focused  = 1 << 0,
	Selected = 1 << 1,
	Locked   = 1 << 2,
	New      = 1 << 3,
};
ENUM_CLASS_FLAGS(EELMTState);

UCLASS(Abstract, Blueprintable, ClassGroup = UI)
class UMGELMTKIT_API UELMTButtonStyle : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Style)
	TSubclassOf<UCommonButtonStyle> CommonButtonStyle;

	/**
	 * Optional per-state brush shown in place of the Normal brush while that state flag is set.
	 * Priority when several flags are set: Locked > Selected > Focused > New (first one with an
	 * entry wins). Empty (default) leaves the button's visuals exactly as before.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Style)
	TMap<EELMTState, FSlateBrush> StateBrushes;

	/** Multiplied into the button's BackgroundColor while any state flag is set. White (default) = no change. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Style)
	FLinearColor StateTint = FLinearColor::White;

	/**
	 * When true, the button brushes are built as rounded boxes from the fields below and replace the
	 * brushes of CommonButtonStyle. False (default) leaves existing styles unchanged.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style|Colors")
	bool bUseStyleColors = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style|Colors")
	FLinearColor NormalColor = FLinearColor(0.1f, 0.1f, 0.1f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style|Colors")
	FLinearColor HoverColor = FLinearColor(0.15f, 0.15f, 0.15f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style|Colors")
	FLinearColor PressColor = FLinearColor(0.05f, 0.05f, 0.05f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style|Colors")
	FLinearColor DisabledColor = FLinearColor(0.1f, 0.1f, 0.1f, 0.5f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style|Colors")
	FLinearColor BorderColor = FLinearColor::Transparent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style|Colors")
	float BorderWidth = 0.f;

	/** Top left, top right, bottom right, bottom left. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style|Colors")
	FVector4 CornerRadii = FVector4(0.f, 0.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style|Colors")
	FMargin ContentPadding = FMargin(0.f);
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnELMTButtonHoverEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnELMTButtonHoverAlphaChanged, float, Alpha);
/** NewFlags is the full EELMTState bitset after the change. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnELMTButtonStateChanged, int32, NewFlags);
/** A Locked button was activated (clicked / confirmed). OnClicked is NOT fired in that case. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnELMTLockedActivated, FText, Hint);

UCLASS(meta=(DisplayName="ELMT Button", Category="ELMT|Interactive"))
class UMGELMTKIT_API UELMTButton : public UButton
{
	GENERATED_BODY()

public:
	/** Stable identifier for automated QA/test tooling to find this widget in the live tree. Not shown to players. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Testing, meta=(ExposeOnSpawn=true))
	FName TestId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Style, meta=(ExposeOnSpawn=true))
	TSubclassOf<UELMTButtonStyle> ButtonStyle;

	/** Length of the smooth hover-in/hover-out tween, in seconds. Default matches the reference
	 *  mockup's CSS `transition: opacity .12s` on .gcard/.tip. Separate from the Normal/Hovered
	 *  brush swap on the base UButton, which still snaps instantly - this drives OnHoverAlphaChanged
	 *  for anything that wants a smooth blend instead (a tooltip fade, a card glow). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button|Animation", meta=(ExposeOnSpawn=true))
	float HoverAnimationDuration = 0.12f;

	UPROPERTY(BlueprintAssignable, Category = "Button|Events")
	FOnELMTButtonHoverEvent OnSimulatedHoverBegin;

	UPROPERTY(BlueprintAssignable, Category = "Button|Events")
	FOnELMTButtonHoverEvent OnSimulatedHoverEnd;

	/** Fires every frame while the hover tween is in flight, with the current blend (0 = unhovered, 1 = hovered). */
	UPROPERTY(BlueprintAssignable, Category = "Button|Animation")
	FOnELMTButtonHoverAlphaChanged OnHoverAlphaChanged;

	/** Shown/spoken to the player when a Locked button is activated; passed to OnLockedActivated. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button|State", meta=(ExposeOnSpawn=true))
	FText LockHint;

	/** Fires after any state flag changes. */
	UPROPERTY(BlueprintAssignable, Category = "Button|State")
	FOnELMTButtonStateChanged OnStateChanged;

	/** Fires instead of OnClicked when the button is activated while the Locked flag is set. */
	UPROPERTY(BlueprintAssignable, Category = "Button|State")
	FOnELMTLockedActivated OnLockedActivated;

	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	/** Sets or clears one state flag. Locked = still focusable, but activation fires OnLockedActivated instead of OnClicked. */
	UFUNCTION(BlueprintCallable, Category = "Button|State")
	void SetStateFlag(EELMTState State, bool bSet);

	UFUNCTION(BlueprintPure, Category = "Button|State")
	bool HasStateFlag(EELMTState State) const;

	/** The EELMTState bitset. */
	UFUNCTION(BlueprintPure, Category = "Button|State")
	int32 GetStateFlags() const { return StateFlags; }

	/**
	 * Focused is driven automatically from the underlying SButton's focus events. This is a manual
	 * fallback for an owning screen that tracks focus itself (e.g. a custom focus graph).
	 */
	UFUNCTION(BlueprintCallable, Category = "Button|State")
	void NotifyFocus(bool bFocused);

	UFUNCTION(BlueprintCallable, Category = "Button")
	void SimulateHover(bool bHover);

	UFUNCTION(BlueprintCallable, Category = "Button")
	void ClearSimulatedHover();

	UFUNCTION(BlueprintPure, Category = "Button")
	bool IsHoverSimulated() const { return bIsHoverSimulated; }

	UFUNCTION(BlueprintPure, Category = "Button|Animation")
	float GetHoverAlpha() const { return CurrentHoverAlpha; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	// AddDynamic (dynamic multicast binding, used in SynchronizeProperties) requires the bound
	// method to carry reflection metadata - a plain private method compiles fine but fails at
	// runtime with "Unable to bind delegate... function might not be marked as a UFUNCTION"
	// (a handled ensure, not a crash - found by actually running this in a live editor, not by
	// inspection). TickHoverCurve doesn't need this: FTickerDelegate::CreateUObject binds via a
	// raw C++ pointer-to-member, no reflection involved.
	UFUNCTION()
	void HandleNativeHoverBegin();

	UFUNCTION()
	void HandleNativeHoverEnd();

	bool TickHoverCurve(float DeltaTime);

	// State support (G1/G2). Not UFUNCTIONs: bound to Slate via CreateUObject, not dynamic delegates.
	FReply HandleSlateClicked();
	void HandleSlateFocusReceived();
	void HandleSlateFocusLost();
	bool ApplyButtonStyleAsset();
	void RefreshStateVisuals();

	int32 StateFlags = 0;

	/** True while GetStyle() holds a state brush override of StateBaseStyle. */
	bool bStateOverrideActive = false;
	FButtonStyle StateBaseStyle;

	bool bStateTintActive = false;
	FLinearColor StateBaseBackground = FLinearColor::White;

	bool bIsHoverSimulated = false;
	FButtonStyle CachedStyleBeforeSimulation;

	bool bTargetHovered = false;
	float CurrentHoverAlpha = 0.0f;

	// Held by pointer so the old sequence is DESTROYED before a new one plays. FCurveSequence::Play
	// assigns TickerHandle unconditionally (CurveSequence.cpp:97) and only ~FCurveSequence removes
	// it (CurveSequence.cpp:43-46) - Pause() does not - so replacing the value, by assignment or by
	// a second Play, orphans the previous ticker. That ticker holds a raw pointer to this very
	// member (AddTicker binds CreateRaw(this, &FCurveSequence::TickPlay)), so an orphan outliving
	// the widget ticks freed memory. Hover on and off inside the 120 ms tween and then tear the
	// widget down - which every screen change on a click does - and that is the crash.
	TUniquePtr<FCurveSequence> HoverCurve;

	// Destroys any sequence in flight, then starts a fresh one. The one safe way to replay.
	void RestartHoverCurve();
};
