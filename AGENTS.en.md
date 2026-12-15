# ISO Recorder — project state and instructions for the next model

*English copy maintained in this fork. The Polish `AGENTS.md` is the upstream original and may lag behind this file.*

This file is the entry point. Read it in full before you change anything. State as of 2026-12-15, version **4.2**. Releases since 2.0 are published as a Release on GitHub.

## 1. What it is

A native Windows program for recording 1–16 video channels with audio simultaneously ("ISO recording").
C++20, Qt 6 Widgets, GStreamer. One channel = one `GstPipeline`; a failure of one channel does not affect the others.

The project owner writes in Polish and must be answered in Polish. The program interface is English by default,
with PL, DE, ES, IT, FR translations.

## 2. Documents — what is what

| File | Role |
|---|---|
| `AGENTS.md` | this file: state, working rules, pitfalls, next stages |
| `instrukcja_koncowa.md` | the **binding** specification; it overrides `instrukcja.md`. Ch. 3 — mechanisms (pause, split, inputs, outputs, segments), ch. 5 — interface, ch. 6 — version plan |
| `instrukcja.md` | the original specification (background, full list of target features) |
| `rozmowa.md` | another model's critique of the original specification (background) |
| `README.md` | program description for GitHub — **entirely in English** (owner's decision) |
| `docs/User-Guide.md`, `docs/Remote-Control.md` | user guide and remote control (in English); update with every feature change |
| `CHANGELOG.md` | version history in English (since 2026-12-05), written for the user |
| `mockup/`, `interfejs.png` | the look-and-feel reference |
| `docs/zrzut_<wersja>.png` | window screenshot for each version |

## 3. What works (4.0)

- **Inputs**: test generator, screen and single window (`d3d11screencapturesrc`), camera with picture-size selection
  (`mfvideosrc`), SRT, RTSP and NDI (`fallbacksrc`; NDI: list of network sources in the Device field), DeckLink (since 3.1,
  card fields since 4.2), WebRTC/WHEP (since 3.3); audio: test signal, silence, system audio (loopback) and WASAPI
  inputs, with volume control.
- **Recording**: H.264, H.265, AV1 and ProRes + AAC to MKV, MPEG‑TS, MP4 and MOV (including growing); the encoder is chosen
  by trial (NVENC → Quick Sync → AMF → MF → OpenH264);
  manual and automatic split; pause in the same file; a `.json` description file next to the recording.
- **Channel group**: shared start, pause and stop instant (accuracy to one frame).
- **Remote control (3.5)**: `src/app/RemoteControl.*` (OSC UDP through QUdpSocket, MIDI through winmm, a single command
  executor `runCommand`), codec `src/core/Osc.*`, settings `AppSettings::RemoteConfig`, view `MainWindow::view()/viewChanged`.
  OSC clients get the state at the sender's address (they expire after 20 s). MIDI: bindings (note/CC + channel) per command, default notes 0–90; MIDI learn in Settings (`RemoteControl::beginLearn`,
  `MidiBinding`, `remote/midiMap` stores only the differences from the defaults); CC works only once bound (sliders).
  Companion module in `companion/isorecorder` (Node, API 2.x, `~2.1.3`), documentation `docs/Remote-Control.md`.
  Tests: `--remote-selftest`, `tests\osc_test.ps1`, `npm test` and `node test/e2e.mjs` in the module. Not verified: a real Companion,
  Stream Deck, a physical MIDI controller. The OSC port has no password — the documentation warns about this.
- **Live output** of a channel, in parallel with recording: NDI or SRT; it can be switched while recording.
- **Network signal loss**: selectable — recording continues (last frame → black picture), pause, or a new part;
  automatic reconnection.
