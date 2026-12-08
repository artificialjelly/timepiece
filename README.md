# timePiece (UE 5.8) — v2.1.0

Shows a running **HH:MM:SS:FF** counter, or just the frame number (**FF**), on screen or in the level. It's handy for checking sync, latency and dropped frames: point a camera at the counter, or put it in front of a recording.

It comes in two forms:
- **timePiece Widget**: a UMG widget for the screen or HUD.
- **timePiece Actor**: a placeable 3D text actor for the level. It also counts in the editor viewport.

## What it counts

| Source | Shows |
|---|---|
| **System Clock** | The computer's local time. Frames come from the milliseconds at the frame rate. The time is read at the moment of drawing, so a late update never shows a stale value. |
| **Engine Timecode** (default) | The engine's current timecode (`FApp::GetTimecode()`): your timecode provider, such as genlock or LTC, or the engine's default. |
| **Custom Counter** | A stopwatch-style counter that starts at **Start Timecode** (default `01:00:00:00`) and counts up at the frame rate. It can be reset and paused. It uses the high-resolution system clock, so it never skips or loses frames, and it wraps at 24 hours like timecode. |

## Settings
Both the widget and the actor have these settings, in the **Counter** category:

| Setting | Meaning |
|---|---|
| **Source** | System Clock, Engine Timecode or Custom Counter. |
| **Frames Only** | Show only `FF` instead of `HH:MM:SS:FF`. |
| **Text Color** | Colour of the numbers. |
| **Sync To Timecode Rate** (on) | Count frames at the engine's timecode rate, following changes live. Turn it off to use **Frame Rate**. |
| **Frame Rate** (24) | The frame rate when not synced (1–240 fps). For non-whole rates such as 23.976, the frame number counts to the rounded rate (24, non-drop). |
| **Start Timecode** | Where the Custom Counter starts. |

Widget only:
- **Font Size** (48). Set it to 0 to keep the font size of your own Text widget.
- To style the text yourself, make a Widget Blueprint with **timePiece Widget** as its parent and add a Text widget named **`CounterText`**. It's picked up automatically. Without one, the widget builds its own text.

Actor only:
- **Text Size**: character height in cm (default 50).
- **Run In Editor** (on): keep counting in the editor viewport when not playing. The viewport must be set to **Realtime**.

The display redraws every engine frame, but only changes when the number changes.

## Takes play back the recorded timecode (actor)
When a take that recorded a **timePiece Actor** plays back, the counter shows the timecode the take recorded with it, not the live time.
- Take Recorder gives every recorded actor a **Take** track (hours, minutes, seconds, frames). Sequencer doesn't pass it to the actor, so the plugin's editor module does: every frame it reads the Take track at the playhead and shows it on the counter the take plays.
- Works in Sequencer, and with Level Sequence Actors playing or paused in the editor and PIE (takeFuse playback included). Nothing extra is recorded, so takes recorded before v1.1.0 work too.
- When playback stops (or the take is closed), the counter counts live again.
- While a take is recording, the counters in the take being recorded count live. Takes playing alongside the recording (for example a performance takeFuse plays into it) still show their recorded timecode.
- It's the take's timecode, so it matches counters on **Engine Timecode**. A counter on System Clock or Custom Counter shows the take's timecode on playback, not what it counted.
- Not in packaged builds (it runs in the editor module); Movie Render Queue is untested. Not for the widget, which Take Recorder can't record.

## Blueprint functions
Use these at runtime so a change applies straight away:
- `SetSource`, `SetFramesOnly`, `SetTextColor`, `SetUpdateRate`, `SetSyncToTimecodeRate`, `SetFontSize` (widget) / `SetTextSize` (actor).
- `GetEffectiveRate`: the frame rate in use right now.
- `BuildDisplayText`: the text the counter would show right now.

Custom Counter only:
- `ResetCounter` and `TogglePause` (also buttons in the Details panel), plus `SetCounterPaused` and `IsCounterPaused`.
- `SetStartTimecode`.
- `GetCustomFramesElapsed`: frames counted since Start Timecode.

C++ helpers are in the `TimePiece` namespace (`TimePieceTypes.h`): `BuildText`, `GetTimecodeRate`, `ResolveRate`.

## Install
1. Close the Unreal Editor.
2. Unzip the release into your project's `Plugins` folder, so you get `Plugins/TimePiece/TimePiece.uplugin`. Or clone this repo there.
3. Open the project. The plugin is enabled from **Edit > Plugins > UI > timePiece**.

It's a runtime module, so it works in the editor, in PIE and in packaged builds.

## Versioning
- The version lives in `TimePiece.uplugin`:
  - **`VersionName`** is `MAJOR.MINOR.PATCH`;
  - **`Version`** is a whole number that goes up by one with every release, which is how Unreal compares versions.
- **MAJOR**: changes that break existing Blueprints or saved settings (renamed or removed properties or functions).
- **MINOR**: new features that keep working with what's there.
- **PATCH**: fixes only.
- Each release gets a git tag `vMAJOR.MINOR.PATCH` and a line in the changelog below. The version in this README's title must match the `.uplugin`.

## Changelog
### 2.1.0
- **New counters default to Engine Timecode** (was System Clock), for both the actor and the widget, so they match the timecode takes record. Counters already placed that were left on the old default (System Clock) also switch to Engine Timecode, because Unreal doesn't save values that match the default. Set Source back to System Clock on any you want to keep on the computer's clock.

### 2.0.1
- **Takes played during a recording show their recorded timecode.** While Take Recorder was recording, every counter counted live, including the one in a performance takeFuse plays back into the take. Now only the take being recorded is left counting live.

### 2.0.0
- **Renamed from Frame Counter to timePiece.** Plugin `TimePiece`, modules `TimePiece` / `TimePieceEditor`, classes `ATimePieceActor`, `UTimePieceWidget`, `ETimePieceSource`, C++ namespace `TimePiece`. Redirects in `Config/DefaultTimePiece.ini` keep levels, takes and Blueprints made with Frame Counter working. Delete the old `Plugins/FrameCounter` folder when you install this.
- **Takes play the timePiece Actor back with their recorded timecode** (the Take track Take Recorder already records), instead of the live time, in Sequencer and with Level Sequence Actors in the editor and PIE.
- New editor module (**TimePieceEditor**). The plugin now needs the **Takes** plugin.
- Blueprint: `IsShowingTakeTimecode`.
- Tests: `TimePiece.Playback`.

### 1.0.0
- First release.
  - **Frame Counter Widget** (UMG) and **Frame Counter Actor** (3D text that also counts in the editor viewport).
  - Sources: System Clock, Engine Timecode and Custom Counter (start timecode, reset, pause).
  - `HH:MM:SS:FF` or frames only, at the timecode rate or a chosen frame rate, in a chosen colour and size.
