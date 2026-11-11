// Copyright Epic Games, Inc. All Rights Reserved.

#include "UiStageImage.h"

#include "Engine/TextureRenderTarget2D.h"
#include "Misc/App.h"

void UUiStageImage::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyCurrentBrush();
	if (bPollRenderTime && !bHasFrame && StageTarget && !PollHandle.IsValid())
	{
		StartPoll();
	}
}

void UUiStageImage::ReleaseSlateResources(bool bReleaseChildren)
{
	StopPoll();
	Super::ReleaseSlateResources(bReleaseChildren);
}

void UUiStageImage::BeginDestroy()
{
	StopPoll();
	Super::BeginDestroy();
}

void UUiStageImage::SetStageTarget(UTextureRenderTarget2D* NewTarget)
{
	StageTarget = NewTarget;
	bHasFrame = false;
	LastFrameWrittenCounter = 0;
	BindTime = FApp::GetCurrentTime();
	StopPoll();
	ApplyCurrentBrush();
	if (bPollRenderTime && StageTarget)
	{
		StartPoll();
	}
}

void UUiStageImage::ResetStage()
{
	SetStageTarget(StageTarget);
}

void UUiStageImage::NotifyFrameWritten()
{
	LastFrameWrittenCounter = static_cast<int64>(GFrameCounter);
	if (bHasFrame || !StageTarget)
	{
		return;
	}
	bHasFrame = true;
	StopPoll();
	ApplyCurrentBrush();
	OnFirstFrame.Broadcast();
}

void UUiStageImage::ApplyCurrentBrush()
{
	if (bHasFrame && StageTarget)
	{
		FSlateBrush TargetBrush;
		TargetBrush.SetResourceObject(StageTarget);
		TargetBrush.ImageSize = FVector2D(StageTarget->SizeX, StageTarget->SizeY);
		SetBrush(TargetBrush);
		return;
	}

	FSlateBrush Placeholder = PlaceholderBrush;
	if (!Placeholder.GetResourceObject())
	{
		Placeholder.DrawAs = ESlateBrushDrawType::Box;
		Placeholder.TintColor = FSlateColor(PlaceholderColor);
	}
	if (StageTarget && Placeholder.ImageSize.IsNearlyZero())
	{
		Placeholder.ImageSize = FVector2D(StageTarget->SizeX, StageTarget->SizeY);
	}
	SetBrush(Placeholder);
}

void UUiStageImage::StartPoll()
{
	if (PollHandle.IsValid())
	{
		return;
	}
	PollHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UUiStageImage::TickPoll), 0.1f);
}

void UUiStageImage::StopPoll()
{
	if (PollHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(PollHandle);
		PollHandle.Reset();
	}
}

bool UUiStageImage::TickPoll(float DeltaTime)
{
	if (bHasFrame || !bPollRenderTime || !StageTarget)
	{
		PollHandle.Reset();
		return false;
	}
	if (static_cast<double>(StageTarget->GetLastRenderTimeForStreaming()) > BindTime)
	{
		PollHandle.Reset();
		NotifyFrameWritten();
		return false;
	}
	return true;
}
