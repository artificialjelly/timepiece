#include "FrameCounterActor.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"

AFrameCounterActor::AFrameCounterActor()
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

void AFrameCounterActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Runs when placed, moved or edited in the Details panel.
	SetActorTickInterval(0.0f); // clear any interval saved by an older version of this actor
	ApplySettings();
	RefreshText(true);
}

void AFrameCounterActor::BeginPlay()
{
	Super::BeginPlay();

	// In Play, the Custom Counter starts from Start Timecode when the game starts.
	CustomRun.Reset();
	SetActorTickInterval(0.0f);
	ApplySettings();
	RefreshText(true);
}

void AFrameCounterActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// In the editor (not playing), start the Custom Counter the first time it ticks.
	if (!CustomRun.IsStarted())
	{
		CustomRun.Reset();
	}

	RefreshText();
}

bool AFrameCounterActor::ShouldTickIfViewportsOnly() const
{
	return bRunInEditor;
}

FText AFrameCounterActor::BuildDisplayText() const
{
	return FrameCounter::BuildText(Source, bFramesOnly, GetEffectiveRate(), StartTimecode, CustomRun.GetElapsed());
}

void AFrameCounterActor::ResetCounter()
{
	const bool bWasPaused = CustomRun.IsPaused();
	CustomRun = FFrameCounterRun();
	CustomRun.Reset();
	if (bWasPaused)
	{
		CustomRun.SetPaused(true);
	}
	RefreshText(true);
}

void AFrameCounterActor::TogglePause()
{
	SetCounterPaused(!CustomRun.IsPaused());
}

void AFrameCounterActor::SetCounterPaused(bool bPaused)
{
	CustomRun.SetPaused(bPaused);
	RefreshText(true);
}

bool AFrameCounterActor::IsCounterPaused() const
{
	return CustomRun.IsPaused();
}

void AFrameCounterActor::SetStartTimecode(FTimecode NewStart)
{
	StartTimecode = NewStart;
	RefreshText(true);
}

int64 AFrameCounterActor::GetCustomFramesElapsed() const
{
	return static_cast<int64>(FMath::FloorToDouble(CustomRun.GetElapsed() * GetEffectiveRate()));
}

float AFrameCounterActor::GetEffectiveRate() const
{
	return FrameCounter::ResolveRate(bSyncToTimecodeRate, UpdateRate);
}

void AFrameCounterActor::SetSource(EFrameCounterSource NewSource)
{
	Source = NewSource;
	RefreshText(true);
}

void AFrameCounterActor::SetFramesOnly(bool bNewFramesOnly)
{
	bFramesOnly = bNewFramesOnly;
	RefreshText(true);
}

void AFrameCounterActor::SetTextColor(FLinearColor NewColor)
{
	TextColor = NewColor;
	ApplySettings();
}

void AFrameCounterActor::SetUpdateRate(float NewRate)
{
	UpdateRate = FMath::Clamp(NewRate, 1.0f, 240.0f);
	RefreshText(true);
}

void AFrameCounterActor::SetTextSize(float NewSize)
{
	TextSize = FMath::Max(NewSize, 1.0f);
	ApplySettings();
}

void AFrameCounterActor::SetSyncToTimecodeRate(bool bNewSync)
{
	bSyncToTimecodeRate = bNewSync;
	RefreshText(true);
}

void AFrameCounterActor::ApplySettings()
{
	if (TextRender)
	{
		TextRender->SetTextRenderColor(TextColor.ToFColor(true));
		TextRender->SetWorldSize(TextSize);
	}
}

void AFrameCounterActor::RefreshText(bool bForce)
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
