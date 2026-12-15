# <img src="docs/icon.png" width="48" align="top" alt=""> ISO Recorder

![ISO Recorder](docs/splash.png)

**ISO Recorder is a multichannel ISO recorder and signal gateway for Windows.** It ingests up to 16 sources — SDI/HDMI,
NDI, SRT, RTSP, WebRTC, cameras and screens — shows them on one multiview, records every source to its own file with
frame-accurate group control, and passes any of them on as NDI or SRT. It is built for multi-camera production, event
and conference capture, contribution-feed logging and any workflow where every source has to be kept in full for
post-production.

![ISO Recorder — the 2+8 multiview: two large pictures on top, eight small ones below](docs/screenshot.png)

*The 2+8 multiview with recording, pause, NDI output and a second recording folder.*

- **[Download — latest release](https://github.com/studiokrause/iso-recorder/releases/latest)**
- **[Documentation — user guide](docs/User-Guide.md)**
  - [Quick start](docs/User-Guide.md#quick-start)
  - [Views: 2×2, 3×3, 4×4, 2+8, list](docs/User-Guide.md#views-and-the-window)
  - [Input and recording format (IN / REC)](docs/User-Guide.md#input-and-recording-format-in--rec)
  - [Inputs](docs/User-Guide.md#inputs)
  - [Recording and encoding](docs/User-Guide.md#recording-and-encoding)
  - [Multiple recording locations](docs/User-Guide.md#multiple-recording-locations)
  - [Scheduler](docs/User-Guide.md#scheduler) · [Live output](docs/User-Guide.md#live-output) · [Audio](docs/User-Guide.md#audio-and-monitoring)
  - **[Control](docs/User-Guide.md#control):**
    - **[Keyboard](docs/User-Guide.md#keyboard)**
    - **[OSC](docs/Remote-Control.md#osc)**
    - **[Bitfocus Companion / Stream Deck](docs/Remote-Control.md#stream-deck-and-bitfocus-companion)**
    - **[MIDI](docs/Remote-Control.md#midi)**
  - [Channel lists, settings, languages](docs/User-Guide.md#channel-lists-settings-and-languages)
  - [Fault tolerance and crash recovery](docs/User-Guide.md#fault-tolerance-and-crash-recovery)

[MIT License](LICENSE) · [Changelog / version history](CHANGELOG.md)

[Source code and building](#building-from-source)

## Contents

- [Screenshots](#screenshots)
- [Why ISO Recorder](#why-iso-recorder)
- [At a glance](#at-a-glance)
- [Features](#features)
  - [Ingest](#ingest) · [Recording](#recording) · [LTC timecode](#ltc-timecode) · [Multiple recording locations](#multiple-recording-locations) · [Scheduler](#scheduler) · [Live output](#live-output) · [Fault tolerance](#fault-tolerance) · [Remote control](#remote-control) · [Views and interface](#views-and-interface)
- [Companion software: ISO GrowingPlayer](#companion-software-iso-growingplayer)
- [Requirements](#requirements)
- [Installation](#installation)
- [Quick start](#quick-start)
- [Testing](#testing)
- [License](#license)
  - [Third-party components](#third-party-components)
- [Changelog and project documents](#changelog-and-project-documents)
- [Building from source](#building-from-source)
- [Authors](#authors)

## Screenshots

The program has five views: **2×2, 3×3, 4×4, 2+8** (the picture at the top of this page) and **list**.

![Slideshow: 2×2, 3×3, 4×4 and list view](docs/screens/carousel.webp)

*The slideshow changes every 4 seconds: 2×2 with the Input tab → 3×3 with the Output tab → 4×4 with the Scheduler
tab → list view.* Open a still below to look at it in full size.

<details>
<summary><b>2×2 — Input tab</b>: SRT sources, signal-loss policy, one channel recording and one paused</summary>

![2×2 view with the Input tab](docs/screens/view2x2.png)

</details>

<details>
<summary><b>3×3 — Output tab</b>: growing MP4, H.265, auto-split every 15 minutes, SRT live output</summary>

![3×3 view with the Output tab](docs/screens/view3x3.png)

</details>

<details>
<summary><b>4×4 — Scheduler tab</b>: 16 channels, weekly recording rules, waiting channels marked with their start time</summary>

![4×4 view with the Scheduler tab](docs/screens/view4x4.png)

</details>

<details>
<summary><b>List view</b>: state, recording time, data rate, live output and audio of every channel</summary>

![List view](docs/screens/list.png)

</details>

## Why ISO Recorder

- **Many inputs, many outputs.** SRT, RTSP, NDI, WebRTC, DeckLink, UVC and screen capture on the ingest side; MKV,
  MPEG‑TS, MP4 and MOV files in four codecs plus NDI and SRT live outputs on the delivery side — all mixed freely
  between channels.
- **A real scheduler.** Recording windows per channel, pre-rolled so capture starts on the planned second, with a late
  start after a restart and a sleep lock while a job is pending.
- **Scalable.** From one channel on a laptop to 16 channels on a workstation. Every channel is an independent pipeline;
  hardware encoders are detected, verified and shared automatically.
- **Fault-tolerant.** Sources reconnect by themselves, a lost signal does not break the file, a failed channel never
  takes the others down, and an interrupted recording is repaired at the next start.
- **Redundant recording.** Write every channel to two volumes at once, or let a spare volume take over when the main
  one runs low.
- **A familiar interface.** A multiview with tally-style borders, transport buttons, a channel inspector and keyboard
  shortcuts laid out the way vision mixers and recorders have taught operators to expect.
- **Tested on real signals.** Every release is run through an automated suite that records from live SRT, RTSP, NDI,
  NDI|HX and WebRTC senders, cuts their signal mid-recording, kills the program, simulates a full disk and a failed second
  volume — and then verifies the resulting files frame by frame.

## At a glance

| | |
|---|---|
| **Channels** | 1–16, each with its own pipeline |
| **Ingest** | SRT (caller / listener), RTSP, NDI and NDI\|HX, WebRTC (WHEP), Blackmagic DeckLink (SDI / HDMI), UVC cameras and capture cards, screen and window capture, test generator |
| **Recording codecs** | H.264, H.265 (HEVC), AV1, ProRes 422; stream copy (no re-encoding) for SRT and RTSP |
| **Containers** | MKV, MPEG‑TS, MP4, MOV; growing MP4 / MOV (readable while recording) |
| **Encoders** | NVIDIA NVENC, Intel Quick Sync, AMD AMF, Media Foundation; software fallback |
| **Audio** | embedded audio of the source, WASAPI inputs and loopback; AAC; peak meters; monitoring on a chosen sound card |
| **Live output** | NDI or SRT per channel, in parallel with recording |
| **Control** | group REC / PAUSE / STOP / SPLIT on a common clock, markers, scheduler, keyboard, OSC, MIDI, Bitfocus Companion |
| **Resilience** | automatic reconnection, signal-loss policies, redundant recording, spare volume, crash recovery |
| **Interface** | multiview 2×2 / 3×3 / 4×4 / 2+8, list view, full-size preview; English, Polish, German, Spanish, Italian, French |

## Features

### Ingest

- **SRT** in caller or listener mode, **RTSP** (UDP or TCP interleaved), **NDI** with automatic source discovery
  (full NDI and NDI|HX), **WebRTC** from a WHEP endpoint.
- **Blackmagic DeckLink** SDI / HDMI with automatic video-mode detection and deinterlacing
  *(implemented, not yet verified on hardware)*.
- **UVC cameras and capture cards** with selectable resolution and frame rate; **screen** and single-**window** capture.
- Per-channel raster (720p to 2160p and other aspect ratios with letterboxing, scaled on the graphics card) and frame rate: 23.976 / 24 / 25 / 29.97 / 30 / 50 / 59.94 / 60 fps.
- Input gain, audio from the source or from any WASAPI device, system-sound loopback.
- Test generator with bars, patterns, a digital and an analog clock, tone and ticks — for line-up and latency checks.
- A channel can be switched off without removing it from the list.

### Recording

- **Codecs**: H.264, H.265 (HEVC), AV1 and ProRes 422, with AAC audio. The hardware encoder is selected automatically
  and verified with a real test encode; the choice can be forced per channel.
- **Stream copy** for SRT and RTSP: the elementary streams are remuxed as received — the sender's codec, bitrate and
  time stamps, no encoder load.
- **Containers**: MKV and MPEG‑TS (both stay readable after a crash), MP4 and MOV.
- **Growing files**: MP4 / MOV can be written in 1-second fragments with the index first, so the file opens in the editing
  program while it is still being recorded (after a crash such a file is often, but not always, still readable —
  use MKV or MPEG‑TS when crash safety matters).
- **Pause and resume inside one file** with a continuous timeline.
- **Splitting** on a key frame: by hand, every N minutes, every N GB, or into a new folder.
- **Group transport**: REC, PAUSE, STOP and SPLIT for any selection of channels at the same instant; all channels run
  on one clock, so the files share a common zero point.
- **Timecode** from the computer clock or from **LTC** on an audio input, with a per-channel offset: a timecode track in MOV (drop-frame for 29.97 / 59.94); for every format it is also listed in the
  sidecar file.
- **Markers** while recording — the **ADD MARKER** button of the selected channels, the `M` key, OSC, MIDI or Companion — saved in the sidecar file and
  exported for DaVinci Resolve (EDL) and Premiere Pro (XML).
- **Sidecar `.json`** next to every recording: clock time of the first and last frame, parts, pauses, signal losses,
  timecode and markers.
- File-name templates with session, channel, index, source, date, time and part number.

### LTC timecode

- Reads **LTC** from any audio input and uses it as the start timecode of recordings, converted to each channel's frame
  rate, with an offset in frames per channel.
- Every recording channel shows where its timecode came from.
- Setup, marks and limits: [User guide → LTC timecode](docs/User-Guide.md#ltc-timecode).

![Four channels recording with LTC](docs/screens/ltc-marks.png)

### Multiple recording locations

- **A folder per channel**, so channels can be spread over several disks.
- **Redundant recording**: the same recording written to two folders at once. A failure of the second volume does not
  stop the recording on the main one.
- **Spare volume**: when free space on the main volume drops below a set limit, the recording continues in a second
  folder as a new file part, without losing a frame.

### Scheduler

- Recording rules per channel: weekly on chosen days or once on a chosen date, optionally with a new file part every
  N minutes.
- The recording branch is pre-rolled, so capture starts on the planned second and channels with the same start time
  start together.
- Late start when the program was not running at the start time; the system is kept awake while a recording is running
  or pending.
- The schedule follows the wall clock, so sleep, clock changes and daylight-saving transitions neither lose nor repeat
  a recording.
- Live output can follow the recording schedule.

### Live output

- Any channel can be sent out as **NDI** or **SRT** (MPEG‑TS, H.264 + AAC, caller or listener) while it is recorded —
  or without recording at all. The output can be switched on and off during a recording.

### Fault tolerance

- **Signal loss** on a network source: keep recording with a slate (last frame, then black), pause, or start a new
  file part — selectable per channel. The source reconnects by itself.
- **DeckLink without a signal**: a red NO SIGNAL on the channel, entries in the event log and in the sidecar; the recording
  continues *(tested with a simulated card only)*.
- A failed local source is restarted automatically, with growing pauses, and an interrupted recording resumes in a new file; a
  "Reconnect source" button handles devices that hang.
- **Crash recovery**: recordings interrupted by a program or power failure are detected at the next start and the
  interrupted MKV part is rewritten with its duration and index.
- Free-space watch per volume with a time-remaining estimate, a write-speed test, a controlled stop before a volume
  fills up.
- Channel-list autosave, event log on disk.

### Remote control

- **OSC** over UDP (default port 8000): REC / STOP / PAUSE / SPLIT / SELECT of every channel, the same for the selected channels,
  select all / none / invert, markers, and the view (2×2, 3×3, 4×4, 2+8, list). Status comes back as standard `/isorec/...` paths.
- **MIDI** with **MIDI learn**: a list of all commands in Settings, assign any note or controller to each; button lights are sent back to the controller.
- **Stream Deck** through a **Bitfocus Companion** module (included): actions, feedbacks, variables and ready-made button presets.
- **Markers**: from the ADD MARKER button, the keyboard, OSC, MIDI notes 92 / 93 and the Companion module.
- **Keyboard**: editable shortcuts for transport, markers, selection, lists and views ([default keys](docs/User-Guide.md#keyboard)).
- Full reference: [docs/Remote-Control.md](docs/Remote-Control.md).

### Views and interface

- Multiview with tally-style borders, audio meters, recording time and live-output markers, in four grid layouts:
  **2×2**, **3×3**, **4×4** and **2+8** (two large pictures on top, eight small ones below; further channels follow in
  rows of four), plus the list view.
- **IN / REC label**: click the format on a picture to switch all channels between the recording format and the format
  that arrives from the source ([details](docs/User-Guide.md#input-and-recording-format-in--rec)).

  ![The same channel with the REC label and with the IN label](docs/screens/in-rec.png)

- **New-version notice**: a dot on the menu button, no pop-ups; nothing is downloaded by itself.
- **Drag and drop** a tile or a list row to reorder the channels, in every layout — in 2+8 the first two places are the
  large ones.
- List view with sortable columns; full-size preview of any channel.
- Inspector with Input, Output and Scheduler tabs for the active channel; settings that must not change mid-take are
  locked while recording.
- Channel lists saved to and loaded from files; default container, codec, encoder, resolution and frame rate for new channels.
- **Editable keyboard shortcuts** (Settings → Keyboard shortcuts). Defaults: `R` record, `P` pause, `S` stop, `X`
  split, `M` marker, `Ctrl+A` select all, `Ctrl+S` save the list, arrow keys change the active channel, `Ctrl+1`…`Ctrl+5` switch the
  view (2×2, 3×3, 4×4, 2+8, list). Actions on the selected channels, listening and the windows can get keys of their own. Double-click a picture for the full-size preview.

## Companion software: ISO GrowingPlayer

[**ISO GrowingPlayer**](https://github.com/studiokrause/iso-growingplayer) is a free replay player for recordings that
are **still being written**. Point it at the recording folder of ISO Recorder and it plays every file a few seconds
behind the live recording — on the same computer or from a shared folder.

- A list of recordings with their start time and a playable length that grows live.
- Scrubbing, speed from 0% to 200%, A/B points, "mark the last N seconds" and a playlist of highlights.
- A second, independent playlist player and two separate **NDI** outputs.
- OSC, MIDI and Stream Deck (Bitfocus Companion) control.

**Recording settings:** use MKV or MPEG‑TS, or MP4 / MOV with the *growing file* option — an ordinary MP4 / MOV can only
be read after the recording is closed. The `.json` sidecar written by ISO Recorder gives the player the channel names,
the exact start times, pauses and the order of split parts.

[Download ISO GrowingPlayer](https://github.com/studiokrause/iso-growingplayer/releases/latest)

## Requirements

- Windows 10 (version 1903 or later) or Windows 11, 64-bit.
- A GPU with a hardware H.264 encoder is recommended; without one a software encoder is used.
- NDI input and output need [NDI Tools](https://ndi.video/tools/) or the NDI Runtime.
- DeckLink input needs Blackmagic Desktop Video.
- **Known issue.** On integrated Intel graphics, many 1080i inputs at once can load the graphics driver so much that the program window
  stops responding; during a stress test the whole computer froze once. The cause is not confirmed. If this happens, set the environment
  variable `ISOREC_NO_GPU=1` before starting the program: pictures are then scaled on the CPU. Test your number of channels before a production.

Capacity depends on the encoder. On the test machine (6 threads, Intel Quick Sync) 8 channels of 720p25 H.264 take about
2.3 CPU cores and 16 channels are the limit. ProRes and software AV1 are encoded on the CPU.

## Installation

From [Releases](https://github.com/studiokrause/iso-recorder/releases) take one of:

- **Installer** — `IsoRecorder-<version>-setup.exe`. No administrator rights needed; it adds a Start menu shortcut and
  an uninstaller.
- **Portable** — `IsoRecorder-<version>-win64.zip`. Unpack it anywhere and run `IsoRecorder.exe`.

Qt and GStreamer are included; nothing else has to be installed.

If the program will not start with the last used channel list, hold **Shift** while launching it — it opens with an
empty list.

## Quick start

1. **ADD SOURCE** adds a channel. On the **Input** tab choose the input type and the device or address.
2. On the **Output** tab set the recording folder, container, codec and bitrate; **Live output** is there too. The
   **Scheduler** tab holds the recording rules of the channel.
3. **REC** on a tile records one channel; select several channels and use the **Selected channels** panel to roll
   them together.
4. **SAVE** stores the channel list in a file — the program reopens it at the next start.

## Testing

The repository contains the test suite that every release has to pass (`tests\`, PowerShell + `ffprobe`). It drives the
real program against real senders rather than mocks:

| Area | What is exercised |
|---|---|
| Recording | 1–16 channels, pause, split, split to folder, auto-split; frame counts and A/V alignment checked in the files |
| Group sync | common start, pause and stop for 16 channels, compared on the shared clock |
| Network ingest | SRT, RTSP, NDI and WebRTC senders stopped and restarted mid-recording; all three signal-loss policies |
| Stream copy | file compared with the incoming stream: codec, bitrate, key-frame starts, continuous time stamps |
| Codecs and containers | every allowed codec × container pair, plus ProRes 1080p in real time |
| Timecode | LTC decoding and conversion; recordings from an LTC signal through a virtual audio cable |
| Input signal | simulated DeckLink card: signal lost and restored mid-recording, repeated source failures |
| Scheduler | start on the planned second, split, late start, live output inside the window; daylight-saving maths |
| Redundancy | two-folder recording, failure of the second folder, switch to the spare volume |
| Crash recovery | the program is killed mid-recording, then the files are repaired and verified |
| Live output | SRT and NDI outputs received and checked while recording |

NDI ingest was additionally verified with live NDI and NDI|HX sources on a local network, and SRT ingest with an
external SRT sender. DeckLink input and
the NVENC / AMF encoders for H.265 and AV1 have not been run on hardware yet.

## License

ISO Recorder is released under the [MIT License](LICENSE).

The bundled libraries keep their own licences.

### Third-party components

The Windows packages contain unmodified libraries as separate DLL files, which you may replace with your own builds:

| Component | Licence |
|---|---|
| [Qt](https://www.qt.io/) 6.10.3 | LGPL 3.0 |
| [GStreamer](https://gstreamer.freedesktop.org/) 1.28.9 and its plugins | LGPL 2.0 / 2.1 or later (some plugins MPL 2.0, MIT or BSD) |
| [FFmpeg](https://ffmpeg.org/) 7.1 libraries | LGPL 2.1 or later, built without GPL and non-free parts |
| [dav1d](https://code.videolan.org/videolan/dav1d) | BSD 2-Clause |

Source code links and the list of the other libraries are in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). The full
licence texts are in the `licenses` folder of the installed program and of the ZIP. GPL plugins are not included, and
neither is the NDI runtime. NDI is a registered trademark of Vizrt NDI AB.

## Changelog and project documents

- [CHANGELOG.md](CHANGELOG.md) — version history,
- [instrukcja_koncowa.md](instrukcja_koncowa.md) — specification and how the mechanisms work (in Polish),
- [AGENTS.md](AGENTS.md) — project state, working rules and known limits (in Polish).

## Building from source

You need Visual Studio Build Tools (C++ and CMake), Qt 6 in `C:\Qt\<version>\msvc*_64` and GStreamer 1.28 MSVC x64
(runtime and development packages).

```powershell
scripts\build.ps1      # builds into build\
scripts\run.ps1        # runs with the right paths
scripts\package.ps1    # assembles a standalone package in dist\IsoRecorder\
scripts\installer.ps1  # builds the installer from that package (needs Inno Setup 6)
```

## Authors

Studio Krause + Claude Fable 5.2
