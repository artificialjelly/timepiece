#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimePieceTypes.h"
#include "TimePieceActor.generated.h"

class UTextRenderComponent;

/**
 * Placeable 3D counter. Shows the system clock or engine timecode as HH:MM:SS:FF (or FF),
 * and keeps updating in the editor viewport as well as in PIE and packaged builds.
 *
 * When a recorded take plays it back, it shows the timecode the take recorded with it (its Take track), not the live time.
 */
UCLASS(Blueprintable, meta = (DisplayName = "timePiece Actor"))
class TIMEPIECE_API ATimePieceActor : public AActor
{
	GENERATED_BODY()

public:
	ATimePieceActor();

	/** Where the numbers come from. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter")
	ETimePieceSource Source = ETimePieceSource::Timecode;

	/** Show only the frame number (FF) instead of HH:MM:SS:FF. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter")
	bool bFramesOnly = false;

	/** Colour of the numbers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter")
	FLinearColor TextColor = FLinearColor::White;

	/** Count frames at the engine's timecode rate (follows changes live). Off = use Frame Rate below. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter")
	bool bSyncToTimecodeRate = true;

	/** Frame rate for System Clock and Custom Counter modes, used when Sync To Timecode Rate is off. The display redraws on every engine frame and changes exactly when the number does. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter", meta = (DisplayName = "Frame Rate", EditCondition = "!bSyncToTimecodeRate", ClampMin = "1.0", ClampMax = "240.0", UIMin = "1.0", UIMax = "120.0"))
	float UpdateRate = 24.0f;

	/** Custom Counter: the timecode it starts from. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter|Custom Counter")
	FTimecode StartTimecode = FTimecode(1, 0, 0, 0, false);

	/** Height of the characters in world units (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter", meta = (ClampMin = "1.0"))
	float TextSize = 50.0f;

	/** Keep counting in the editor viewport when not playing (the viewport must be Realtime). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter")
	bool bRunInEditor = true;

	// Use these at runtime so the change applies straight away.
	UFUNCTION(BlueprintCallable, Category = "Counter")
	void SetSource(ETimePieceSource NewSource);

	UFUNCTION(BlueprintCallable, Category = "Counter")
	void SetFramesOnly(bool bNewFramesOnly);

	UFUNCTION(BlueprintCallable, Category = "Counter")
	void SetTextColor(FLinearColor NewColor);

	UFUNCTION(BlueprintCallable, Category = "Counter")
	void SetUpdateRate(float NewRate);

	UFUNCTION(BlueprintCallable, Category = "Counter")
	void SetTextSize(float NewSize);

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

	/** True while a take playing back drives this counter: it shows the take's recorded timecode instead of counting. */
	UFUNCTION(BlueprintPure, Category = "Counter|Playback")
	bool IsShowingTakeTimecode() const;

	/** Show Timecode instead of counting, until ClearTakeTimecode. The editor calls this while a take plays this counter back. */
	void SetTakeTimecode(const FTimecode& Timecode);

	/** Count live again. */
	void ClearTakeTimecode();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Counter")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Counter")
	TObjectPtr<UTextRenderComponent> TextRender;

private:
	void ApplySettings();
	void RefreshText(bool bForce = false);
	FText BuildLiveText() const;

	/** Set while a take playing back drives the counter. */
	TOptional<FTimecode> TakeTimecode;

	FString LastShown;
	FTimePieceRun CustomRun;
};
