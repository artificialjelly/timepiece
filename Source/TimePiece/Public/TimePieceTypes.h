#pragma once

#include "CoreMinimal.h"
#include "HAL/PlatformTime.h"
#include "Misc/Timecode.h"
#include "TimePieceTypes.generated.h"

UENUM(BlueprintType)
enum class ETimePieceSource : uint8
{
	Clock		UMETA(DisplayName = "System Clock"),
	Timecode	UMETA(DisplayName = "Engine Timecode"),
	Custom		UMETA(DisplayName = "Custom Counter")
};

/** Stopwatch for the Custom Counter. Uses the high-resolution platform clock, so frames are never lost. */
struct TIMEPIECE_API FTimePieceRun
{
	void Reset()
	{
		StartSeconds = FPlatformTime::Seconds();
		PausedElapsed = 0.0;
	}

	bool IsStarted() const { return StartSeconds >= 0.0; }
	bool IsPaused() const { return bPaused; }

	double GetElapsed() const
	{
		if (!IsStarted())
		{
			return 0.0;
		}
		return bPaused ? PausedElapsed : FPlatformTime::Seconds() - StartSeconds;
	}

	void SetPaused(bool bNewPaused)
	{
		if (!IsStarted())
		{
			Reset();
		}
		if (bNewPaused == bPaused)
		{
			return;
		}
		if (bNewPaused)
		{
			PausedElapsed = GetElapsed();
			bPaused = true;
		}
		else
		{
			StartSeconds = FPlatformTime::Seconds() - PausedElapsed;
			bPaused = false;
		}
	}

private:
	double StartSeconds = -1.0;
	double PausedElapsed = 0.0;
	bool bPaused = false;
};

namespace TimePiece
{
	/**
	 * Builds "HH:MM:SS:FF" (or "FF") for the current moment.
	 * Rate is the fps for FF in System Clock and Custom Counter modes.
	 * CustomStart / CustomElapsedSeconds are only used in Custom Counter mode.
	 */
	TIMEPIECE_API FText BuildText(ETimePieceSource Source, bool bFramesOnly, float Rate,
		const FTimecode& CustomStart = FTimecode(), double CustomElapsedSeconds = 0.0);

	/** The engine's current timecode rate in fps (from the timecode provider, or the project default). */
	TIMEPIECE_API float GetTimecodeRate();

	/** Timecode rate when syncing, otherwise the manual rate. Always at least 1. */
	TIMEPIECE_API float ResolveRate(bool bSyncToTimecodeRate, float ManualRate);
}
