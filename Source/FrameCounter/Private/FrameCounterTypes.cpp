#include "FrameCounterTypes.h"

#include "Misc/App.h"
#include "Misc/DateTime.h"

float FrameCounter::GetTimecodeRate()
{
	const FFrameRate FrameRate = FApp::GetTimecodeFrameRate();
	return FrameRate.IsValid() ? static_cast<float>(FrameRate.AsDecimal()) : 0.0f;
}

float FrameCounter::ResolveRate(bool bSyncToTimecodeRate, float ManualRate)
{
	float Rate = ManualRate;
	if (bSyncToTimecodeRate)
	{
		const float TimecodeRate = GetTimecodeRate();
		if (TimecodeRate > 0.0f)
		{
			Rate = TimecodeRate;
		}
	}
	return FMath::Clamp(Rate, 1.0f, 240.0f);
}

FText FrameCounter::BuildText(EFrameCounterSource Source, bool bFramesOnly, float Rate,
	const FTimecode& CustomStart, double CustomElapsedSeconds)
{
	const float SafeRate = FMath::Max(Rate, 1.0f);

	int32 Hours = 0;
	int32 Minutes = 0;
	int32 Seconds = 0;
	int32 Frames = 0;

	if (Source == EFrameCounterSource::Timecode)
	{
		const FTimecode Timecode = FApp::GetTimecode();
		Hours = Timecode.Hours;
		Minutes = Timecode.Minutes;
		Seconds = Timecode.Seconds;
		Frames = Timecode.Frames;
	}
	else if (Source == EFrameCounterSource::Custom)
	{
		// Frames per labelled second (e.g. 23.976 counts as 24-frame non-drop timecode).
		const int64 FrameBase = FMath::Max(FMath::RoundToInt(SafeRate), 1);
		const int64 FramesPerDay = FrameBase * 60 * 60 * 24;

		const int64 StartFrames =
			((static_cast<int64>(FMath::Max(CustomStart.Hours, 0)) * 60 + FMath::Clamp(CustomStart.Minutes, 0, 59)) * 60
				+ FMath::Clamp(CustomStart.Seconds, 0, 59)) * FrameBase
			+ FMath::Clamp<int64>(CustomStart.Frames, 0, FrameBase - 1);

		const int64 ElapsedFrames = static_cast<int64>(FMath::FloorToDouble(FMath::Max(CustomElapsedSeconds, 0.0) * SafeRate));

		int64 Total = (StartFrames + ElapsedFrames) % FramesPerDay; // wrap at 24 hours like timecode
		Frames = static_cast<int32>(Total % FrameBase);	Total /= FrameBase;
		Seconds = static_cast<int32>(Total % 60);		Total /= 60;
		Minutes = static_cast<int32>(Total % 60);		Total /= 60;
		Hours = static_cast<int32>(Total);
	}
	else
	{
		// Read the clock at the moment of drawing, so the value is right even if an update is late.
		const FDateTime Now = FDateTime::Now();
		Hours = Now.GetHour();
		Minutes = Now.GetMinute();
		Seconds = Now.GetSecond();
		Frames = FMath::FloorToInt(static_cast<float>(Now.GetMillisecond()) * SafeRate / 1000.0f);
	}

	if (bFramesOnly)
	{
		return FText::FromString(FString::Printf(TEXT("%02d"), Frames));
	}

	return FText::FromString(FString::Printf(TEXT("%02d:%02d:%02d:%02d"), Hours, Minutes, Seconds, Frames));
}
