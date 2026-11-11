// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Image.h"
#include "Containers/Ticker.h"
#include "UiStageImage.generated.h"

class UTextureRenderTarget2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnUiStageFirstFrame);

/**
 * An Image that shows a 3D "stage" (a scene-capture render target) and guards against the
 * "black stage" bug: until the render target has actually been written it shows a placeholder
 * (brush + colour) instead of the uninitialised/black target.
 *
 * Wiring: call SetStageTarget(RT), then have whatever renders into the target call
 * NotifyFrameWritten() once a frame has landed (e.g. after the first SceneCapture
 * CaptureScene()/the capture component's first tick). Optionally enable bPollRenderTime to also
 * auto-detect a write from the RT resource's last-render-time (heuristic, see below).
 *
 * Verification: HasFrame() / TestId, so TEST can assert the stage is live.
 */
UCLASS(meta = (DisplayName = "UI Stage Image", Category = "Arnawa|Design System"))
class UMGELMTKIT_API UUiStageImage : public UImage
{
	GENERATED_BODY()

public:
	/** Stable identifier for automated QA/test tooling to find this widget in the live tree. Not shown to players. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Testing, meta = (ExposeOnSpawn = true))
	FName TestId;

	/** Brush shown until the first frame has been written. Default is a flat PlaceholderColor box. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage")
	FSlateBrush PlaceholderBrush;

	/** Tint of the default placeholder (only used when PlaceholderBrush has no resource). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage")
	FLinearColor PlaceholderColor = FLinearColor(0.02f, 0.02f, 0.025f, 1.f);

	/**
	 * Also treat the RT resource's last-render-time advancing past the moment it was bound as "written".
	 * Heuristic: it tracks when the resource was last bound for sampling, not when it was rendered
	 * into, and while the placeholder is up this widget itself never samples it. Off by default;
	 * NotifyFrameWritten() is the reliable signal.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage")
	bool bPollRenderTime = false;

	/** Fires once, the first time a frame is reported/detected (again after ResetStage). */
	UPROPERTY(BlueprintAssignable, Category = "Stage")
	FOnUiStageFirstFrame OnFirstFrame;

	/** Binds the render target to show (null clears it). Resets HasFrame and shows the placeholder. */
	UFUNCTION(BlueprintCallable, Category = "Stage")
	void SetStageTarget(UTextureRenderTarget2D* NewTarget);

	UFUNCTION(BlueprintPure, Category = "Stage")
	UTextureRenderTarget2D* GetStageTarget() const { return StageTarget; }

	/** Call after something has rendered into the target. The first call swaps the placeholder for the target. */
	UFUNCTION(BlueprintCallable, Category = "Stage")
	void NotifyFrameWritten();

	/** Back to the placeholder, as if no frame had been written. */
	UFUNCTION(BlueprintCallable, Category = "Stage")
	void ResetStage();

	UFUNCTION(BlueprintPure, Category = "Stage")
	bool HasFrame() const { return bHasFrame; }

	/** GFrameCounter value of the most recent NotifyFrameWritten (0 = never). */
	UFUNCTION(BlueprintPure, Category = "Stage")
	int64 GetLastFrameWrittenCounter() const { return LastFrameWrittenCounter; }

	//~ UWidget
	virtual void SynchronizeProperties() override;
	//~ UVisual
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	//~ UObject
	virtual void BeginDestroy() override;

private:
	void ApplyCurrentBrush();
	void StartPoll();
	void StopPoll();
	bool TickPoll(float DeltaTime);

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> StageTarget;

	bool bHasFrame = false;
	int64 LastFrameWrittenCounter = 0;
	double BindTime = 0.0;
	FTSTicker::FDelegateHandle PollHandle;
};
