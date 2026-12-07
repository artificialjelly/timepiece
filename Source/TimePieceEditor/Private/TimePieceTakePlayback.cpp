#include "TimePieceTakePlayback.h"

#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Evaluation/MovieSceneEvaluationTemplateInstance.h"
#include "Evaluation/MovieSceneSequenceHierarchy.h"
#include "TimePieceActor.h"
#include "IMovieScenePlayer.h"
#include "ISequencer.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "MovieSceneSequence.h"
#include "MovieSceneTakeSection.h"
#include "MovieSceneTakeTrack.h"
#include "Recorder/TakeRecorder.h"

namespace TimePieceTakePlayback
{
	namespace
	{
		/** Counters driven last frame, so the ones no longer driven can count live again. */
		TSet<TWeakObjectPtr<ATimePieceActor>> GDriven;

		/** The Take track's timecode for the binding at LocalTicks (the sequence's own tick resolution). */
		TOptional<FTimecode> EvaluateTakeTrack(const UMovieScene& MovieScene, const FGuid& Binding, FFrameTime LocalTicks)
		{
			const UMovieSceneTrack* Track = MovieScene.FindTrack(UMovieSceneTakeTrack::StaticClass(), Binding);
			if (!Track || Track->IsEvalDisabled())
			{
				return {};
			}
			for (const UMovieSceneSection* Section : Track->GetAllSections())
			{
				const UMovieSceneTakeSection* TakeSection = Cast<UMovieSceneTakeSection>(Section);
				if (TakeSection && TakeSection->IsActive() && TakeSection->GetRange().Contains(LocalTicks.FrameNumber))
				{
					if (TOptional<UMovieSceneTakeSection::FSectionData> Data = TakeSection->Evaluate(LocalTicks))
					{
						return Data->Timecode;
					}
				}
			}
			return {};
		}

		void DriveSequence(IMovieScenePlayer& Player, UMovieSceneSequence* Sequence, FMovieSceneSequenceIDRef SequenceID,
			FFrameTime LocalTicks, TSet<TWeakObjectPtr<ATimePieceActor>>& InOutDriven)
		{
			const UMovieScene* MovieScene = Sequence ? Sequence->GetMovieScene() : nullptr;
			if (!MovieScene)
			{
				return;
			}
			for (const FMovieSceneBinding& Binding : MovieScene->GetBindings())
			{
				const TOptional<FTimecode> Timecode = EvaluateTakeTrack(*MovieScene, Binding.GetObjectGuid(), LocalTicks);
				if (!Timecode.IsSet())
				{
					continue;
				}
				for (const TWeakObjectPtr<>& Bound : Player.FindBoundObjects(Binding.GetObjectGuid(), SequenceID))
				{
					if (ATimePieceActor* Counter = Cast<ATimePieceActor>(Bound.Get()))
					{
						Counter->SetTakeTimecode(Timecode.GetValue());
						InOutDriven.Add(Counter);
					}
				}
			}
		}

		FFrameTime ToRootTicks(IMovieScenePlayer& Player, const FQualifiedFrameTime& Time)
		{
			const UMovieSceneSequence* Root = Player.GetEvaluationTemplate().GetRootSequence();
			const UMovieScene* RootScene = Root ? Root->GetMovieScene() : nullptr;
			return RootScene ? ConvertFrameTime(Time.Time, Time.Rate, RootScene->GetTickResolution()) : Time.Time;
		}
	}

	TArray<TWeakPtr<ISequencer>>& OpenSequencers()
	{
		static TArray<TWeakPtr<ISequencer>> Sequencers;
		return Sequencers;
	}

	void DriveFromPlayer(IMovieScenePlayer& Player, FFrameTime RootTicks, TSet<TWeakObjectPtr<ATimePieceActor>>& InOutDriven)
	{
		FMovieSceneRootEvaluationTemplateInstance& Template = Player.GetEvaluationTemplate();
		UMovieSceneSequence* Root = Template.GetRootSequence();
		if (!Root)
		{
			return;
		}
		DriveSequence(Player, Root, MovieSceneSequenceID::Root, RootTicks, InOutDriven);

		if (const FMovieSceneSequenceHierarchy* Hierarchy = Template.GetHierarchy())
		{
			for (const TPair<FMovieSceneSequenceID, FMovieSceneSubSequenceData>& Pair : Hierarchy->AllSubSequenceData())
			{
				const FFrameTime LocalTicks = Pair.Value.RootToSequenceTransform.TransformTime(RootTicks);
				if (Pair.Value.PlayRange.Value.Contains(LocalTicks.FrameNumber))
				{
					DriveSequence(Player, Pair.Value.GetSequence(), Pair.Key, LocalTicks, InOutDriven);
				}
			}
		}
	}

	void Update()
	{
		const UTakeRecorder* Recorder = UTakeRecorder::GetActiveRecorder();
		Update(Recorder ? Recorder->GetSequence() : nullptr);
	}

	void Update(const UMovieSceneSequence* RecordingTake)
	{
		TSet<TWeakObjectPtr<ATimePieceActor>> Driven;
		auto IsRecording = [RecordingTake](IMovieScenePlayer& Player)
		{
			return RecordingTake && Player.GetEvaluationTemplate().GetRootSequence() == RecordingTake;
		};

		// The take being recorded (open in Sequencer while it records) is skipped: its counters count live.
		{
			TArray<TWeakPtr<ISequencer>>& Sequencers = OpenSequencers();
			for (int32 Index = Sequencers.Num() - 1; Index >= 0; --Index)
			{
				TSharedPtr<ISequencer> Sequencer = Sequencers[Index].Pin();
				if (!Sequencer.IsValid())
				{
					Sequencers.RemoveAt(Index);
					continue;
				}
				if (!IsRecording(*Sequencer))
				{
					DriveFromPlayer(*Sequencer, ToRootTicks(*Sequencer, Sequencer->GetGlobalTime()), Driven);
				}
			}

			if (GEngine)
			{
				for (const FWorldContext& Context : GEngine->GetWorldContexts())
				{
					UWorld* World = Context.World();
					if (!World || (Context.WorldType != EWorldType::Editor && Context.WorldType != EWorldType::PIE))
					{
						continue;
					}
					for (TActorIterator<ALevelSequenceActor> It(World); It; ++It)
					{
						ULevelSequencePlayer* Player = It->GetSequencePlayer();
						if (Player && (Player->IsPlaying() || Player->IsPaused()) && !IsRecording(*Player))
						{
							DriveFromPlayer(*Player, ToRootTicks(*Player, Player->GetCurrentTime()), Driven);
						}
					}
				}
			}
		}

		for (const TWeakObjectPtr<ATimePieceActor>& Weak : GDriven)
		{
			ATimePieceActor* Counter = Weak.Get();
			if (Counter && !Driven.Contains(Weak))
			{
				Counter->ClearTakeTimecode();
			}
		}
		GDriven = MoveTemp(Driven);
	}

	void ReleaseAll()
	{
		for (const TWeakObjectPtr<ATimePieceActor>& Weak : GDriven)
		{
			if (ATimePieceActor* Counter = Weak.Get())
			{
				Counter->ClearTakeTimecode();
			}
		}
		GDriven.Reset();
	}
}
