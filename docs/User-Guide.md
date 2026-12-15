# ISO Recorder — User guide

Version 4.2.

## Contents

- [Quick start](#quick-start)
- [Views and the window](#views-and-the-window)
- [Input and recording format (IN / REC)](#input-and-recording-format-in--rec)
- [Inputs](#inputs)
- [Recording and encoding](#recording-and-encoding)
- [Timecode and markers](#timecode-and-markers)
- [LTC timecode](#ltc-timecode)
- [Multiple recording locations](#multiple-recording-locations)
- [Scheduler](#scheduler)
- [Live output](#live-output)
- [Audio and monitoring](#audio-and-monitoring)
- [Control](#control)
  - [Keyboard](#keyboard)
  - [OSC](#osc)
  - [Bitfocus Companion and Stream Deck](#bitfocus-companion-and-stream-deck)
  - [MIDI](#midi)
- [Channel lists, settings and languages](#channel-lists-settings-and-languages)
- [Fault tolerance and crash recovery](#fault-tolerance-and-crash-recovery)

## Quick start

1. **ADD SOURCE** adds a channel. On the **Input** tab choose the input type and the device or address.
2. On the **Output** tab set the recording folder, container, codec and bitrate; **Live output** is there too. The
   **Scheduler** tab holds the recording rules of the channel.
3. **REC** on a tile records one channel; select several channels and use the **Selected channels** panel to roll
   them together.
4. **SAVE** stores the channel list in a file; the program reopens it at the next start.

If the program will not start with the last used channel list, hold **Shift** while launching it: it opens with an
empty list.

## Views and the window

The **View** buttons in the header switch between five layouts:

| View | What it shows | Default key |
|---|---|---|
| **2×2** | large tiles, four on screen | `Ctrl+1` |
| **3×3** | nine tiles on screen | `Ctrl+2` |
| **4×4** | all 16 channels | `Ctrl+3` |
| **2+8** | two large pictures on top, eight small ones below; further channels follow in rows of four | `Ctrl+4` |
| **List** | one row per channel with state, recording time, data rate, live output and audio | `Ctrl+5` |

- **Order of channels**: drag a tile or a list row, in every layout. In 2+8 the first two places are the large ones.
- **List view**: click a column title to sort the channels, click again to reverse.
- **Full-size preview**: double-click a picture; it has its own REC / PAUSE / STOP / SPLIT buttons. `Esc` closes it.
- **Inspector**: the **Input**, **Output** and **Scheduler** tabs of the active channel. Settings that must not change
  during a take are locked while recording.
- **Selection**: tick the box of a tile, Ctrl+click or Shift+click for a range; **ALL**, **NONE**, **INVERT**,
  **DUPLICATE**, **REMOVE**.
- **Header**: session name, recording time, time of day, disk space and time left, data rate, CPU, the
  **Recordings** button (opens the recording folders) and the ☰ menu (lists, language, disks, settings, event log,
  diagnostics).

## Input and recording format (IN / REC)

The label in the top-left corner of every picture shows one of two formats:

- **REC** — the format the channel records, set on the Input tab. This is the default.
- **IN** — the format that arrives from the source. `IN —` means that there is no signal or the format is not known yet.

**Click the label to switch.** All channels change together, and the program remembers the choice. Hover over the label to
see both formats at once. In the list view, click the text in the **Video format** column. The full-size preview shows
the same label, but it is switched on the tile or in the list.

![The same channel with the REC label and with the IN label; click the label to switch](screens/in-rec.png)

Interlaced signals are shown with the number of fields: `1080i50` is 25 frames per second. With stream copy the file keeps
the format of the source, so both labels show the same.

## Inputs

| Input | Notes |
|---|---|
| **SRT** | caller or listener |
| **RTSP** | UDP or TCP interleaved |
| **NDI** | automatic source discovery; NDI and NDI\|HX. Needs NDI Tools or the NDI Runtime |
| **WebRTC** | from a WHEP endpoint |
| **Blackmagic DeckLink** | SDI / HDMI, video-mode detection, deinterlacing. Needs Desktop Video. On cards with several inputs every channel takes its own input (**Device**); close other programs that use it. *Not yet verified on hardware* |
| **Camera** | UVC cameras and capture cards, selectable size and frame rate |
| **Screen / window** | a whole screen or one window |
| **Test generator** | bars, patterns, digital and analog clock, tone and ticks |
| **None** | the channel stays in the list but is off |

Every channel has its own video format (720p, 1080p, 2160p and other aspect ratios, letterboxed) and frame rate
(23.976, 24, 25, 29.97, 30, 50, 59.94, 60 fps). Scaling runs on the graphics card (Direct3D 11) when it can.
4K needs much more from the encoder: test the number of channels on your computer before a production. **Reconnect source** restarts a device that hangs. Up to **16 channels**, each an
independent pipeline.

**DeckLink without a signal.** The card then delivers a black picture, so a recording goes on, in the same file. The
channel shows a red **NO SIGNAL**, the event log notes when the signal was lost and when it came back, and the `.json`
sidecar of the recording counts the losses. *Tested with a simulated card only.*

## Recording and encoding

- **Codecs**: H.264, H.265 (HEVC), AV1, ProRes 422; audio AAC.
- **Encoders**: NVIDIA NVENC, Intel Quick Sync, AMD AMF, Media Foundation, software fallback. **Auto** picks a hardware
  encoder that passes a real test encode; you can force one per channel.
- **Stream copy** (SRT and RTSP): the stream is written as it arrives, with the sender's codec, bitrate and time stamps
  and no encoder load. Recording, a split and a resume
  after a pause begin at the sender's next key frame; a signal loss closes the file.
- **Containers**: MKV and MPEG‑TS stay readable after a crash; MP4 and MOV for editing programs that need them.
  MPEG‑TS holds H.264 and H.265 only; ProRes needs MOV or MKV.
- **Growing files**: MP4 / MOV written in 1-second fragments with the index first, so the file opens in the editing
  program while it is still being recorded. After a crash such a file is often, but not always, readable.
- **Pause and resume inside one file**, with a continuous timeline (when re-encoding).
- **Splitting** on a key frame: by hand, every N minutes, every N GB, or into a new folder.
- **Group transport**: REC, PAUSE, STOP and SPLIT act on all selected channels at the same instant, on one clock.
- **Sidecar `.json`** next to every recording: time of the first and last frame, parts, pauses, signal losses.
- **File names** from a template: `{session}`, `{channel}`, `{index}`, `{source}`, `{date}`, `{time}`, `{part}`
  (`{index:02}` and `{part:03}` pad with zeros).
- **Defaults for new channels** (folder, container, codec, encoder, bitrate, format) are set in **Settings**.
  **Apply to selected channels** copies the Output settings of the active channel.

## Timecode and markers

**Timecode** starts at the time of day of the first recorded frame (computer clock, or [LTC](#ltc-timecode)) and then counts the frames of the
file, so a pause leaves no gap in it. 29.97 and 59.94 fps use drop-frame. Channels started together get the same
timecode. MOV files carry a timecode track; MP4, MKV and MPEG-TS do not — their timecode is in the `.json` sidecar.
If your editing program needs the timecode inside the file, record to MOV.
Stream copy gets timecode only when the sender announces one of the frame rates above.

**Markers** are added to the selected channels that are recording with the **ADD MARKER** button in the *Selected channels*
panel or the `M` key. Adding to all recording channels has its own shortcut (no default key). OSC, MIDI and Companion
offer all recording channels or the selected ones; OSC and Companion also one channel and a marker name. A marker added during a pause lands where the pause began.

Markers are written to the sidecar at once (ISO GrowingPlayer can show them while the file grows). When the recording
stops, two more files appear next to it:

- `<name>.markers.edl` — DaVinci Resolve: right-click the timeline in the media pool → *Timelines → Import → Timeline
  markers from EDL*.
- `<name>.premiere.xml` — Premiere Pro: *File → Import*; the sequence carries the markers.

The two export formats follow the published layouts but have not been verified in those programs yet.

## LTC timecode

LTC (linear timecode) is an audio signal from a timecode generator. ISO Recorder can read it from any audio input and
use it as the start timecode of recordings. One LTC input serves all channels.

### What you need

- **An LTC source**: a timecode generator, a recorder or mixer with an LTC output, or for trying it out a phone or
  computer playing an LTC audio file.
- **An audio input on the computer**: a line input or a USB sound card. A virtual audio cable works when the signal
  comes from software on the same computer. Do not send LTC over Bluetooth.

Connect the LTC output to the line input. LTC is loud and constant by nature; lower the input level only if the signal
clips and is not read.

### Setting it up

![Settings, section Timecode (LTC): LTC input, audio channel and recording timecode](screens/ltc-settings.png)

In **Settings → Timecode (LTC)**:

1. **LTC input** — the recording device the source is connected to, or an output device marked *(system sound)*.
2. **Audio channel** — left or right.
3. **Recording timecode** — *LTC input* to use it for new recordings; *Computer clock* (the default) only shows it.

The status bar shows the timecode that arrives and its frame rate (24, 25 or 30), **LTC: no signal**, or
**LTC: cannot open the input**. Check it before you press REC.

### While recording

![Four channels recording with the LTC mark on each tile](screens/ltc-marks.png)

With LTC selected, every recording channel shows a mark on its tile, in the list, in the inspector and in the large
preview:

| Mark | Meaning |
|---|---|
| violet **LTC** | the timecode comes from the signal |
| amber **LTC?** | the signal was lost before REC; the timecode counts on from the last reading |
| amber **LTC ✕** | no LTC has been received; the computer clock is used |

The recording starts in all three cases, and the event log says what happened.

At REC every channel takes its start timecode from LTC, converted to the frame rate of the channel (25 fps LTC on a
50 fps channel gives every second frame number). After that the timecode counts the frames of the file: it runs on
through a pause, and the `.json` sidecar keeps the LTC read at each resume (`ltcAtResume`). A change of the setting does
not affect recordings already running.

### Offset and accuracy

**LTC offset (frames)** on the **Output** tab is added to the timecode of one channel. Use a negative value when its
picture arrives later than the LTC, for example over NDI or SRT.

The accuracy depends on the delay of the audio input and of the video source. Check it once with your equipment, for
example by filming the generator's display, and set the offset.

### Limits

- LTC labels frames; it does not synchronize cameras (that is genlock).
- Only MOV files carry a timecode track. For MP4, MKV and MPEG-TS the timecode is in the `.json` sidecar.
- Tested with a generated signal through a virtual audio cable, not yet with a hardware generator or with NDI or SRT
  sources.

## Multiple recording locations

- **A folder per channel**: channels can be spread over any number of disks (**Output → Destination**).
- **Record to both folders at once**: the same recording is written twice. A failure of the second volume does not stop
  the main one.
- **Spare folder**: when free space on the main disk falls below the set limit (1–100 GB), the recording continues in
  the second folder as a new file part, without losing a frame.
- **Split to folder**: the next part of the selected channels goes into a new subfolder (name template in Settings).
- **Disks window** (☰ → Disks…): free space, data rate needed and time left for every volume, and a write-speed test
  (10 or 60 s). A recording is stopped in a controlled way before a volume fills up.

## Scheduler

- Rules per channel: every week on chosen days, or once on a chosen date; optionally a new file part every N minutes.
  A stop time earlier than the start time means the next day.
- Capture starts on the planned second; channels with the same start time start together.
- A late start happens when the program was not running at the start time. The computer is kept awake while a
  recording is running or pending.
- The schedule follows the wall clock, including daylight-saving changes.

## Live output

Any channel can be sent out as **NDI** or **SRT** (MPEG‑TS, H.264 + AAC) while it is recorded, or without recording.
For SRT, `:9001` waits for receivers on port 9001 and `host:9001` connects to a receiver. The output can be switched
on and off during a recording, run all the time or follow the recording schedule.

## Audio and monitoring

- Audio of the source, any WASAPI input, system sound (loopback), test tone or silence; input gain.
- Peak meters on every channel.
- The headphones icon plays one channel on the sound card chosen in **Settings**.

## Control

### Keyboard

Keys work in the main window and can be changed in **Settings → Keyboard shortcuts**; one key combination runs one
action.

| Key | Action |
|---|---|
| `R` / `P` / `S` / `X` | REC / PAUSE / STOP / SPLIT of the active channel |
| `Space` | select or deselect the active channel |
| `M` | add a marker to the selected channels |
| `Left` / `Right` | previous / next channel |
| `Del` / `Shift+Del` | remove the active channel / the selected channels |
| `Ctrl+D` | duplicate the selected channels |
| `Ctrl+A` / `Ctrl+Shift+A` / `Ctrl+I` | select all / none / invert |
| `Ctrl+N` / `Ctrl+O` | new list / load list |
| `Ctrl+S` / `Ctrl+Shift+S` | save list / save as |
| `Ctrl+1` … `Ctrl+5` | view 2×2, 3×3, 4×4, 2+8, list |

REC / PAUSE / STOP / SPLIT of the selected channels, a marker in all recording channels, listening, add source, split to new folder and the windows
(recordings, disks, settings, event log) have no default key; assign your own.

### OSC

UDP, default port 8000: transport and selection of every channel and of the selected channels, markers, the view
(including 2+8), with status sent back. [OSC reference](Remote-Control.md#osc).

### Bitfocus Companion and Stream Deck

The included Companion module has actions, feedbacks, variables and ready-made button presets.
[Companion setup](Remote-Control.md#stream-deck-and-bitfocus-companion).

### MIDI

Notes or control changes with **MIDI learn** for all 94 commands, and button lights sent back to the controller.
[MIDI reference](Remote-Control.md#midi).

Remote control is off until you switch it on in **Settings → Remote control**. OSC has no password: use it on a trusted
network only.

## Channel lists, settings and languages

- Channel lists (all channels with their Input, Output and Scheduler settings) are saved to and loaded from files;
  recent lists are in the ☰ menu, the last one can be opened at startup, and an autosave is offered after a crash.
- Click the session name in the header to rename the session; it is used in file names.
- Interface languages: English, Polish, German, Spanish, Italian, French (☰ → Language).
- **New versions**: a blue dot on the ☰ button means that a newer version is available. The first menu item opens its
  release page in the browser, *Skip this version* removes the dot until the next release. Nothing is downloaded or
  installed by itself. The program asks GitHub (`api.github.com`) at most once a day, never while recording, and sends no
  data about you or your recordings; as with any web request, GitHub sees the IP address of the computer. Choose
  stable versions, also test versions, or **Off** in **Settings → New versions**.
- **Event log** with export, daily log files on disk, and **Diagnostics** listing the available components.

## Fault tolerance and crash recovery

- **Signal loss** on a network source, selectable per channel: keep recording (last frame, then black), pause until the
  signal returns, or start a new file part. The source reconnects by itself.
- A failed local source is restarted after 5, 10, 20, then every 30 seconds, and the recording resumes in a new file. If the
  source keeps failing shortly after it starts, the recording waits until it has run for 5 seconds.
- A DeckLink signal whose pixel format does not match stops the channel with a message instead of restarting it: check the
  signal, then press **Reconnect source**.
- A failure of one channel does not stop the others.
- **Known issue.** On integrated Intel graphics, many 1080i inputs at once can load the graphics driver so much that the program window
  stops responding; during a stress test the whole computer froze once. The cause is not confirmed. If this happens, set the environment
  variable `ISOREC_NO_GPU=1` before starting the program: pictures are then scaled on the CPU. Test your number of channels before a production.
- Recordings interrupted by a program or power failure are found at the next start and the interrupted MKV part is
  rewritten with its duration and index.
