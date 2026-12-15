# Changelog

Version numbers: 0.1, 0.2, … (version plan: `instrukcja_koncowa.md`, chapter 6).

## 4.2

- **New-version notice that stays out of the way**: a blue dot on the ☰ menu button. The menu then starts with
  *Version … is available* (opens the release page in the browser) and *Skip this version*; **About** shows it too. No
  pop-ups, and nothing is downloaded or installed.
- The program asks GitHub in the background at most once a day, never while recording or within five minutes of a scheduled start.
  Without internet it stays silent. **Settings → New versions**: stable versions (default), also test versions, or off.
- Test: `tests\update_test.ps1`.
- **IN / REC format label**: click the format on any channel to switch all channels between the recording format
  (`REC 720p25`) and the format that arrives from the source (`IN 1080i50`). Hover over it to see both. It works in the
  tile and list views for every input type, and the choice is remembered.
- **DeckLink: no-signal alarm.** A card without a signal delivers a black picture instead of an error, so a recording
  could run on black unnoticed. The channel now shows a red **NO SIGNAL**, the event log records the loss and the return,
  and the `.json` sidecar counts them (`signalLosses`, `signalLostMs`). The recording itself continues in the same file.
- **No more endless restart loop.** A local source that fails shortly after every start was restarted every 5 seconds,
  with a new short file each time. The pauses now grow (5, 10, 20, then 30 s), and after repeated failures recording
  resumes only once the source has run for 5 seconds. A DeckLink pixel-format mismatch, which a restart cannot fix, stops
  the channel with a message; **Reconnect source** starts it again.
- Test: `tests\signal_test.ps1`, with a simulated card. **The DeckLink alarm and the pixel-format stop are not checked on a
  real card.**
- Known issue, also in earlier versions: on integrated Intel graphics, many 1080i inputs at once can load the graphics driver so much that the program window
  stops responding; during a stress test the whole computer froze once. The cause is not confirmed. If this happens, set the environment
  variable `ISOREC_NO_GPU=1` before starting the program: pictures are then scaled on the CPU. Test your number of channels before a production.

## 4.1

- **LTC timecode from an audio input** (issue #3). **Settings → Timecode (LTC)** selects a recording device (or the
  system sound of an output) and its left or right channel; the status bar shows the timecode that arrives, or
  "LTC: no signal".
- **Recording timecode: LTC input** — a recording takes its start timecode from LTC instead of the computer clock. The
  default stays the computer clock. The timecode then counts the frames of the file, so it runs on through a pause;
  the `.json` sidecar keeps the LTC read at each resume (`ltcAtResume`).
- Recording channels show where their timecode came from, in every view: **LTC**, **LTC?** (signal lost before REC)
  or **LTC ✕** (no LTC, computer clock).
- **LTC offset (frames)** on the Output tab, per channel, for pictures that arrive later than the LTC (NDI, SRT).
- If no LTC has arrived, the recording starts anyway with the clock time; if the signal was lost, it counts on from the
  last reading. Both cases are written to the event log.
- The sidecar `timecode.start` is the timecode of the start of the recording; the MOV track begins with the first frame,
  so it can read one frame later (as in 4.0).
- LTC is not genlock: it labels frames and does not synchronize cameras. MKV, MPEG-TS and MP4 files carry no timecode
  track; their timecode is in the `.json` sidecar.
- Test: `tests\ltc_test.ps1`. Checked with a generated LTC signal through a virtual audio cable, where the start timecode
  was within about one frame of the LTC recorded in the same file. **Not checked with a hardware LTC generator or with
  NDI or SRT sources.**

## 4.0