- **Source failure**: automatic channel restart (5, 10, 20, then every 30 s) and resuming recording in a new file.
- **Event log**: a daily file in `%LOCALAPPDATA%\IsoRecorder\logs` and a window in the program (wrapping, rules, export).
- **Settings**: default recording parameters for new channels, monitoring sound card, split folder template.
- **Monitoring** of one channel on a selected sound card (headphone icon on the tile, in the list, in the large preview).
- **Split to a new folder** for selected channels; **test clocks** (digital with a frame number, analog).
- **Session and channel lists**: save / load `.isorec.json`, autosave, crash recovery, recent lists.
- **Interface**: 2×2 / 3×3 / 4×4 / 2+8 tiles (since 3.6) and list view, inspector (Input / Output), control panel, large preview
  (double-click), channel order by dragging only (tiles and list rows; MOVE UP/DOWN buttons are gone since 2.3), Disks window with a write-speed test, 6 languages.
- **Resilience**: channel start and stop have a timeout — a source that does not respond does not hang the program.

Keyboard shortcuts (added in 3.5): `app/Shortcuts.*` (`ShortcutMap` + `ShortcutEditor`), the list of actions and the default
keys in `MainWindow::shortcutActions()`, execution in `runShortcut`. Only differences from the defaults are stored
(`shortcuts/<id>` in the settings). Test: `--demo 3 --keys-selftest` with `ISOREC_PROFILE`. ISO GrowingPlayer has the same code.

## 4. Next stages (ch. 6 of `instrukcja_koncowa.md`)

| Version | Scope |
|---|---|
| — | The plan from `instrukcja_koncowa.md` ch. 6 is implemented up to 3.3. Further work: things not verified on hardware (DeckLink, NVENC/AMF, full disk) and the owner's remarks |

Owner's decisions (2026-11-11) — **do not come back to these topics**:
- virtual camera output will not be done: NDI output + "Webcam" from NDI Tools is enough;
- the word "passthrough" is understood by the owner as passing the signal on (the live output does that). Recording **without
  re-encoding** came back to the plan as an encoder option (2.9) — call it "stream copy", not "passthrough",
  and always with a description of what the user gets and what they lose (the text is in the Settings window);
- the RTSP password stays in the address (that is the standard in this kind of software), with no credential store for RTSP.

Known gaps: a source that does not respond at all (start timeout) is not retried automatically;
sorting by columns in the list view; camera frame-rate selection (only size is available).

How the NDI input works (2.5): `Channel::makeNdiSource()` builds the bin `ndisrc ! ndisrcdemux` + queues + converters with
fixed "video" and "audio" pads and passes it as the `source` of the `fallbacksrc` element (set in `startPreview`, because this
property cannot be written in the text description). Pitfalls: (1) the demuxer pads appear again after every reconnection —
they are linked by a dedicated `pad-added` handler, linking from the text description works only once; (2) `restart-on-eos=true`
is required, because after a loss `ndisrc` ends the stream (EOS) instead of reporting an error; (3) only the picture switch
decides about the loss — a source without audio constantly gets substitute silence; (4) the source name lives in `InputConfig::uri`; (5) the list of sources
is provided by `Devices::ndiSources()` — a permanently running `GstDeviceMonitor` with the `Source/Network` filter, sources appear after
a few seconds. NDI|HX works (verified 2026-11-12 on NDI Screen Capture HX):
the NDI environment unpacks the picture itself and `ndisrc` delivers UYVY — this build of the plugin has no compressed picture mode.

Process shutdown (2.6): `main()` always ends through `TerminateProcess` after closing the channels and saving the settings.
A normal exit (unloading libraries after `ExitProcess`) after recording from a remote NDI source hung forever:
a "zombie" process was left (HasExited = true, 1 thread, `taskkill /F` answers "no running instance"), which
blocks the EXE file against logout. Such a process can only be worked around by renaming the locked file. In tests do not trust
`WaitForExit` — check that the process disappeared from the list (`Get-CimInstance Win32_Process`).

