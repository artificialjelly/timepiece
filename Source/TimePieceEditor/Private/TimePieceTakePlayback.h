#pragma once

#include "CoreMinimal.h"
#include "Misc/FrameTime.h"
#include "UObject/WeakObjectPtrTemplates.h"

class ATimePieceActor;
class IMovieScenePlayer;
class ISequencer;
class UMovieSceneSequence;

/**
 * Takes play timePiece Actors back with the timecode recorded with them.
 *
 * Take Recorder gives every recorded actor a Take track (hours, minutes, seconds, frames per frame). Sequencer doesn't
 * pass that track to the actor, so this does: every frame it looks at what's playing (open Sequencers, and Level
 * Sequence Actors that are playing or paused in the editor and PIE worlds), finds the timePiece Actors bound to a
 * binding with a Take track, and shows that track's timecode on them. Counters no longer driven count live again.
 */
namespace TimePieceTakePlayback
{
	/** Sequencers that have been opened (the module adds them as they are created). */
	TArray<TWeakPtr<ISequencer>>& OpenSequencers();

	/**
	 * For every timePiece Actor Player has bound to a binding with a Take track, in its root sequence or any
	 * sequence nested in it, shows the track's timecode at RootTicks (root tick resolution) and adds it to InOutDriven.
	 */
	void DriveFromPlayer(IMovieScenePlayer& Player, FFrameTime RootTicks, TSet<TWeakObjectPtr<ATimePieceActor>>& InOutDriven);

	/** One frame: drive the counters of everything that's playing and release the ones no longer driven. */
	void Update();

	/**
	 * Update, given the take Take Recorder is recording (null when none). Everything playing that isn't that take is
	 * driven, so a performance played during the recording (takeFuse) shows its recorded timecode; the take being
	 * recorded is left alone, so the counters it records count live.
	 */
	void Update(const UMovieSceneSequence* RecordingTake);

	/** Release every counter (they count live again). */
	void ReleaseAll();
}
