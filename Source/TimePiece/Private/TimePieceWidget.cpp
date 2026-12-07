#include "TimePieceWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"

TSharedRef<SWidget> UTimePieceWidget::RebuildWidget()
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

void UTimePieceWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// Runs in the Designer as well, so colour/size/format preview while editing.
	ApplyStyle();
	RefreshText(true);
}

void UTimePieceWidget::NativeConstruct()
{
	Super::NativeConstruct();

	CustomRun.Reset();
	ApplyStyle();
	RefreshText(true);
}

void UTimePieceWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Check every frame, redraw only when the number changes (no timer, so no dropped frames).
	RefreshText();
}

FText UTimePieceWidget::BuildDisplayText() const
{
	return TimePiece::BuildText(Source, bFramesOnly, GetEffectiveRate(), StartTimecode, CustomRun.GetElapsed());
}

void UTimePieceWidget::ResetCounter()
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

void UTimePieceWidget::TogglePause()
{
	SetCounterPaused(!CustomRun.IsPaused());
}

void UTimePieceWidget::SetCounterPaused(bool bPaused)
{
	CustomRun.SetPaused(bPaused);
	RefreshText(true);
}

bool UTimePieceWidget::IsCounterPaused() const
{
	return CustomRun.IsPaused();
}

void UTimePieceWidget::SetStartTimecode(FTimecode NewStart)
{
	StartTimecode = NewStart;
	RefreshText(true);
}

int64 UTimePieceWidget::GetCustomFramesElapsed() const
{
	return static_cast<int64>(FMath::FloorToDouble(CustomRun.GetElapsed() * GetEffectiveRate()));
}

float UTimePieceWidget::GetEffectiveRate() const
{
	return TimePiece::ResolveRate(bSyncToTimecodeRate, UpdateRate);
}

void UTimePieceWidget::SetSource(ETimePieceSource NewSource)
{
	Source = NewSource;
	RefreshText(true);
}

void UTimePieceWidget::SetFramesOnly(bool bNewFramesOnly)
{
	bFramesOnly = bNewFramesOnly;
	RefreshText(true);
}

void UTimePieceWidget::SetTextColor(FLinearColor NewColor)
{
	TextColor = NewColor;
	ApplyStyle();
}

void UTimePieceWidget::SetUpdateRate(float NewRate)
{
	UpdateRate = FMath::Clamp(NewRate, 1.0f, 240.0f);
	RefreshText(true);
}

void UTimePieceWidget::SetFontSize(int32 NewSize)
{
	FontSize = FMath::Max(NewSize, 0);
	ApplyStyle();
}

void UTimePieceWidget::SetSyncToTimecodeRate(bool bNewSync)
{
	bSyncToTimecodeRate = bNewSync;
	RefreshText(true);
}

void UTimePieceWidget::ApplyStyle()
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

void UTimePieceWidget::RefreshText(bool bForce)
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
