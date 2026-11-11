// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "Components/Border.h"

#include "ArnawaStyleBox.generated.h"

class UArnawaComponentStyle;

/**
 * A Border that takes its whole look from a design-system component style rather than from
 * per-instance values, so a screen never carries its own copy of a colour or a radius.
 *
 * Set Style + Variant; background, border, corner radii and padding all come from the asset.
 * Editing the style asset (or re-running the kitchen sink extractor over it) restyles every
 * instance in every screen at once - that is the point of the whole design system.
 */
UCLASS(meta = (DisplayName = "Arnawa Style Box", Category = "Arnawa|Design System"))
class UMGELMTKIT_API UArnawaStyleBox : public UBorder
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System", meta = (ExposeOnSpawn = true))
	TObjectPtr<UArnawaComponentStyle> Style;

	/** Modifier class from the mockup ("alt", "off", "on"); None uses the component's base look. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System", meta = (ExposeOnSpawn = true))
	FName Variant;

	/** Current state ("focus", "selected"...). None = no state. Resolved via UArnawaComponentStyle::StateSuffixRule. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System", meta = (ExposeOnSpawn = true))
	FName StyleState;

	/** When set, ColorOverride replaces the style's background colour (and survives re-applies). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System|Override")
	bool bOverrideColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System|Override", meta = (EditCondition = "bOverrideColor"))
	FLinearColor ColorOverride = FLinearColor::White;

	/** When set, PaddingOverride replaces the style's padding (and survives re-applies). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System|Override")
	bool bOverridePadding = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System|Override", meta = (EditCondition = "bOverridePadding"))
	FMargin PaddingOverride = FMargin(0.f);

	/** Stable identifier for automated QA/test tooling to find this widget in the live tree. Not shown to players. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Testing, meta=(ExposeOnSpawn=true))
	FName TestId;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetStyleAsset(UArnawaComponentStyle* NewStyle, FName NewVariant);

	/** Re-resolves the style for a state: variant.state, then variant, then base. Keeps Style/Variant. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetState(FName NewState);

	//~ UWidget
	virtual void SynchronizeProperties() override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	//~ End UWidget

private:
	void ApplyStyle();
};