Default format of new channels (3.4): `AppSettings::defaultFormat()` (width, height, frame rate) applied in
`ChannelManager::addChannel()` only with persistence enabled (not in `--demo` modes). WHEP: for it `fallbacksrc` has
`restart-timeout` 9 s (the rest 3 s) — ICE on a machine with Tailscale and several cards takes longer than 3 s and the source
restarted in a loop; `timeout` stays 2 s (quick switch to the substitute picture). The `net_test.ps1 -Type whep` test
has relaxed thresholds: loss up to 16 s, picture return after 11 s, pause up to 17 s.

Growing file (3.4): `OutputConfig::growing`; `Channel::applyGrowing(muxer)` sets on `mp4mux`/`qtmux` `fragment-duration=1000` and
`fragment-mode=first-moov-then-finalise` (also on `mux2` in dual recording). Without this MP4/MOV have an index only at the end
and are unreadable during recording and after a crash. Verified with `ffprobe`, not with editing programs. Reading at the moment a
fragment is written is sometimes off — the test measures 6 reads and requires 5 successful ones. Crash resilience of a growing MP4/MOV is limited: when killing
the program at 8 different moments, 3 files gave a header
error in ffprobe/ffmpeg (a difference in the audio/video offset in the first `moov`, identical box structure); the repair
qtdemux→mp4mux hangs, so `Recovery` still reports them as `lost`. Do not promise crash resilience for MP4/MOV.
Test: `tests\growing_test.ps1`. MXF OP1a (Avid/EVS) is out of scope: GStreamer limits the codecs.

Splash screen (3.3): `app/Splash.*` — a Win32 layered window in a separate thread, 2.5 s, image from the `:/splash.png` resource
(`res/splash.png`, source: `ISO_Recorder_3.3_splash.png`). `QSplashScreen` is not suitable: the main thread is busy for about 3 s
at startup and would not close the window in time. It does not appear in test modes (`--demo`, `--list`, automatic modes);
`--no-splash` disables it manually. Project license: MIT (`LICENSE`).

WebRTC, recovery, installer (3.3): input `whep` — `Channel::makeWhepSource()` (a bin with `whepclientsrc`, passed to
`fallbacksrc` as `source`, just like NDI; `InputConfig::customSource()`). Pitfalls: (1) `stun-server` is zeroed —
the default public STUN delays the connection by a few seconds and sends queries to a third-party service; (2) hardware VP8/VP9
decoders (d3d11/d3d12/qsv, also the `...deviceNdec` variants) get rank NONE in this process, because after reconnection
they reject the stream (`not negotiated`) and the picture does not come back. Test transmitter: `whepserversink` with gst-launch.
Recovery: `core/Recovery.*` — the `recordings.journal.json` journal next to the autosave; `Channel` writes the description file from the start
of recording and with every new part (`inProgress`). The repair rewrites only the interrupted part (without `endMs` or the last one);
when rewriting, each path must have its own queue, otherwise the demuxer and muxer block each other. The journal works
in test modes only with `ISOREC_PROFILE`. Installer: `installer/IsoRecorder.iss` + `scripts\installer.ps1`
(Inno Setup 6 from winget). Release = ZIP (portable) + `-setup.exe`.

Second recording location (3.2): `OutputConfig::dir2Mode` = `off / spare / mirror`. Spare folder: `ChannelManager::checkDisks`
calls `Channel::switchToSpare()` (a normal `splitToFolder`) when free space drops below `spareMinMb` — before the "Stop
below 1 GB" rule. Dual recording: after the tee parser (`mvt`/`mat`) it splits the stream into two `splitmuxsink`s (`mux`, `mux2`).
Pitfalls: (1) a broken `mux2` returns the "flushing" state, which `errorignore` does not convert — it comes back through the tee to the encoder
and also stops the main recording; that is why there is a gate at the input of the copy branch (`onMirrorGate`), and the failure flag is
set immediately in `onBus`; (2) after a copy failure the recording bin does not report EOS — the end of recording is recognised by the EOS
of `mux` itself (the recording bin has `message-forward`); (3) `splitmuxsink-fragment-*` messages from `mux2` are skipped.
Test: `tests\dir2_test.ps1` (space "runs out" through `--fake-free-at`, copy failure through `--mirror-break-at`).

