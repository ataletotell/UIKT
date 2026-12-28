// Fill out your copyright notice in the Description page of Project Settings.


#include "ELMTProgressBar.h"

void UELMTProgressBar::SynchronizeProperties() {
	Super::SynchronizeProperties();

	if (ProgressBarStyle) {
		const TObjectPtr<UELMTProgressBarStyle> StyleInstance = ProgressBarStyle.GetDefaultObject();

		SetWidgetStyle(StyleInstance->Style);

		// SProgressBar multiplies this by the fill brush tint. The style brush already carries the fill colour.
		SetFillColorAndOpacity(FLinearColor::White);
	}
}
