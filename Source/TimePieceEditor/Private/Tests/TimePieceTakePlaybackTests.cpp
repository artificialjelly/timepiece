// Take playback: a counter bound in a playing sequence shows its Take track's timecode, and counts live again after.
// Spawns one timePiece Actor and a Level Sequence Actor in the editor world and removes them.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "Engine/World.h"
#include "TimePieceActor.h"
#include "TimePieceTakePlayback.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "MovieSceneTakeSection.h"
#include "MovieSceneTakeTrack.h"

namespace TimePieceTakeTest
{
	/** A counter (Custom Counter, paused at 01:00:00:00) bound in a 10 s sequence whose Take track reads 14:22:05:FF. */
	struct FScope
	{
		FScope()
		{
			World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
			if (!World)
			{
				return;
			}
			Counter = World->SpawnActor<ATimePieceActor>();
			Counter->Source = ETimePieceSource::Custom;
			Counter->StartTimecode = FTimecode(1, 0, 0, 0, false);
			Counter->SetCounterPaused(true);

			Sequence = NewObject<ULevelSequence>(GetTransientPackage(), NAME_None, RF_Transient);
			Sequence->Initialize();
			UMovieScene* MovieScene = Sequence->GetMovieScene();
			MovieScene->SetTickResolutionDirectly(FFrameRate(24000, 1));
			MovieScene->SetDisplayRate(FFrameRate(24, 1));
			MovieScene->SetPlaybackRange(TRange<FFrameNumber>(0, 240000));

			const FGuid Guid = MovieScene->AddPossessable(TEXT("TimePieceActor"), ATimePieceActor::StaticClass());
			Sequence->BindPossessableObject(Guid, *Counter, World);

			UMovieSceneTakeTrack* Track = MovieScene->AddTrack<UMovieSceneTakeTrack>(Guid);
			UMovieSceneTakeSection* Section = Cast<UMovieSceneTakeSection>(Track->CreateNewSection());
			Section->SetRange(TRange<FFrameNumber>(0, 240000));
			Track->AddSection(*Section);
			Section->HoursCurve.SetDefault(14);
			Section->MinutesCurve.SetDefault(22);
			Section->SecondsCurve.SetDefault(5);
			Section->SubFramesCurve.SetDefault(0.f);
			Section->RateCurve.SetDefault(24.f);
			Section->FramesCurve.GetData().AddKey(FFrameNumber(0), 0);
			Section->FramesCurve.GetData().AddKey(FFrameNumber(36000), 11); // display frame 36

			Player = ULevelSequencePlayer::CreateLevelSequencePlayer(World, Sequence, FMovieSceneSequencePlaybackSettings(), PlayerActor);
		}

		~FScope()
		{
			TimePieceTakePlayback::ReleaseAll();
			if (Player)
			{
				Player->Stop();
			}
			if (PlayerActor)
			{
				PlayerActor->Destroy();
			}
			if (Counter)
			{
				Counter->Destroy();
			}
		}

		UWorld* World = nullptr;
		ATimePieceActor* Counter = nullptr;
		ULevelSequence* Sequence = nullptr;
		ULevelSequencePlayer* Player = nullptr;
		ALevelSequenceActor* PlayerActor = nullptr;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTimePieceTakePlaybackTest, "TimePiece.Playback.ShowsTakeTimecode",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTimePieceTakePlaybackTest::RunTest(const FString& Parameters)
{
	TimePieceTakeTest::FScope Scope;
	if (!TestNotNull(TEXT("Counter spawned"), Scope.Counter) || !TestNotNull(TEXT("Player created"), Scope.Player))
	{
		return false;
	}
	ATimePieceActor* Counter = Scope.Counter;
	const FString Live = Counter->BuildDisplayText().ToString();
	TestEqual(TEXT("Counts live before playback"), Live, FString(TEXT("01:00:00:00")));

	// Paused at display frame 36: the Take track reads 14:22:05:11 there.
	Scope.Player->Play();
	Scope.Player->Pause();
	Scope.Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(FFrameTime(36), EUpdatePositionMethod::Jump));

	TSet<TWeakObjectPtr<ATimePieceActor>> Driven;
	TimePieceTakePlayback::DriveFromPlayer(*Scope.Player, FFrameTime(36000), Driven);
	TestTrue(TEXT("The bound counter is driven"), Driven.Contains(Counter));
	TestTrue(TEXT("Showing the take's timecode"), Counter->IsShowingTakeTimecode());
	TestEqual(TEXT("The Take track's timecode"), Counter->BuildDisplayText().ToString(), FString(TEXT("14:22:05:11")));

	Counter->bFramesOnly = true;
	TestEqual(TEXT("Frames only"), Counter->BuildDisplayText().ToString(), FString(TEXT("11")));
	Counter->bFramesOnly = false;

	// The per-frame update finds the paused Level Sequence Actor by itself.
	Counter->ClearTakeTimecode();
	TimePieceTakePlayback::Update();
	TestEqual(TEXT("Update: driven by the paused player"), Counter->BuildDisplayText().ToString(), FString(TEXT("14:22:05:11")));

	// While a take records: a performance playing alongside it (takeFuse) is still driven; the take being recorded isn't.
	Counter->ClearTakeTimecode();
	ULevelSequence* OtherTake = NewObject<ULevelSequence>(GetTransientPackage(), NAME_None, RF_Transient);
	OtherTake->Initialize();
	TimePieceTakePlayback::Update(OtherTake);
	TestEqual(TEXT("Recording another take: the playing performance still shows its timecode"), Counter->BuildDisplayText().ToString(), FString(TEXT("14:22:05:11")));
	TimePieceTakePlayback::Update(Scope.Sequence);
	TestFalse(TEXT("Recording this sequence: its counter counts live"), Counter->IsShowingTakeTimecode());

	// The player stops: the next update lets the counter count live again.
	Scope.Player->Stop();
	TimePieceTakePlayback::Update();
	TestFalse(TEXT("Stopped: no longer showing the take"), Counter->IsShowingTakeTimecode());
	TestEqual(TEXT("Stopped: live again"), Counter->BuildDisplayText().ToString(), Live);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
