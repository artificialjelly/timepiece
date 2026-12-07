# Frame Counter (UE 5.8) — v1.0.0

Shows a running **HH:MM:SS:FF** counter, or just the frame number (**FF**), on screen or in the level. It's handy for checking sync, latency and dropped frames: point a camera at the counter, or put it in front of a recording.

It comes in two forms:
- **Frame Counter Widget**: a UMG widget for the screen or HUD.
- **Frame Counter Actor**: a placeable 3D text actor for the level. It also counts in the editor viewport.

## What it counts

| Source | Shows |
|---|---|
| **System Clock** (default) | The computer's local time. Frames come from the milliseconds at the frame rate. The time is read at the moment of drawing, so a late update never shows a stale value. |
| **Engine Timecode** | The engine's current timecode (`FApp::GetTimecode()`): your timecode provider, such as genlock or LTC, or the engine's default. |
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
- To style the text yourself, make a Widget Blueprint with **Frame Counter Widget** as its parent and add a Text widget named **`CounterText`**. It's picked up automatically. Without one, the widget builds its own text.

Actor only:
- **Text Size**: character height in cm (default 50).
- **Run In Editor** (on): keep counting in the editor viewport when not playing. The viewport must be set to **Realtime**.

The display redraws every engine frame, but only changes when the number changes.

## Blueprint functions
Use these at runtime so a change applies straight away:
- `SetSource`, `SetFramesOnly`, `SetTextColor`, `SetUpdateRate`, `SetSyncToTimecodeRate`, `SetFontSize` (widget) / `SetTextSize` (actor).
- `GetEffectiveRate`: the frame rate in use right now.
- `BuildDisplayText`: the text the counter would show right now.

Custom Counter only:
- `ResetCounter` and `TogglePause` (also buttons in the Details panel), plus `SetCounterPaused` and `IsCounterPaused`.
- `SetStartTimecode`.
- `GetCustomFramesElapsed`: frames counted since Start Timecode.

C++ helpers are in the `FrameCounter` namespace (`FrameCounterTypes.h`): `BuildText`, `GetTimecodeRate`, `ResolveRate`.

## Install
1. Close the Unreal Editor.
2. Unzip the release into your project's `Plugins` folder, so you get `Plugins/FrameCounter/FrameCounter.uplugin`. Or clone this repo there.
3. Open the project. The plugin is enabled from **Edit > Plugins > UI > Frame Counter**.

It's a runtime module, so it works in the editor, in PIE and in packaged builds.

## Versioning
- The version lives in `FrameCounter.uplugin`:
  - **`VersionName`** is `MAJOR.MINOR.PATCH`;
  - **`Version`** is a whole number that goes up by one with every release, which is how Unreal compares versions.
- **MAJOR**: changes that break existing Blueprints or saved settings (renamed or removed properties or functions).
- **MINOR**: new features that keep working with what's there.
- **PATCH**: fixes only.
- Each release gets a git tag `vMAJOR.MINOR.PATCH` and a line in the changelog below. The version in this README's title must match the `.uplugin`.

## Changelog
### 1.0.0
- First release.
  - **Frame Counter Widget** (UMG) and **Frame Counter Actor** (3D text that also counts in the editor viewport).
  - Sources: System Clock, Engine Timecode and Custom Counter (start timecode, reset, pause).
  - `HH:MM:SS:FF` or frames only, at the timecode rate or a chosen frame rate, in a chosen colour and size.