Codecs and containers (3.1): `EncoderFactory` knows the codecs `h264 / h265 / av1 / prores` (`OutputConfig::codec`), the parser after
the encoder (`Choice::parser`) and container compatibility (`containerAccepts`, verified experimentally: TS only H.264/H.265,
MP4 without ProRes, MKV and MOV everything). Software encoders only LGPL/BSD: SVT-AV1 and `avenc_prores` (fast, profile 422);
`rav1enc` and `avenc_prores_ks` are many times slower than real time. DNxHR: no GStreamer muxer
accepts `video/x-dnxhd`. The NVENC/AMF encoders for H.265 and AV1 could not be checked here (no hardware) — the property
names were taken by analogy to H.264. The DeckLink input (`decklinkvideosrc` + `decklinkaudiosrc`, `Devices::decklinks`)
was written without access to a card: only the error state is checked. Icon: `res/icon.png` (Qt resource, windows),
`res/icon.ico` + `res/app.rc` (EXE file), source: `iso recorder ikona.png`. Test: `tests\codec_test.ps1`.
Note on scripts: `build.ps1 | Select-Object -First N` interrupts the build halfway — filter the output through `-Last`.

3.0 fixes: `Channel::reconnect()` (button in the Input tab) — the only way to restart a channel abandoned
when the source did not respond at start; `ChannelManager::sortChannels/sortedBy` (click on a list column header);
`Channel::setFps` and camera modes `"WxH@counter/denominator"` (`Devices`); `Lang::buttonTranslator()` — a `QTranslator`
for the `QPlatformTheme` context, thanks to which the standard Qt buttons take their texts from the `Lang` table.

Stream copy (2.9): `Channel::copyMode()` = encoder `"copy"` and SRT/RTSP input. The channel then has a different source path
(`sourceDescription`): `urisourcebin parse-streams=true` instead of `fallbacksrc`; pads are linked by `onCopyPad` → `linkCopyPad`
(only on the CAPS event — in `pad-added` only the template is known). The compressed stream goes through the tee `cv`/`ca`
(hence the recording branch: just the parser + `splitmuxsink`) and through the decoder to `vraw`/`araw` (then the shared path: `tv`/`ta`, preview,
live output). Pitfalls: (1) SRT timestamps count from the beginning of the stream — `onCopyTap` measures the offset to the
pipeline clock once (`m_copyOffset`), and `recBuffer` in copy mode computes time by DTS; (2) start and resume wait for
a key frame (`m_copyNeedKey`), audio waits for video; (3) `tsdemux` gets `skew-corrections=false`, otherwise the timestamps
have a few ms of unevenness; (4) there is no `fallbacksrc`, so the loss is detected by `pollSource` (4 s without frames) which calls
`sourceFailed`; recording resumes after connection (`m_autoRecord` in `pollSource`, not in the retry timer); (5) a source without
audio: `plugCopySilence` connects silence to the preview, the file has no audio; (6) the test ffmpeg transmitter (SRT listener)
accepts one connection — switching the encoder to "copy" restarts the channel and such a transmitter ends.
Test: `tests\copy_test.ps1` — pass parameters through a hashtable (`@{Type='srt';Split=$true}`), not through a list.

Scheduler (2.8): rules are "from – to" windows (`core/Schedule.*`: `windowAt`, `nextWindow`, JSON save, `selfTest`). The engine is
`ChannelManager::schedulerTick()` every 250 ms on the wall clock; per-channel state in `m_sched` (`handled` = the start of a window already
handled — this gives idempotence, `stopAt` = the end of the window). Accuracy: `startRecording` is called up to 2 s before the window,
and `beginRecordingAt` from an exact timer at the start of the window (a shared instant for the group); Stop also from an exact timer.
Live output in mode `live.when = "schedule"` opens `Channel::setLiveGate()`. Sleep blocking:
`SetThreadExecutionState` in the same tick. Tab: `Inspector::buildSchedulePage` — the list is updated in place
when the number of rules does not change (otherwise the field being edited would lose focus). Test: `tests\sched_test.ps1`.

