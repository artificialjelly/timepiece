#include "FrameCounterWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"

TSharedRef<SWidget> UFrameCounterWidget::RebuildWidget()
{
	// Used directly from C++ (or a Widget Blueprint with an empty hierarchy): make our own Text widget.
	if (WidgetTree && !WidgetTree->RootWidget && !CounterText)
	{
		CounterText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CounterText"));
		CounterText->SetJustification(ETextJustify::Center);
		WidgetTree->RootWidget = CounterText;
	}

	return Super::RebuildWidget();
}

void UFrameCounterWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// Runs in the Designer as well, so colour/size/format preview while editing.
	ApplyStyle();
	RefreshText(true);
}

void UFrameCounterWidget::NativeConstruct()
{
	Super::NativeConstruct();

	CustomRun.Reset();
	ApplyStyle();
	RefreshText(true);
}

void UFrameCounterWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Check every frame, redraw only when the number changes (no timer, so no dropped frames).
	RefreshText();
}

FText UFrameCounterWidget::BuildDisplayText() const
{
	return FrameCounter::BuildText(Source, bFramesOnly, GetEffectiveRate(), StartTimecode, CustomRun.GetElapsed());
}

void UFrameCounterWidget::ResetCounter()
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

void UFrameCounterWidget::TogglePause()
{
	SetCounterPaused(!CustomRun.IsPaused());
}

void UFrameCounterWidget::SetCounterPaused(bool bPaused)
{
	CustomRun.SetPaused(bPaused);
	RefreshText(true);
}

bool UFrameCounterWidget::IsCounterPaused() const
{
	return CustomRun.IsPaused();
}

void UFrameCounterWidget::SetStartTimecode(FTimecode NewStart)
{
	StartTimecode = NewStart;
	RefreshText(true);
}

int64 UFrameCounterWidget::GetCustomFramesElapsed() const
{
	return static_cast<int64>(FMath::FloorToDouble(CustomRun.GetElapsed() * GetEffectiveRate()));
}

float UFrameCounterWidget::GetEffectiveRate() const
{
	return FrameCounter::ResolveRate(bSyncToTimecodeRate, UpdateRate);
}

void UFrameCounterWidget::SetSource(EFrameCounterSource NewSource)
{
	Source = NewSource;
	RefreshText(true);
}

void UFrameCounterWidget::SetFramesOnly(bool bNewFramesOnly)
{
	bFramesOnly = bNewFramesOnly;
	RefreshText(true);
}

void UFrameCounterWidget::SetTextColor(FLinearColor NewColor)
{
	TextColor = NewColor;
	ApplyStyle();
}

void UFrameCounterWidget::SetUpdateRate(float NewRate)
{
	UpdateRate = FMath::Clamp(NewRate, 1.0f, 240.0f);
	RefreshText(true);
}

void UFrameCounterWidget::SetFontSize(int32 NewSize)
{
	FontSize = FMath::Max(NewSize, 0);
	ApplyStyle();
}

void UFrameCounterWidget::SetSyncToTimecodeRate(bool bNewSync)
{
	bSyncToTimecodeRate = bNewSync;
	RefreshText(true);
}

void UFrameCounterWidget::ApplyStyle()
{
	if (!CounterText)
	{
		return;
	}

	CounterText->SetColorAndOpacity(FSlateColor(TextColor));

	if (FontSize > 0)
	{
		FSlateFontInfo Font = CounterText->GetFont();
		Font.Size = FontSize;
		CounterText->SetFont(Font);
	}
}

void UFrameCounterWidget::RefreshText(bool bForce)
{
	if (!CounterText)
	{
		return;
	}

	const FText NewText = BuildDisplayText();
	const FString& NewString = NewText.ToString();

	if (bForce || NewString != LastShown)
	{
		LastShown = NewString;
		CounterText->SetText(NewText);
	}
}