- **DeckLink cards with several inputs** (issue #1): every input can now be selected. All inputs got the same number
  because the program read it with the wrong type, so it always opened the first one; the 3.7 change did not fix it.
- Inputs are remembered by the permanent identifier of the card (`persistent-id`), so a saved list opens the same
  inputs after a restart. Lists saved by 3.x are matched by the input name.
- A new DeckLink channel takes the first input not used by another channel.
- An input that is occupied by another channel or program has its own error message instead of "card not found".
- Test: `tests\decklink_test.ps1` (no card needed). **Not checked on a real DeckLink card.**

## 3.9

- Changed after the first 3.9 build without changing the number (the release files were replaced):
  the marker button (**ADD MARKER**) moved from the header to the *Selected channels* panel, which now has two rows (REC,
  PAUSE, STOP; SPLIT, SPLIT TO FOLDER, ADD MARKER). It adds the marker to the selected
  channels (not to all recording ones). The `M` key does the same; “all recording channels” stays as a shortcut without
  a default key and in OSC, MIDI and Companion. The **View** caption is back in the header.
- **Timecode** from the computer clock for the first frame, counting the frames of the file afterwards (a pause leaves no
  gap); drop-frame at 29.97 and 59.94. MOV files carry a timecode track; MP4, MKV and MPEG-TS do not (`mp4mux` writes
  none), their timecode is in the `.json` sidecar. Channels started together get the same timecode.
- **Markers while recording**: **ADD MARKER** button, `M` key (selected channels), OSC
  `/isorec/marker`, `/isorec/selected/marker`, `/isorec/ch/N/marker` with an optional name, MIDI commands 92 and 93,
  Companion action and presets. Stored in the sidecar at once, exported on stop to `*.markers.edl` (DaVinci Resolve) and
  `*.premiere.xml` (Premiere Pro).
- ISO GrowingPlayer (its next version) shows the markers on the timeline.
- Test: `tests\markers_test.ps1`; argument `--marker-every`.
- Not checked: importing the EDL and XML into Resolve / Premiere, timecode from SDI (no DeckLink card), a physical MIDI
  controller and a real Companion.

## 3.8

- **Frame rates 23.976, 29.97 and 59.94** besides 24 / 25 / 30 / 50 / 60.
- **3840×2160** channel format; recording bitrates up to 100 Mb/s, live output up to 50 Mb/s.
- **Scaling and conversion on the graphics card** (Direct3D 11) for sources and screen capture, with the CPU path as a
  fallback (`ISOREC_NO_GPU=1` forces it). Measured on i5-8400T / UHD 630, 250 frames of I420 4K scaled to 1080p: 13.7 s of
  CPU time on the processor, 0.7 s with the card. For NV12 sources both paths cost little.
- Test: `testsormats_test.ps1`.
- Not checked: NVIDIA and AMD cards, several 4K channels at once.

## 3.7

- **Fix: only the splash screen appeared after installation** (user reports). The packages did not contain the Visual C++
  libraries; they are now next to the program (installer and ZIP). The cause could not be reproduced.
- **Fix: DeckLink cards with several inputs** (for example 8K Pro) — only the first input could be selected
  ([issue 1](https://github.com/studiokrause/iso-recorder/issues/1)). Not tested on a card.
- Splash screen: the list of inputs shows RTSP instead of RTMP (the program does not support RTMP).

## 3.6

- New splash screen: a production gallery with a studio behind it, ISO Recorder and ISO GrowingPlayer on the monitors
  (replaced after the 3.6 release without changing the number).
- **New 2+8 grid view**: two large tiles on top, eight small ones below (two rows of four). A **2+8** button next to
  2×2 / 3×3 / 4×4; further channels (from the 11th) follow in rows of four and the grid scrolls.
- **Drag and drop reordering works in 2+8 too** — dragging to one of the first two places makes the channel a large tile.
- The 2+8 view is also in remote control: OSC `/isorec/view/2+8`, MIDI (new command 91, note 91 by default),
  keyboard shortcuts and the Companion module 3.6 (new preset).
- Default view shortcuts: `Ctrl+1` 2×2, `Ctrl+2` 3×3, `Ctrl+3` 4×4, `Ctrl+4` 2+8, `Ctrl+5` list (added after the 3.6
  release without changing the number; they can be changed in Settings).
- New README with screenshots of all views.
- **Fixed (the bug was also in 3.5):** on a channel with an SRT input, switching on a live output (NDI or SRT) could lose
  the input signal after 2–3 s without getting it back. Checked with a local test sender: before the fix 6 losses in
  6 attempts with NDI, after it none; when the sender disappears, a channel with an output comes back by itself.
- Not checked: dragging with a real mouse (the test sends mouse events from the program), a real Companion and a
  physical MIDI controller.

## 3.5

- **Library licences in the packages** (added 2026-11-30): `THIRD-PARTY-NOTICES.md` with versions, licences and source
  links, a `licenses\` folder with the licence texts (Qt, GStreamer, FFmpeg, dav1d and the others), the program's
  `LICENSE.txt` and LGPL information in the About window. The system `icuuc.dll` was removed from the packages.
- **Editable keyboard shortcuts**: Settings → **Keyboard shortcuts**. A list of 32 actions (transport of the active and
  selected channels, selection, channel lists, views, listening, windows); choose an action, click the field and press the
  new combination, **Remove shortcut** removes it, **Reset all to default** restores the defaults. One combination, one
  action. The default keys are as before (`R`, `P`, `S`, `X`, space, arrows, `Ctrl+A`, `Ctrl+S`…); the difference: a
  shortcut works only for exactly the assigned combination (for example `Shift+R` does not record until you assign it).
  Test: `--keys-selftest`. Added to 3.5 without changing the number — the 3.5 release files were replaced.
- **3.5 splash screen** (new art).
- **Remote control: OSC, MIDI and Stream Deck (Bitfocus Companion).** Settings → Remote control (off by default).
  - **OSC over UDP** (default port 8000): `/isorec/ch/N/rec|stop|pause|split|select[/on|/off]` for channels 1–16,
    `/isorec/selected/rec|stop|pause|split` for the selected ones, `/isorec/select/all|none|invert`,
    `/isorec/view/2x2|3x3|4x4|list`, `/isorec/status`. Argument 0 (button release) is ignored.
  - **Feedback**: the state of all 16 channels (name, REC/PAUSED/PREVIEW/… state, time, selection, source), counters, view
    and version — sent only on change, to the address and port of the command sender (a client expires after 20 s,
    `/isorec/status` keeps it alive), optionally also to a fixed address.
  - **MIDI** (winmm): note map 0–90 (REC, STOP, PAUSE, SPLIT, SELECT of the channels, commands for the selected ones,
    selection, view), MIDI input and output — the controller buttons light up according to the state. Note On only; CC
    controls (faders, knobs) are ignored until you assign them.
  - **MIDI learn**: Settings → Remote control → a list of 91 commands with the assigned message; select a command, click
    Learn (or double-click) and press a button on the controller — the assignment can be a note or a CC, with or without a
    MIDI channel. Clear and Reset all to default. The lights on the MIDI output use the same assignment (note or CC).
  - **Bitfocus Companion module** (`companion\isorecorder`, package `isorecorder-3.5.0.tgz`, module API 2.x,
    `@companion-module/base ~2.1.3`): actions, feedbacks, variables (`chN_name`, `chN_state`, `chN_time`, …) and
    ready-made Stream Deck button presets.
  - Documentation: `docs\Remote-Control.md` (in the package and the release).
  - Tests: `--remote-selftest`, `tests\osc_test.ps1` (real UDP packets), `companion\isorecorder\test` (codec, presets,
    actions, `e2e.mjs` against the program). **Not checked** in a real Companion, on a physical Stream Deck or with a
    physical MIDI controller.

## 3.4

- **3.4 splash screen** (new art).
- **Settings — default format of new channels**: next to the container (file format), codec and encoder that were already
  there, **Video format** (picture size) and **Frame rate** were added. Every newly added channel gets them; existing
  channels do not change.
- **WebRTC (WHEP) on a computer with several network interfaces** (VPN, several cards): setting up the connection took
  more than 2 s and the channel kept restarting the source. A WHEP source is now restarted after 9 s. Reconnecting after
  a WebRTC sender disappears takes a few seconds longer than with SRT / RTSP / NDI (a new ICE session).
- **Growing file** (Output tab and Settings, “Growing file”): MP4 and MOV written in 1 s fragments with the index at the
  start of the file (`fragment-mode=first-moov-then-finalise`). The file can be opened in an editing program while it is
  still being recorded, and at the end the index is rewritten as a full one. Works with H.264, H.265 and ProRes, with
  split, pause and dual recording. Irrelevant for MKV and MPEG-TS (readable from the start); the box is then disabled.
- **MP4 and MOV after a crash — limitation**: a growing file can often be opened after the program crashes (the last
  fragment is cut off), but **not always**: in tests killing the program at eight different moments, 3 files could not be
  opened by `ffprobe` or `ffmpeg` (header error). The program cannot repair these files, so recovery still reports an
  interrupted MP4 / MOV part as unrecoverable. When crash safety matters, use MKV or MPEG-TS.
- The `.json` description file has a `growing` field.
- The growing file is checked with `ffprobe` (the length grows during writing), not in Premiere / Resolve / vMix — that
  cannot be checked automatically. A read at the moment a fragment is written can fail; the editing program should retry.
- Test: `tests\growing_test.ps1`; argument `--growing`.

## 3.3

- **WebRTC (WHEP) input**: type “WebRTC (WHEP)” — the program connects to the stream address on a server (for example
  `http://host:8889/stream/whep`) like a viewer. Signal loss and reconnection work as with SRT / RTSP / NDI, including
  the “pause” and “new part” reactions. The program uses no external STUN server. VP8 / VP9 video is decoded in software
  (hardware decoders rejected the stream after a reconnection).
- **Crash recovery**: the `.json` description file is now created when the recording starts (marked “in progress”), and
  the program keeps a journal of running recordings. After a start that follows a program or power failure it offers a
  repair: the interrupted MKV part is rewritten and regains its duration and index (the original is kept as
  `*.crashed.mkv`), MPEG-TS needs no repair, an interrupted MP4 / MOV part cannot be recovered. Parts closed earlier by a
  split are complete in every container.
- **Installer** (`IsoRecorder-<version>-setup.exe`, Inno Setup): installation without administrator rights, Start menu
  shortcut, uninstaller, six languages. The release also contains a portable version (ZIP).
- **Splash screen** (2.5 s on a normal start; its own thread, so it disappears on time even when the program takes longer
  to start), **MIT licence** (`LICENSE` file), new README with a current screenshot. These changes went into 3.3 without
  changing the number — the 3.3 release files were replaced.
- Tests: `tests\recovery_test.ps1`, `tests\net_test.ps1 -Type whep`; script `scripts\installer.ps1`; argument `--recover`.

## 3.2

- **Second recording location** (Output tab, “Second folder”), separately for each channel:
  - **Spare folder**: when less free space than the set limit (1–100 GB) is left on the disk of the main folder, the
    recording moves to the second folder as a new file part — without losing frames. When space is already short at the
    start, the whole recording is made in the spare folder.
  - **Dual recording**: the same recording is made in two folders at once (same names, same parts, a copy of the
    description file). A failure of the second folder (full or disconnected disk) does not stop the main recording —
    there is a message, and `secondFolderFailed` in the description file.
- The Disks window and the free-space watch count a dual-recording channel on both disks; “Split to new folder” creates
  the subfolder in the second folder too.
- Test: `tests\dir2_test.ps1`; arguments `--dir2`, `--dir2-mode`, `--spare-mb`, `--fake-free-at`, `--mirror-break-at`.

## 3.1

- **Codecs**: besides H.264 also **H.265 (HEVC)**, **AV1** and **ProRes 422** — a new “Codec” field on the Output tab and
  in Settings; the “Encoder” list shows the encoders of the chosen codec. H.265: NVENC / Quick Sync / AMF / Media
  Foundation; AV1: hardware NVENC / Quick Sync / AMF or SVT-AV1 on the CPU; ProRes 422: on the CPU, constant quality (the
  bitrate field is then disabled).
- **MP4 and MOV containers** besides MKV and MPEG-TS. A container that does not accept the codec is greyed out (MPEG-TS:
  H.264 and H.265 only; MP4: no ProRes), and if one still reaches a recording (for example from a list file) it is
  replaced by a suitable one with a message. Note from the field tooltip: MP4 and MOV files cannot be opened after a
  program or power failure.
- **DeckLink input** (HDMI / SDI, Blackmagic cards): type “HDMI / SDI — Blackmagic DeckLink”, list of card inputs,
  automatic video-mode detection, deinterlacing, audio from the card. Not tested on hardware — on a computer without a
  card the channel shows “DeckLink card not found” and retries.
- When the chosen codec has no working encoder on the computer, the recording is made in H.264 (with a message).
- **Program icon** (EXE file, windows, taskbar).
- **DNxHR is not included**: no container in GStreamer (MOV, MKV, MXF) accepts this codec. ProRes has one variant (422),
  because the encoder with a selectable profile is several times slower than real time.
- The “WebRTC WHIP” input type disappeared from the list of announced features (removed from the plan).
- Test: `tests\codec_test.ps1`; arguments `--codec`, `--size`.

## 3.0

- **“Reconnect source” button** on the Input tab: stops the channel source and starts it again. For cameras and capture
  cards that did not respond at startup (such a channel is not retried automatically) or give a frozen picture. Works for
  every source type; disabled while recording.
- **Sorting in the list view**: clicking a Channel name / Source / Video format / State column title orders the channels
  by it, another click reverses the order; an arrow shows what the list is ordered by. Sorting changes the channel order
  like dragging does (and therefore their numbers).
- **Frame rate**: a new channel field “Frame rate” (24 / 25 / 30 / 50 / 60 fps) — applies to preview, recording and live
  output. The “Camera mode” list now shows camera modes with their frame rate (for example “1920 × 1080 · 30 fps”).
- **Dialog buttons** (OK, Cancel, Yes, No, Save, Discard) are in the interface language.
- Test arguments `--fps`, `--sort`, `--reconnect-at`.
- Plan: after this version DeckLink and containers (3.1), multiple recording locations (3.2), WebRTC — WHEP only — and the
  installer (3.3). WHIP (the program as a WebRTC server) was removed from the plan.

## 2.9

- **Recording without re-encoding (stream copy)** for SRT and RTSP inputs: a new encoder item “No re-encoding (stream
  copy)” on the Output tab and in Settings. The file gets exactly the stream the source sends (H.264 or H.265, AAC / MP2 /
  MP3 / AC-3 / Opus audio), with its time stamps; the picture is decoded only for preview, meters and live output. Video
  and audio bitrate are then disabled (the source sets them).
- Recording, split and resume after a pause start at the sender's next key frame. A pause leaves one file with a
  continuous timeline.
- Signal loss (4 s without data) closes the file properly and restarts the channel; when the signal returns, recording
  starts by itself in a new file. The “On signal loss” field is disabled in this mode.
- A source without audio, or with audio in a format that cannot be copied, gives a file without audio (with a message).
- For inputs other than SRT / RTSP the “stream copy” setting works like the automatic encoder.
- Fix: another source error reported while the file was closing after the first error no longer interrupts the closing.
- Test: `tests\copy_test.ps1` (`-Type srt|rtsp`, `-Container`, `-Split`, `-Pause`, `-Break`); arguments `--encoder`,
  `--rec-delay`.

## 2.8

- **Scheduler.** The Scheduler tab in the inspector: a list of rules of the channel. A rule is a “from – to” window —
  every week on chosen days or once on a chosen day; a stop time earlier than the start time means the next day. The
  channel starts recording at the beginning of the window and stops at its end; optionally it splits the file every
  1–60 min counted from the beginning of the window.
- Recording starts exactly on the planned second: the recording branch is prepared up to 2 s earlier, and channels with
  the same start begin at the same moment. The stop also falls exactly at the end of the window.
- Late start (option, on by default): when the program started or the computer woke up inside a window, recording begins
  at once; when off, the window is skipped. Source in error state: the start is retried as long as the window lasts.
- Conflicts: a start during a recording is skipped (the recording goes on, Stop at the end of the window) with a log entry.
- The schedule compares the wall clock 4 times a second, so sleep, clock adjustment and time changes neither lose nor
  repeat anything. The computer does not sleep while a recording is running or a scheduled one is waiting.
- A channel waiting for its start shows “START hh:mm” on the tile and the WAITING state in the list and status bar.
- **Live output in the schedule**: a new “Active” field — “All the time” or “As in the recording schedule” (the output
  sends only inside the schedule windows; outside them the NDI/SRT badge is dimmed).
- Rules are saved in the channel list (`schedule`), the output mode in `live.when`.
- Test: `tests\sched_test.ps1`; arguments `--sched-selftest`, `--sched-in/-len/-split/-nocatch/-live/-report`,
  `--quit-after`.
- Change of plan order (owner's decision): recording without re-encoding is now 2.9, multiple recording locations 3.0.

## 2.7

- **“None (input off)” input type.** Switches the channel signal off completely: the channel then has no pipeline, fetches
  and encodes nothing, the tile and list row show “INPUT OFF” and the record buttons are disabled (an attempt to record it
  from a group gives “the input is off — nothing to record”). Choosing another input type starts the channel at once. The
  type is saved in the channel list (`"type": "none"`).
- Test argument `--input none`.

## 2.6

- **Channel name from the source.** When a channel still has its default name (TEST 1, TEST 2 …) and its source is changed
  in the inspector, the program asks whether to rename it to “type - device” (for example “NDI - STUDIO (Cam 1)”,
  “Screen - 1 DELL U2412M”, “SRT - 192.168.1.20:9000”; the address without user name and password). The question has a
  “Don't ask again” box, which remembers the answer. Settings has a new “Channel names” section: Ask / Always rename /
  Never rename (“Ask” brings the question back). A name given this way also counts as a default one, so the next source
  change offers it again.
- **The program closes completely after recording from a remote NDI source.** After such a recording the process could
  stay in the system forever (finished, with one blocked thread, impossible to kill) and locked the EXE file. Recording
  files were closed properly. The process now ends right after the channels are closed, without unloading libraries.
- Status bar: the first connection to a network source reports “connected to the source” instead of the misleading
  “signal restored” (that message remains for a return after a loss).
- NDI checked with real sources on the network: two from another computer and two from NDI Screen Capture HX (NDI|HX) —
  the NDI runtime decodes the picture, the program receives it decoded, the recordings are continuous.
- Test argument `--shot-rename file [check|no]`.

## 2.5

- **NDI input.** A new “NDI” input type: the “Device” field lists the NDI sources visible on the network (refreshes by
  itself), the channel receives the source's video and audio. A source without audio is recorded with silence.
- Loss of an NDI source works as with SRT and RTSP: the recording goes on (last frame, then black), the channel reconnects
  by itself, and the “pause” and “new file part” reactions work unchanged. A remembered source that is temporarily not on
  the network stays in the list and the channel waits for it.
- Needs the NDI runtime on the computer (NDI Tools or NDI Runtime), like the NDI output. NDI|HX sources (compressed video)
  were not checked.
- Fix: with the “new file part” reaction, the first signal after a channel start (the source connected only after
  recording had begun) was treated as a return after a loss and split the file after a fraction of a second. Also affected
  SRT/RTSP.
- Test: `tests\net_test.ps1 -Type ndi` (also with `-Loss pause|split`); test argument `--list-ndi file`.

## 2.4

- The split-to-new-folder button is now in one row with REC / PAUSE / STOP / SPLIT and is called **SPLIT TO FOLDER**
  (previously a separate long button below).
- A **Recordings** button in the top bar opens the recording folder in Explorer. When channels record to several folders,
  it shows a list to choose from.
- The “GPU” and “Drop” fields disappeared from the top bar — they were dummies without data and took up space (at 1600 px
  width the header overflowed and clipped the time counter).

## 2.3

- Removed the MOVE UP / MOVE DOWN buttons (Active channel group) and the Ctrl+↑ / Ctrl+↓ shortcuts. Channels are
  reordered by dragging a tile in the grid view or a row in the list view. The inspector gained the freed space.

## 2.2

Settings (☰ → Settings…):
- **Default recording settings** for newly added channels: folder, name template, container, auto-split, encoder, video and
  audio bitrate. Existing channels do not change.
- The encoder list has a “No re-encoding (stream copy)” item — not available yet (plan: 2.6) — with a description of what
  recording without re-encoding will give and what it will not allow.
- **Monitoring sound card** and **folder name template** for splitting to a new folder.

Monitoring:
- A headphones icon above the meter on every tile, next to the meters in the list view and in the large preview. A click
  plays the channel on the card chosen in Settings; one channel at a time, another click switches it off.
- Monitoring runs in a separate path: a sound card failure only gives a message, the channel and recording continue.

Recording:
- **SPLIT TO NEW FOLDER** in the Selected channels panel: a split after which the next part goes to a new folder (inside
  the channel's recording folder; name from the template in Settings, shared by the selected channels).
- The description file (.json) gives part paths relative to itself, so it covers parts in subfolders too.

Test signals:
- **Digital clock** (time of day with frame number and second bar — for checking synchronisation) and **analog clock**.

Interface:
- Removing a channel always asks for confirmation — also one that is not recording.
- A tooltip listing the variables on the “Name template” label (and the field itself).
- Event log: line wrapping, a line between entries, export to a text file.

Test: `tests\rec_test.ps1 -SplitFolderEvery S`, `-Pattern 100|101`; monitoring: `--monitor N --monitor-device id`.

Plan: NDI input → 2.3, scheduler (with live output modes “as in the recording schedule” / “all the time”) → 2.4, multiple
recording locations → 2.5, recording without re-encoding → 2.6.

## 2.1

- The program opens maximised.
- The README is entirely in English.
- The package no longer contains the GPL GStreamer plugins (x264, x265, a52, dts, dvdread, resindvd) — the program does
  not use them, and without them the package can be distributed under LGPL terms.
- Plan: recording a stream without re-encoding (“passthrough”) is dropped from the plan — passing the signal on is done by
  the live output (NDI, SRT). Next stages: NDI input (2.2), scheduler (2.3).

## 2.0

The first version published as a Release.

Sources:
- **Window capture**: Input type → Window capture, the window is chosen from a list. The program remembers the window title
  and looks for it every time the channel starts.
- **Camera mode**: picture size chosen from the list the camera reports (Auto = driver's choice).
- **Input gain**: from −24 to +18 dB, applied at once, also while recording.
- **Reaction to signal loss** (SRT, RTSP): keep recording with a black picture, pause until the signal returns, or start a
  new file part after it returns. Can be changed while recording.

Resilience:
- **Automatic source restart.** When a source fails (closed window, unplugged camera, error), the channel goes into the
  error state and tries to start again by itself — after 5, 10, 20 s, then every 30 s. If it was recording, the file is
  closed properly, and after a successful restart recording starts by itself in a new file. Every step is in the status bar
  and the log.
- A channel in the error state also starts anew after its settings are changed.

Event log:
- All program messages (start and end of recordings, pauses, signal losses and returns, errors, restarts, lists) go with
  date and time to a daily file in `%LOCALAPPDATA%\IsoRecorder\logs`. Files older than 30 days are deleted.
- Log window: ☰ → Event log… or a click on the messages in the status bar; a button opens the folder with the files.

List view:
- Channels can be reordered by dragging a row (an orange line shows the insertion point).

Other:
- ☰ → About names the authors. README describing the program.

Test: `tests\net_test.ps1 -Loss pause|split`, `tests\rec_test.ps1 -Source window -Window "title"`.

Not checked on hardware: camera mode (the development machine has only virtual cameras). A source that does not respond at
all (start timeout) is not retried automatically — every attempt would block the window for 2.5 s; such a channel has to
be started by changing its settings.

## 1.9

List view:
- Thumbnails are larger. Row height follows the available space: 16 channels (the maximum) fit without scrolling, and with
  fewer channels rows and thumbnails grow (with 8 channels a thumbnail is about 135×76 instead of 64×36).
- A “select all” box in the header above the selection boxes: a click selects all channels, and when all are selected it
  clears them. A dash in the box means that some are selected.
- REC / II / STOP / SPLIT buttons in the header above the row buttons act on the selected channels (the same rules as in
  the Selected channels panel: a common moment, a question before stopping several recordings).

## 1.8

List view:
- The List button in the header switches the tiles to a list: one row per channel with thumbnail, name, source, format,
  state, recording time, write rate, live output, L/R meters and REC / II / STOP / SPLIT buttons.
- Behaviour as on tiles: click = active channel (orange bar on the left), box or Ctrl+click = selection, double-click on
  the thumbnail = large preview, double-click on the name = rename, right button = Duplicate / Remove.
- The chosen view (2×2, 3×3, 4×4, List) is remembered between runs.

Inspector:
- Drop-down lists have the width of the column instead of the longest item. Long device names used to push the form past
  the window edge and clip the labels. Long text is shortened with an ellipsis in the middle, the full name is in the
  tooltip, and the open list has the field width and at most 12 items (then scrolling).
- Field labels have a fixed width and wrap into two lines instead of being clipped.
- The drop-down arrow is an arrow (a small square was drawn before).

Not yet in the list view: reordering by dragging (MOVE UP / MOVE DOWN work) and column sorting.

## 1.7

Bug fixes:
- **Hang on a source that does not respond.** A camera that stopped delivering pictures (for example “NDI Webcam” after its
  NDI source disappeared) blocked the program when stopping the channel: on closing, on changing settings and on replacing
  the list — also at startup, when the program opened the last list by itself. Channel start and stop now have a time limit
  (2.5 s and 2 s); when it is exceeded the channel goes into the error state “the source does not respond” and the program
  keeps working.
- **Safe start.** Holding Shift while launching (or the `--empty` argument) opens the program with an empty list, without
  loading the last list and the autosave.
- **CPU usage.** Version 1.6 used about 45% more CPU while recording (8 channels: 3.4 instead of 2.3 cores), because the
  “source guard” added in it blocked video format negotiation and forced an unnecessary conversion. With 16 channels the
  machine saturated and channels ended unevenly. The guard was removed.

Limitation: after the time limit is exceeded the program abandons the failed source and on exit ends the process without
waiting for it; 16 failed sources in a list mean up to about 40 s of waiting at startup.

## 1.6

Network inputs (Input tab):
- Input type: SRT or RTSP, address in the Address field. SRT: `host:9000` — the program connects to the sender, `:9000` —
  the program waits for the sender on port 9000. RTSP: `rtsp://host:554/stream` (`rtspt://` forces TCP).
- The stream is decoded and fitted into the channel format like any other source; audio comes from the stream.
- Signal loss stops neither the channel nor the recording: the last frame stays for about 2–3 s, then black picture and
  silence, and the program reconnects by itself. The tile shows RECONNECTING, the status bar a message about the loss and
  the return. The recording stays one properly closed file.
- The description file (.json) gives the number of signal losses in the recording and their total time.

Recording:
- The recording branch has its own timeline, independent of the source segments (a network source starts a new one after
  reconnecting) — without this the encoder rejected frames for several seconds after the signal returned.
- Stop waits up to 2 s for late frames (plus the network source buffer) instead of 0.6 s — under a momentary overload the
  end of a channel could be shorter.

Test: `tests\net_test.ps1 -Type srt|rtsp [-NoBreak]` — a local sender (ffmpeg or `build\rtsp_test_server.exe`) is stopped
and started again during the recording.

Limitations: RTSP has about 2 s of delay (buffer) and leaves a gap of about 1.9 s in the time stamps after reconnecting;
SRT goes through a loss without a gap. Not there yet: recording without re-encoding (passthrough — a separate plan item,
1.7), SRT with a password, choosing another reaction to a loss (pause, new part), RTSP passwords other than in the address.

## 1.5

Local inputs (Input tab):
- Input type: Test generator, Screen grab or Camera (a UVC camera / capture card visible to the system as a camera). The
  Device field chooses the monitor or camera.
- Audio source: test signals, silence, system sound (what plays on the chosen output) or an audio input (microphone, line
  in) — the default device or one from the list.
- The picture of every source is fitted into the chosen channel format (Video format) with black bars for other aspect
  ratios; the mouse cursor is recorded.
- The tile bar shows the source (Screen 1, camera name). Input settings are saved in the channel list.
- Recording, pause, split, common group start and live output work with the new sources in the same way.

Stop:
- Closing the file waits until picture and sound reach the common Stop moment (600 ms at most). Audio devices deliver data
  with a delay, and without this the end of the sound could be up to 0.17 s shorter than the picture.

Test: `tests\rec_test.ps1 -Source screen -Audio loopback|device|none`.

Not checked on hardware: the Camera input — the development machine has only virtual cameras (NDI Webcam, OBS), which give
no picture without a running source program.

Not there yet: choosing a window instead of the whole screen, choosing camera resolution and frame rate, audio volume and
delay control, more than two audio channels.

## 1.4

A common moment for a group of channels:
- REC, PAUSE and STOP for the selected channels act in all channels at the same moment — the difference between channels
  does not exceed one frame (previously channels started one after another, about 60 ms per channel).
- A group start has two steps: first the program prepares recording in all channels, then it sets one start moment (about
  80 ms later) from which they all start writing. The files of a group therefore share a zero point and have the same
  number of frames (±1).
- All channels run on one clock, and the description file (.json) gives on it the start moment and the time of the first
  and last recorded frame — for checking synchronisation and arranging material in the edit.
- Closing the program and the automatic stop for lack of space also end recordings at a common moment.

Test: `tests\sync_test.ps1 [-Channels 16] [-PauseAt S -PauseFor P]`.

Limitation: channels have different frame phases (every source ticks its own way), so “the same moment” means accuracy to
one frame, not to a sample. A group split still cuts every channel at its own nearest key frame.

## 1.3

Live output during recording:
- The Live output section can be changed at any time, also while recording and paused: switch on, off, between NDI and SRT,
  change the name, address or bitrate. The recording goes on without a break.
- The other settings of the Output tab (folder, container, encoder…) are still locked while recording.
- A failure of an output switched on during a recording (for example a busy port) switches off only the output — the file
  is untouched.
- Technically: the output branch is attached to a running channel like the recording branch, instead of being a fixed part
  of it; changing the output no longer rebuilds the channel or interrupts the preview.

Test: `tests\rec_test.ps1 -LiveCycle S [-LiveType srt|ndi]` (switching the output every S seconds while recording) and
`tests\live_test.ps1 -EnableAfter S` (output switched on S seconds after the recording starts).

Plan: the common start moment of several channels moves to 1.4, further items by one version.

## 1.2

Session and channel lists:
- A channel list can be saved to a `<session>.isorec.json` file and loaded back: channels in order, names, input,
  recording (folder, name template, container, encoder, bitrate, auto-split) and live output settings, selection.
- LOAD and SAVE in the Channel list group; in the ☰ menu: New list, Load list…, Save list, Save as…, Recent lists (the last
  8). Shortcuts: Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S.
- The session name in the header is editable (click). An asterisk next to the name means unsaved changes. A session without
  a name takes it from the file name on the first save.
- Autosave 2 s after every change (time of the last autosave in the status bar); after a crash the program offers to
  restore the unsaved list.
- At startup the program opens the last used list (☰ → Open last list at startup).
- Closing the program, a new list and loading another one ask about unsaved changes. Replacing the list during recordings
  needs confirmation and finishes the files first.
- Saving is atomic (temporary file + replace). Loading is tolerant: unknown fields are skipped, missing ones get defaults.

Test: `tests\list_test.ps1` — a list loaded and saved again is identical; autosave after killing the process, restoring,
opening the last list (in a separate settings profile `ISOREC_PROFILE`).

Not there yet: a common start moment of several channels (a separate plan item, 1.3), remembering the window layout and the
disk test results in the list.

## 1.1

Live output (Output tab → Live output):
- Every channel can send picture and sound to NDI or SRT in parallel with recording — and without it.
- NDI: the source name can be typed (the channel name by default); no compression on the program side.
- SRT: MPEG-TS with H.264 + AAC, its own stream bitrate (2–20 Mb/s) independent of the recording. Address `:9001` —
  receivers connect to this computer; `host:9001` — the program connects to the receiver. The default port is 9000 + channel
  number.
- The tile shows a blue NDI / SRT badge. When the output fails (busy port, no NDI runtime), the badge turns grey, there is
  a message in the status bar, and preview and recording continue.
- Recording pause and split do not interrupt the output. The output is set before recording (settings are locked while
  recording). A copy of a channel (DUPLICATE) has the output off, so that the name or port is not duplicated.

Test: `tests\live_test.ps1 -Type srt|ndi` — receiving every channel's stream during recording and checking the files.

Not there yet: a virtual camera (for now through NDI Tools → Webcam), SRT with a password, RTMP, output with audio other
than stereo. Plan: session and lists move to 1.2, further items by one version.

## 1.0

Pause:
- PAUSE on a tile, in the large preview window, for the selected channels and on the `P` key suspends the recording; PAUSE
  again or REC resumes it in the same file. STOP during a pause ends the file where the pause began.
- The file shows no trace of the pause: video time stamps are continuous to the frame, picture and sound get the same
  offset, so pauses do not desynchronise them even after many repetitions. A key frame follows right after resuming.
- At the cut the audio can have a gap of up to about 60 ms (it is trimmed to the borders set by the video frames).
- A paused tile has an amber frame, a lit II button and a stopped counter; the time counter shows the length of the
  material without pauses. Time-based auto-split also counts only recorded material.
- For the selected channels PAUSE works as one button: if any channel is recording, it pauses the recording ones; otherwise
  it resumes the paused ones.
- The description file (.json) has a list of pauses: position in the file and length of each.

Test: `tests\rec_test.ps1 -PauseAt S -PauseFor P [-PauseCount N]` — material duration, continuity of video and audio time
stamps, common end of picture and sound, number of pauses in the description.

Not there yet: a common start and pause moment of several channels (channels react one after another), saving and loading
lists.

## 0.9

Large preview window:
- REC / PAUSE / STOP / SPLIT buttons for the channel under the picture, audio meters next to them.
- The buttons are available and lit by the same rules as on the tile (PAUSE will work from the version with pause).

Test: `IsoRecorder.exe --demo N --shot-big K shot.png --big-rec` clicks REC and STOP in the window.

Plan: pause moves to 1.0, session and lists to 1.1, further items by one version.

## 0.8

Large preview:
- A double-click on a tile picture opens a window of about 80% of the screen with a large preview of the channel.
- The window shows channel number and name, format, state frame, recording time and L/R audio meters with a dBFS scale.
- While the window is open the channel delivers a 1280×720 preview at the full frame rate (normally 480×270, 15 fps).
- Closing: Esc, a double-click in the window or the window button. The window does not block the program; a double-click on
  another tile switches it to that channel. A double-click on the name label still renames.

Test: `IsoRecorder.exe --demo N --shot-big K shot.png`.

Plan: pause moves to 0.9, session and lists to 1.0, further items by one version.

## 0.7

Channel order:
- A tile can be dragged with the mouse to another place in the grid. A semi-transparent copy of the tile follows the
  cursor, an orange line shows the insertion point. Dropping outside the grid changes nothing.
- A tile can be dragged by the picture or by its bar (outside the buttons); an ordinary click works as before.
- The MOVE UP / MOVE DOWN buttons remain. Reordering interrupts neither preview nor recording.

Test: `IsoRecorder.exe --demo N --drag-test A B [shot.png]` drags tile A onto the place of tile B with mouse events and
prints the channel order.

Plan: pause moves to 0.8, session and lists to 0.9, further items by one version.

## 0.6

Split:
- SPLIT on a tile and for the selected channels: closes the current file and starts the next one at once, without losing
  frames.
- Auto-split on the Output tab: every 1–60 minutes or every 1 / 2 / 4 GB.
- Parts numbered from 001; the number of the current part is shown on the tile next to the time. Every MKV part starts
  from zero.
- A new container to choose: MPEG-TS (besides MKV).
- A recording description file (.json) next to the video files: channel, encoder, start and end times in UTC, list of
  parts with their position on the recording timeline.

Disks:
- The header shows the disk that will fill up first, the time left and the number of disks in use.
- Disks window (click on the Disk cell or ☰ → Disks…): free space, channels, data rate needed, time left.
- Write-speed test of 10 s / 60 s for every disk: average, worst second and a verdict against the channels' needs.
- A warning when less than 30 minutes or 10% of space is left; below 1 GB the recordings on that disk are stopped with the
  files closed properly. A warning for a folder on a FAT32 disk and when writing cannot keep up.

Test: `tests\rec_test.ps1` with the options `-SplitEvery`, `-AutoSplit`, `-Container`.

Not there yet: pause, a common start moment of several channels, saving and loading lists.

## 0.5

Recording:
- Rec / Stop on a tile and for the selected channels: recording to MKV (H.264 + AAC), one file per channel, the preview
  runs without a break.
- The encoder is chosen automatically after a real test encode (NVENC → Quick Sync → AMF → Media Foundation → OpenH264)
  or set in the settings; when the chosen one does not work, the program takes the next and says so.
- Output tab: folder (separate for each channel), name template, encoder, video and audio bitrate, “Apply to selected
  channels”. Input and Output are locked while recording.
- File names from the template `{session}_{index:02}_{channel}_{date}_{time}_{part:03}`; default folder:
  Videos\ISO Recorder.
- Stop finalises the file (10 s limit); closing the program and removing a channel during a recording finish it first.
- On the tile: red frame, time counter, SAVING state; in the header: recording time of the active channel, REC, total write
  rate, number of hardware encoder sessions.
- Test: `tests\rec_test.ps1` (ffprobe: duration, start from zero, key frame at the beginning, PTS continuity).

Interface:
- The Selection row has smaller buttons and two new actions on the selected channels: DUPLICATE and REMOVE.
- Right-button menu on a tile (Duplicate / Remove); shortcuts Shift+Del, Ctrl+D, R, S.
- The state legend (REC / PAUSED / PREVIEW / WAITING) moved to the status bar.

Not there yet: pause and split (the buttons show a message), a common start moment of several channels (channels start one
after another, about 60 ms apart), a monitor for several disks and the write-speed test.

## 0.4

- The control panel moved from under the grid to the right column, below the inspector (four groups one under another).
- The video block takes the full window height, and its width is calculated so that 16 tiles 16:9 (4×4) fill it exactly,
  with equal margins; the right column gets the rest of the width (384–560 px).
- Larger tiles: at 1600×900 the frame is about 289×163 px instead of 247×139.
- The contents of the inspector tabs scroll; the channel counter is in the title of the Channel list group.
- Version plan shifted by one.

## 0.3

- The video frame is always 16:9 — on tiles and in the inspector. Sources with other aspect ratios are fitted completely,
  with black bars; nothing is cropped.
- Active channel: an orange frame around the whole tile and an orange label (instead of a thin white line).
- Selected channels: a larger white check box and a lighter bar under the picture.
- Inspector: choice of the test generator format (16:9, 4:3, 9:16, 2.40:1, 1:1) for checking aspect ratios.
- Final specification: description of sessions and channel lists (5.5), recording to several disks (5.6) and the
  write-speed test (5.7).
- Version plan shifted by one.

## 0.2

- Interface in one language: English by default, Polish, German, Spanish, Italian and French to choose (☰ → Language; the
  choice is remembered, applied without restart and without interrupting channels).
- The control panel divided into four groups: Selected channels, Selection, Active channel, Channel list.
- New SELECT NONE and INVERT buttons (shortcuts: Ctrl+A, Ctrl+Shift+A, Ctrl+I); SELECT ALL now only selects.
- ADD SOURCE moved to the Channel list group; MOVE UP / MOVE DOWN to the Active channel group.
- Button width fitted to the text; the header fits at 1600 px in every language.
- Version plan shifted by one: recording from 0.3 (details: `instrukcja_koncowa.md`, chapter 6).

## 0.1

- Project skeleton: CMake + Ninja, Qt 6 Widgets, GStreamer (MSVC x64); scripts `scripts/build.ps1` and `scripts/run.ps1`.
- Main window following the mockup: header (session, recording time, RTC timecode, disk, CPU), tile grid, inspector,
  control panel, status bar.
- Channel tile painted as a whole: picture, state frame, selection box, format, audio meter, label, button bar.
- Channels with a test generator (video + audio): 15 fps preview and level meters; up to 16 channels, a separate pipeline
  per channel.
- Adding, removing, selecting, active channel, renaming, moving up/down, 2×2 / 3×3 / 4×4 views.
- Inspector: name, test pattern and audio signal of the active channel.
- Environment check: `IsoRecorder.exe --check-env` and ☰ → Diagnostics.
- Helper modes: `--demo N`, `--screenshot file.png`.
- Standalone package: `scripts/package.ps1` assembles `dist\IsoRecorder\` (EXE + Qt + GStreamer, runs with a double-click);
  built for every version, replaces the previous one, not committed to the repository.

Not working yet (buttons visible but disabled or showing a message): recording, split, pause, saving/loading the list, real
inputs, scheduler and the List view. Current version numbers: `instrukcja_koncowa.md`, chapter 6.
