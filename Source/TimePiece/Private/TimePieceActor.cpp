#include "TimePieceActor.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"

ATimePieceActor::ATimePieceActor()
{
	// Tick every engine frame (no tick interval). An interval drifts against the timecode
	// and drops frames; checking every frame and redrawing on change never misses one
	// as long as the engine runs at least as fast as the timecode rate.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	PrimaryActorTick.TickInterval = 0.0f;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // latest point in the frame before rendering

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	TextRender = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TextRender"));
	TextRender->SetupAttachment(Root);
	TextRender->SetHorizontalAlignment(EHTA_Center);
	TextRender->SetVerticalAlignment(EVRTA_TextCenter);
	TextRender->SetCastShadow(false);
}

void ATimePieceActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Runs when placed, moved or edited in the Details panel.
	SetActorTickInterval(0.0f); // clear any interval saved by an older version of this actor
	ApplySettings();
	RefreshText(true);
}

void ATimePieceActor::BeginPlay()
{
	Super::BeginPlay();

	// In Play, the Custom Counter starts from Start Timecode when the game starts.
	CustomRun.Reset();
	SetActorTickInterval(0.0f);
	ApplySettings();
	RefreshText(true);
}

void ATimePieceActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// In the editor (not playing), start the Custom Counter the first time it ticks.
	if (!CustomRun.IsStarted())
	{
		CustomRun.Reset();
	}

	RefreshText();
}

bool ATimePieceActor::ShouldTickIfViewportsOnly() const
{
	return bRunInEditor;
}

FText ATimePieceActor::BuildLiveText() const
{
	return TimePiece::BuildText(Source, bFramesOnly, GetEffectiveRate(), StartTimecode, CustomRun.GetElapsed());
}

FText ATimePieceActor::BuildDisplayText() const
{
	if (TakeTimecode.IsSet())
	{
		const FTimecode& Timecode = TakeTimecode.GetValue();
		return FText::FromString(bFramesOnly
			? FString::Printf(TEXT("%02d"), Timecode.Frames)
			: FString::Printf(TEXT("%02d:%02d:%02d:%02d"), Timecode.Hours, Timecode.Minutes, Timecode.Seconds, Timecode.Frames));
	}
	return BuildLiveText();
}

bool ATimePieceActor::IsShowingTakeTimecode() const
{
	return TakeTimecode.IsSet();
}

void ATimePieceActor::SetTakeTimecode(const FTimecode& Timecode)
{
	TakeTimecode = Timecode;
	RefreshText();
}

void ATimePieceActor::ClearTakeTimecode()
{
	if (TakeTimecode.IsSet())
	{
		TakeTimecode.Reset();
		RefreshText(true);
	}
}

void ATimePieceActor::ResetCounter()
{
	const bool bWasPaused = CustomRun.IsPaused();
	CustomRun = FTimePieceRun();
	CustomRun.Reset();
	if (bWasPaused)
	{
		CustomRun.SetPaused(true);
	}
	RefreshText(true);
}

void ATimePieceActor::TogglePause()
{
	SetCounterPaused(!CustomRun.IsPaused());
}

void ATimePieceActor::SetCounterPaused(bool bPaused)
{
	CustomRun.SetPaused(bPaused);
	RefreshText(true);
}

bool ATimePieceActor::IsCounterPaused() const
{
	return CustomRun.IsPaused();
}

void ATimePieceActor::SetStartTimecode(FTimecode NewStart)
{
	StartTimecode = NewStart;
	RefreshText(true);
}

int64 ATimePieceActor::GetCustomFramesElapsed() const
{
	return static_cast<int64>(FMath::FloorToDouble(CustomRun.GetElapsed() * GetEffectiveRate()));
}

float ATimePieceActor::GetEffectiveRate() const
{
	return TimePiece::ResolveRate(bSyncToTimecodeRate, UpdateRate);
}

void ATimePieceActor::SetSource(ETimePieceSource NewSource)
{
	Source = NewSource;
	RefreshText(true);
}

void ATimePieceActor::SetFramesOnly(bool bNewFramesOnly)
{
	bFramesOnly = bNewFramesOnly;
	RefreshText(true);
}

void ATimePieceActor::SetTextColor(FLinearColor NewColor)
{
	TextColor = NewColor;
	ApplySettings();
}

void ATimePieceActor::SetUpdateRate(float NewRate)
{
	UpdateRate = FMath::Clamp(NewRate, 1.0f, 240.0f);
	RefreshText(true);
}

void ATimePieceActor::SetTextSize(float NewSize)
{
	TextSize = FMath::Max(NewSize, 1.0f);
	ApplySettings();
}

void ATimePieceActor::SetSyncToTimecodeRate(bool bNewSync)
{
	bSyncToTimecodeRate = bNewSync;
	RefreshText(true);
}

void ATimePieceActor::ApplySettings()
{
	if (TextRender)
	{
		TextRender->SetTextRenderColor(TextColor.ToFColor(true));
		TextRender->SetWorldSize(TextSize);
	}
}

void ATimePieceActor::RefreshText(bool bForce)
{
	if (!TextRender)
	{
		return;
	}

	const FText NewText = BuildDisplayText();
	const FString& NewString = NewText.ToString();

	// Only touch the render state when the number actually changes.
	if (bForce || NewString != LastShown)
	{
		LastShown = NewString;
		TextRender->SetText(NewText);
	}
}
