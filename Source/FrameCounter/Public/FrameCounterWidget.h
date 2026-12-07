#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FrameCounterTypes.h"
#include "FrameCounterWidget.generated.h"

class UTextBlock;

/**
 * Shows HH:MM:SS:FF (or just FF) from the system clock or the engine timecode.
 * Works on its own (it builds its own Text widget), or as the parent of a Widget Blueprint.
 * In a Widget Blueprint, a Text widget named "CounterText" is picked up automatically.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Frame Counter Widget"))
class FRAMECOUNTER_API UFrameCounterWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Where the numbers come from. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter", meta = (ExposeOnSpawn = true))
	EFrameCounterSource Source = EFrameCounterSource::Clock;

	/** Show only the frame number (FF) instead of HH:MM:SS:FF. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter", meta = (ExposeOnSpawn = true))
	bool bFramesOnly = false;

	/** Colour of the numbers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter", meta = (ExposeOnSpawn = true))
	FLinearColor TextColor = FLinearColor::White;

	/** Count frames at the engine's timecode rate (follows changes live). Off = use Frame Rate below. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter", meta = (ExposeOnSpawn = true))
	bool bSyncToTimecodeRate = true;

	/** Frame rate for System Clock and Custom Counter modes, used when Sync To Timecode Rate is off. The display redraws on every engine frame and changes exactly when the number does. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter", meta = (ExposeOnSpawn = true, DisplayName = "Frame Rate", EditCondition = "!bSyncToTimecodeRate", ClampMin = "1.0", ClampMax = "240.0", UIMin = "1.0", UIMax = "120.0"))
	float UpdateRate = 24.0f;

	/** Custom Counter: the timecode it starts from. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter|Custom Counter", meta = (ExposeOnSpawn = true))
	FTimecode StartTimecode = FTimecode(1, 0, 0, 0, false);

	/** Font size of the numbers. 0 = keep whatever font size the Text widget already has. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter", meta = (ExposeOnSpawn = true, ClampMin = "0"))
	int32 FontSize = 48;

	// Use these at runtime so the change applies straight away.
	UFUNCTION(BlueprintCallable, Category = "Counter")
	void SetSource(EFrameCounterSource NewSource);

	UFUNCTION(BlueprintCallable, Category = "Counter")
	void SetFramesOnly(bool bNewFramesOnly);

	UFUNCTION(BlueprintCallable, Category = "Counter")
	void SetTextColor(FLinearColor NewColor);

	UFUNCTION(BlueprintCallable, Category = "Counter")
	void SetUpdateRate(float NewRate);

	UFUNCTION(BlueprintCallable, Category = "Counter")
	void SetFontSize(int32 NewSize);

	UFUNCTION(BlueprintCallable, Category = "Counter")
	void SetSyncToTimecodeRate(bool bNewSync);

	/** The frame rate actually in use right now (timecode rate when syncing, otherwise Frame Rate). */
	UFUNCTION(BlueprintPure, Category = "Counter")
	float GetEffectiveRate() const;

	/** Custom Counter: go back to Start Timecode and count from there. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Counter|Custom Counter")
	void ResetCounter();

	/** Custom Counter: pause or resume counting. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Counter|Custom Counter")
	void TogglePause();

	UFUNCTION(BlueprintCallable, Category = "Counter|Custom Counter")
	void SetCounterPaused(bool bPaused);

	UFUNCTION(BlueprintPure, Category = "Counter|Custom Counter")
	bool IsCounterPaused() const;

	UFUNCTION(BlueprintCallable, Category = "Counter|Custom Counter")
	void SetStartTimecode(FTimecode NewStart);

	/** Custom Counter: frames counted since Start Timecode. */
	UFUNCTION(BlueprintPure, Category = "Counter|Custom Counter")
	int64 GetCustomFramesElapsed() const;

	/** The text the counter would show right now. */
	UFUNCTION(BlueprintPure, Category = "Counter")
	FText BuildDisplayText() const;

protected:
	/** Optional: add a Text widget with this name in a child Widget Blueprint to style it yourself. */
	UPROPERTY(BlueprintReadOnly, Category = "Counter", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CounterText;

	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void ApplyStyle();
	void RefreshText(bool bForce = false);

	FString LastShown;
	FFrameCounterRun CustomRun;
};