Input disabled (2.7): type `"none"` (`Channel::inputOff()`). `startPreview` does not build a pipeline then — the channel stays
in the Idle state with the `m_wantPreview` flag, thanks to which `restart()` starts it after the input type changes.

Channel name by source (2.6): `Inspector::commitInput` → `suggestedName` / `offerRename`; setting
`AppSettings::renameOnSource()` (ask / always / never). The default name = `TEST n` or the name given automatically in this
session (`m_autoNames`). The first token is the short type name (Screen / Window / Camera / SRT / RTSP / NDI).

## 5. Standing working rules (agreed with the owner)

1. **Every change = a version.** Numbering every 0.1. Every round of fixes after remarks gets its own number, and the plan
   items below shift by one. When shifting, fix: the plan table in `instrukcja_koncowa.md`,
   the `Roadmap` constants in `src/core/Lang.h` ("since version X" texts in the interface) and the two references in ch. 8.
2. **Release routine**, in this order:
   - `CMakeLists.txt`: `project(... VERSION x.y.0)` and `APP_VERSION_SHORT`;
   - an entry in `CHANGELOG.md` (in Polish, for the user: what changed, the test, what is still missing);
   - an update of `instrukcja_koncowa.md` (plan + mechanism description, if a new one was added);
   - a window screenshot to `docs/zrzut_<wersja>.png` — **without the owner's screen content** (use the test generator);
   - commit `Wersja x.y: …`, tag `vx.y`, `git push origin main --tags` (repo **public** `studiokrause/iso-recorder`, remote `origin`; the old repo with history before 2026-11-12 is private as `studiokrause/iso-recorder-private`, remote `old` — do not push anything there). The repo is public: before every push check that the commits contain no private data; the `/media/` folder (Pixabay photos for the mockup) is local only and ignored;
   - since 2.0 also a **GitHub Release**: `dist\IsoRecorder` packed into `IsoRecorder-<wersja>-win64.zip`,
     `gh release create vx.y <zip> --title "ISO Recorder x.y" --notes-file <notes>` (notes = the CHANGELOG entry);
   - `scripts\package.ps1` → `dist\IsoRecorder\` (outside the repo), then tests on the package with `-Exe dist\IsoRecorder\IsoRecorder.exe`.
3. **Commits**: author `studiokrause <15332134+studiokrause@users.noreply.github.com>`. Commit messages without Polish
   characters. **Program authors** (README, About window, release notes): "Studio Krause + Claude Fable 5.2" — **without an e-mail
   address** (owner's decision of 2026-11-11). Do not put the owner's private address anywhere and do not send it anywhere.
4. **One interface language at a time.** Every new string: an English key through `T("…")` + a row in `src/core/Lang.cpp`
   with five translations. After adding strings, look at a screenshot in PL and in DE or FR (longer texts).
5. **Report honestly**: what was verified and with what, and what was not. Mouse clicks cannot be tested here — say so plainly.
   The camera and DeckLink inputs are not verified on hardware (the machine has only virtual cameras).
6. **Do not disturb the owner's running program.** `package.ps1` assembles the package in `dist\IsoRecorder.new` and replaces
   the old one only when no process from it is running (exit code 2 = not replaced). Kill only processes
   that you started yourself.

## 6. Environment

- Windows 10 LTSC, 6 logical cores, only Intel Quick Sync (encoder `qsvh264enc`), two monitors.
- MSVC (VS Build Tools 18), CMake + Ninja, Qt 6.10.3 in `C:\Qt\6.10.3\msvc2022_64`.
- GStreamer 1.28.9 MSVC x64 in `%LOCALAPPDATA%\Programs\gstreamer\1.0\msvc_x86_64` — **without** the
  `GSTREAMER_1_0_ROOT_MSVC_X86_64` variable; the scripts find this path themselves.
- NDI 6 Tools and OBS are installed; `ffmpeg` / `ffprobe` in `D:\VideoTools\ffmpeg`.
- The program starts maximized; runs with test arguments have a fixed window of 1600×900 (screenshots).
- The package (`package.ps1`) skips GPL plugins from the GStreamer installation — do not add dependencies on `x264enc` / `x265enc`.
  Licenses: `THIRD-PARTY-NOTICES.md` + the `licenses\` folder (assembled by `package.ps1`). After changing the Qt / GStreamer version
  update the numbers and links in the notes and README.
- Building: `scripts\build.ps1` (the message "'vswhere.exe' is not recognized" is harmless).
- Performance: 8 × 720p25 recorded = about 2.3 cores; 16 channels is close to the limit of this machine.
  **Measure it after changes in the signal path** (see pitfall 7.6).

## 7. Pitfalls that have already cost time

1. **Heredoc in Bash** breaks apostrophes and `\n`. Make larger source changes with a Python script written with the file
   tool and run as `python -X utf8`; in paths use `/` or `\\`.
2. **PowerShell 5.1**: `$Input` and `$PROFILE` are automatic variables (do not name parameters that way), `Try` is a
   keyword; the program's stderr with `$ErrorActionPreference='Stop'` interrupts the script (`ffprobe -v quiet`).
3. **`QApplication::quit()` in Qt 6 calls `closeEvent`** — a window with a question ("Save changes?") will hang every test.
   Runs driven by arguments set the application property `automation`, which disables the questions.
4. **Tests must not touch the owner's settings.** The `--demo` / `--list` modes disable autosave and list memory;
   when a test needs them, set `ISOREC_PROFILE=<name>` (a separate registry key and folder) and clean up afterwards.
5. **Time segments.** A network source starts a new segment after reconnection. The recording branch has its own time axis:
   the probes remember the source segment, replace the SEGMENT event with a fixed segment from zero and recompute the timestamps
   to running time. Rewriting PTS alone ends in frames rejected by the encoder.
6. **Do not stop the RECONFIGURE event** going from the `tee` to the source. The "source shield" from 1.6 blocked format
   negotiation, raised processor usage by 45% and destabilised 16 channels. After every change in the signal path compare
   processor usage with the previous version (worktree from the tag + the same run).
7. **GStreamer state changes may not return** (camera driver without a signal). Pipeline start and stop go through
   `setStateTimed()`; do not call `gst_element_set_state` on the whole pipeline directly from the window thread.
8. **`splitmuxsink`**: the muxer through the `muxer` property set before requesting pads; `async-finalize=false`.
9. **`gst_parse_launch`**: a format with parentheses (`video/x-raw(memory:D3D11Memory)`) only as
   `capsfilter caps="…"`; the shorthand is a syntax error.
10. **An NDI receiver needs about 4 s** to find the source; a test that waits less gives a false error.
11. **A test result is not proof.** Twice "the test passed", because a parameter error made it examine something else than intended.
    When a result is suspiciously good or contradicts another — make a trace (frame brightness every second, timestamps).
13. **A branch with `errorignore` does not isolate a sink failure**: a sound card error in the monitoring branch stopped the channel's
    audio path and spoiled the recording (FLUSHING is not converted). An output whose failure must not touch the recording should be a
    separate pipeline fed from a probe (`appsrc`), as monitoring has been since 2.2.
14. **Screenshots and tests must not save settings.** Windows opened for a screenshot (`--shot-*`) work on the real
   profile if you do not set `ISOREC_PROFILE`; block switches changed by code with `QSignalBlocker`.
15. **Monitoring in tests plays from the owner's speakers.** Test with `--audio none` (silence) or with a card given by
   `--monitor-device`.
16. **A sink attached to a running pipeline must have `async=false`** (live output). Otherwise it waits for preroll,
    the pipeline drops out of PLAYING and `fallbacksrc` (SRT) loses the signal permanently. Until 3.6 `live_test` did not catch this, because
    it uses the test generator, not a network input.
12. **The GStreamer bus**: the synchronous handler returns `GST_BUS_DROP` and passes the result to the window thread through
    `QMetaObject::invokeMethod(..., Qt::QueuedConnection)`; `gst_bus_pop` must never be used on this bus.
17. The package must have the Visual C++ libraries next to the EXE (`msvcp140*.dll`, `vcruntime140*.dll`): on an older package on a system
    the program ends right after the splash screen. `package.ps1` copies them from `VC\Redist` and checks the version across all copies.
18. DeckLink: read the input identifiers from the `GstDevice` properties (on a created element `device-number` is always 0),
    with types as in the plugin: `device-number` is **guint**, `persistent-id` is gint64. `get_int` on guint fails silently
    (that was the case until 3.9). Select the input through `persistent-id` (`Devices::deckSelector`). Without a card: `--decklink-selftest`,
    `ISOREC_FAKE_DECKLINK=4` (a fake input list).

## 8. Tests (PowerShell, require `ffprobe`)

| Script | What it checks |
|---|---|
| `tests\rec_test.ps1` | recording: `-Channels -Seconds -Cycles`, split (`-SplitEvery`, `-AutoSplit`), `-Container ts`, pause (`-PauseAt -PauseFor -PauseCount`), output switching (`-LiveCycle`), sources (`-Source screen`, `-Audio loopback`) |
| `tests\sync_test.ps1` | shared start / pause / stop of the group, 16 channels by default |
| `tests\live_test.ps1` | reception of the SRT output (ffprobe) and NDI during recording |
| `tests\net_test.ps1` | SRT / RTSP / NDI input with loss and return of the transmitter (`build\rtsp_test_server.exe`; NDI: gst-launch) |
| `tests\growing_test.ps1` | growing file: MP4 / MOV readable and growing during recording, split, pause, dual recording, failure |
| `tests\recovery_test.ps1` | recovery after killing the program during recording: MKV / TS / MP4 |
| `tests\dir2_test.ps1` | second location: dual recording, failure of the second folder, spare folder |
| `tests\ltc_test.ps1` | timecode from LTC: self-check; with VB-CABLE recordings with LTC, pause, offset, no signal |
| `tests\decklink_test.ps1` | DeckLink inputs without a card: property reading, input selection, list saving |
| `tests\codec_test.ps1` | codecs H.264 / H.265 / AV1 / ProRes in MKV / TS / MP4 / MOV, split and pause, ProRes 1080p |
| `tests\copy_test.ps1` | recording without re-encoding SRT / RTSP: file consistent with the stream, split, pause, loss |
| `tests\sched_test.ps1` | schedule: window computation, start to the frame, split, late start, live output in the window |
| `tests\list_test.ps1` | channel list: save → load → identical file; autosave, recovery, last list |

Every script accepts `-Exe` (package test). Before a release run at least: `rec_test` with pause and split,
`sync_test`, `list_test`, and for changes in the signal path also `net_test` and `live_test`.

The program has arguments for tests and screenshots (full list in the comment at the beginning of `src/main.cpp`), including
`--demo N`, `--rec-test S`, `--screenshot file`, `--shot-delay ms`, `--view list`, `--tab N`, `--lang xx`,
`--input screen|camera|srt|rtsp`, `--live ndi|srt`, `--list file`, `--empty`.

## 9. Code layout

```
src/main.cpp            start, test arguments, self-contained package (GStreamer plugins next to the EXE)
src/core/Channel        one channel: sources, preview, recording branch, pause, split, live output, signal loss
src/core/ChannelManager channel list, group operations, session and lists, autosave, disk monitoring
src/core/Lang           translations (T("…")) and Roadmap constants
src/core/DiskMonitor, DiskTest, EnvCheck
src/media/EncoderFactory  encoder selection by trial;  src/media/Devices  screens, cameras, audio devices
src/util/FileNameTemplate file name template
src/app/MainWindow      header, control panel, status bar, view switching
src/app/ChannelGrid + ChannelTile   tile view (painted with QPainter, dragging)
src/app/ChannelList     list view (header with group buttons, rows)
src/app/Inspector       Input / Output tabs;  PreviewDialog large preview;  DisksDialog;  Widgets;  Theme
tests/                  test scripts; tests/tools/rtsp_test_server.cpp
scripts/                build.ps1, run.ps1, package.ps1
```

## Pitfalls 3.8 / 3.9

- A channel's frame rate is an `int` code (29970 = 30000/1001, `util/FrameRate.h`); never put it into caps as `/1`.
- Scaling goes through `media/Scaler` (GPU when there is headroom, otherwise CPU). For NV12 the gain is none, for I420 / BGRx it is large.
- `mp4mux` does not write the timecode track (`qtmux` does). Markers and timecode are always in `.json`.
- A test with the `ffmpeg` transmitter and `--size`: restarting the channel requires restarting the transmitter (one connection).

## LTC (4.1)

- `src/media/LtcReader.*`: one LTC reader (wasapi2src -> libltc) on the system clock; the status bar shows the reading. Settings -> "Recording timecode": clock or LTC (`--ltc-rec`); the start is computed by `LtcReader::startTime`.
- `--ltc-selftest`, `--ltc "input name"`, `--shot-settings file --tab-ltc`.
- Pitfall: `ltc_encoder_*` from libltc in GStreamer MSVC writes the sync word with swapped bytes; the decoder works correctly.
- Stage 3: `output.ltcOffset` per channel (Output tab), `pauses[].ltcAtResume`. `timecode.start` is position 0 of the recording (MOV may start a frame later) - do not change it to the first frame: it breaks the markers and the group's shared timecode (`markers_test`).
- Test: `tests\ltc_test.ps1`. Not verified: hardware generator, NDI, SRT, stream copy.
- Splash 4.1: `ISO_Recorder_4.1_splash.png` (= `res/splash.png`).

## DeckLink (4.2)

- Input tab: **DeckLink mode**, **DeckLink connection**, **DeckLink pixel format**, **DeckLink audio input**, **DeckLink audio channels** — default `auto` (the card detects the signal). Lists in `Devices::deck*`, values in `InputConfig::deckMode/deckConnection/deckVideoFormat/deckAudioChannels/deckAudioConnection`, the same JSON keys.
- `mode` supports 67 plugin modes without the computer (VESA) resolutions (the list with `auto` has 68 entries; SD, 720p, 1080i/p, 2K, UHD, DCI, 8K). The lists and property names are checked in `decklinkSelfTest` against the plugin enumerations; without the plugin that check is skipped.
- Signal state: `Channel::decklinkStatus()` reads `signal` and the `dvsrc` caps (size, frame rate, `interlace-mode`, pixel format); it returns an empty string below PAUSED (the state is read with `gst_element_get_state`, not `GST_STATE`). The inspector refreshes the label every second; the DeckLink rows are hidden for other inputs.
- Plugin pitfalls: with a fixed `mode`, `video-format=auto` keeps 8-bit YUV (no error), while `mode=auto` plus a fixed format logs the plugin warning "may not work"; a wrong mode/format ends in a negotiation error. Changing the fields restarts the channel, so they are locked while recording.
- Test: `tests\decklink_test.ps1` — without a card it checks the lists, the property names against the plugin, list save/load and unknown values falling back to `auto`. **Not verified on a real card** (no hardware), including audio.
- Screenshot 4.2: `docs/zrzut_4.2.png` (test generator). Splash 4.2: `ISO_Recorder_4.2_splash.png` (= `res/splash.png`, `docs/splash.png`; the number was changed to 4.2 in the same image).
