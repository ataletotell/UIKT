#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ELMTButton.h"
#include "ELMTModal.h"
#include "ELMTTestScreen.generated.h"

/** Empty concrete user widget. The automation tests fill its widget tree in code. */
UCLASS(NotBlueprintable, HideDropdown)
class UELMTTestScreen : public UUserWidget
{
	GENERATED_BODY()
};

/** Concrete modal that counts its events. */
UCLASS(NotBlueprintable, HideDropdown)
class UELMTTestModal : public UELMTModal
{
	GENERATED_BODY()

public:
	int32 BackCount = 0;
	int32 CancelCount = 0;
	int32 ConfirmCount = 0;

	UPROPERTY()
	TObjectPtr<UELMTTestModal> Next;

	UFUNCTION()
	void OpenNext() { Next->Open(); }

	UFUNCTION()
	void CountBack() { ++BackCount; }

	UFUNCTION()
	void CountCancel() { ++CancelCount; }

	UFUNCTION()
	void CountConfirm() { ++ConfirmCount; }
};

UCLASS(NotBlueprintable, HideDropdown)
class UELMTTestTabListener : public UObject
{
	GENERATED_BODY()

public:
	int32 ChangedCount = 0;

	UFUNCTION()
	void CountChanged(int32 NewTabIndex) { ++ChangedCount; }
};

UCLASS(NotBlueprintable, HideDropdown)
class UELMTTestButtonStyle : public UELMTButtonStyle
{
	GENERATED_BODY()
};
