# ISO Recorder — final specification

*English copy maintained in this fork. The Polish `instrukcja_koncowa.md` is the upstream original and may lag behind this file.*

> This document **overrides** `instrukcja.md` wherever they differ. Anything not covered here is governed by the wording in `instrukcja.md`.
> It was created from a review of: `instrukcja.md`, `rozmowa.md` (another model's remarks), `mockup/interfejs.html` + `interfejs.png` and an inspection of the machine on which the program is being built.
> Date: 2026-11-09.

---

## 1. Binding decisions (summary)

| # | Decision |
|---|---------|
| D1 | Stack unchanged: **C++20 + Qt 6 Widgets + GStreamer (MSVC) + CMake/Ninja**. |
| D2 | **The mockup is the interface specification.** Ch. 6.1–6.2 of `instrukcja.md` (ASCII sketch, tabs in the channel card, menu bar) cease to apply — see ch. 5 below. |
| D3 | **Limit of 16 channels from the first version** (not 4, as rozmowa proposes). One pipeline per channel makes the limit a constant, not a cost. The number of *input types* is limited in successive versions, not the number of channels. |
| D4 | **Pause**: in encoder mode — a real pause by rewriting PTS before the encoder (ch. 3.1). In passthrough mode — pause = closing the part, resume = a new part. |
| D5 | **WHIP/WHEP stay in scope**, but as the last input type (the last plan version) and only when the plugin loads. MediaMTX as a gateway is a documented alternative, not a replacement. |
| D6 | **Input types and codecs are gated by availability**: at start the application checks which GStreamer elements actually work; unavailable items are greyed out in the UI with a reason ("no ndi plugin", "no HW encoder"). |
| D7 | Versioning: **0.1, 0.2, … every 0.1** — every version is a commit + tag `v0.N` + push to the private repo `studiokrause/iso-recorder`. |
| D8 | File tests (`ffprobe`) from the first version with recording, not at the end. |
| D9 | Interface in one language at a time: English by default, PL, DE, ES, IT, FR selectable (5.8). |

---

## 2. Assessment of the remarks from `rozmowa.md`

| Remark from another model | Verdict | Reasoning |
|---|---|---|
| 1. Pause through `gst_pad_set_offset` is risky; MVP without pause, then "pause = new part" | **Partly valid** | The diagnosis is accurate (the code from 9.5 is wrong — see 3.1), but the conclusion goes too far. Before the encoder the frames are raw and rewriting PTS is simple and reliable. "Pause = new part" remains only for passthrough. |
| 2. `whipserversrc` is young, MediaMTX is better | **Partly valid** | The risk is real, but the mockup shows a WHIP channel, and a gateway is an extra process to deploy and watch. It stays native, at the end, behind the availability gate (D5, D6). |
| 3. ±1 frame between channels is real only for `testsrc` | **Valid** | The shared clock aligns *the moment recording starts*, not the delay of the sources (SRT 200 ms, NDI ~1–2 frames, HDMI ~0). The criterion was rewritten in 3.4. |
| 4. A list of encoder names is not enough, `probeOpen()` will not detect D3D11 memory problems | **Valid** | Replaced by a trial of a real mini-pipeline (3.3). |
| 5. A `gst-inspect` check before M1 | **Valid** | Built into the application as the `--check-env` mode (3.6) — it also works on the customer's machine. |
| MVP = 4 channels | **Rejected** | See D3. |
| Chips on the tile require `paintEvent`, not QSS | **Valid** | The tile is a single widget painted entirely with `QPainter` (5.2). |
| `git init` + `.gitignore` as the first step | **Valid** | Plus a private repo on GitHub. Files `*.isorec.json` are **not** ignored globally (the example list in `examples/` is meant to be in the repo) — only the recordings directory and build are ignored. |
| A 5–6 week schedule for the MVP | Irrelevant | Replaced by the version plan (ch. 6). |

---

## 3. Substantive corrections to `instrukcja.md`

### 3.1 Pause (replaces the fragment 9.5 "Pause")

Errors in the original:

- The code computes the break **separately on each pad** from the buffer's `pts`, while the text below requires a shared value. Audio and video get different offsets (audio buffers have a different granularity) → A/V drift after every pause.
- `gst_pad_set_offset()` called from inside a probe on the same pad changes *running time* by re-sending the segment event; hardware encoders and `splitmuxsink` react to this differently. It is not predictable.
- The first break: `m_pauseStartPts` is set at the first *rejected* buffer of a given pad, i.e. at a different time for A and V.

Binding solution (encoder mode):

1. The pause state is kept by `RecordBin` in one structure under one mutex: `paused`, `pauseStartRt`, `pausedTotal` — all in **pipeline running time**.
2. `pause()` stores `pauseStartRt = running_time_now`. `resume()` sets `resumePending`.
3. The **video** probe is the "clock of truth": the first video frame after `resume()` determines `resumeRt` = its running time; then `pausedTotal += resumeRt - pauseStartRt`. The pause boundaries therefore always lie on a frame boundary.
4. Both probes (A and V): a buffer with a running time in the pause window → `DROP`; the others → `gst_buffer_make_writable`, `PTS -= pausedTotal`, `DTS -= pausedTotal` (if valid). The first buffer after resume gets `GST_BUFFER_FLAG_DISCONT`.
5. Audio: a buffer crossing the pause boundary is rejected entirely (error ≤ 1 buffer ≈ 10 ms, without accumulation, because `pausedTotal` is shared).
6. After resume, `force-key-unit` to the encoder.
7. A channel without video (audio only): the clock of truth is the audio probe.

Passthrough mode: Pause = `split` + holding recording until the next key frame after Resume; the file after resume is a new part (`{part}` grows). The UI shows this explicitly in the button tooltip.

Acceptance test (from the version with pause): Rec 10 s → Pause 5 s → Resume → 10 s → Stop; `ffprobe`: duration ≈ 20 s (±2 frames), video PTS strictly increasing without a gap > 1.5 frames, start/end difference of A and V < 40 ms.

State after version 1.0 (encoder mode) — implemented in the probes at the input of the recording branch (`Channel::recBuffer`):

- One state structure under one mutex, times in running time; the timestamp in the file = running time − recording start − sum of pauses, the same sum for picture and sound.
- Both pause boundaries are determined by the video frame: the first frame after clicking Pause is the first rejected one, and the first frame after clicking Resume lands exactly in its place — the picture timestamps are continuous to the frame.
- Audio is trimmed conservatively (a doubtful buffer is rejected), so a gap of up to about 60 ms may appear at the cut point, but the timestamps never overlap; the first buffer after resume has `DISCONT`.
- After resume `force-key-unit` goes to the encoder. Stop also works while paused. The pauses are in the description file (`pauses`: `atMs`, `durationMs`).
- Results (Quick Sync, 720p25): 1–3 pauses, MKV and MPEG‑TS, 16 channels, with auto-split — the material duration matches, no gaps in the picture timestamps (< 61 ms), the end of picture and sound within < 60 ms, the same as without pause.
- Not done: pause in passthrough mode (a new file part) — it will come together with passthrough; a shared pause moment of many channels — together with the group start.

Local inputs — state after version 1.5:

- The sources are built by `Channel::sourceDescription()`: every picture source ends with the same format (channel size and frame rate, square pixel, `videoconvertscale add-borders`), audio — stereo 48 kHz. The rest of the pipeline (tee, preview, recording, live output) is shared and does not know where the signal comes from.
- Screen: `d3d11screencapturesrc monitor-index=N show-cursor=true ! capsfilter caps="video/x-raw(memory:D3D11Memory),framerate=F/1" ! d3d11download ! videoconvertscale`. A format with D3D11 memory must be given through `capsfilter caps="…"` — the shorthand with parentheses is a syntax error in `gst_parse_launch`.
- Camera: `mfvideosrc device-path=… ! decodebin ! videoconvertscale ! videorate` (decodebin in case of MJPEG). Not verified on hardware.
- Audio: `wasapi2src [loopback=true] [device=…] ! audioconvert ! audioresample`. The pipeline clock remains the system clock (the group's shared `T`), not the device clock.
- Device list: `GstDeviceMonitor` (`src/media/Devices`), refreshed when the input type changes. Screens are numbered in the order of the d3d11 provider (= `monitor-index`).
- Stop waits until the picture and sound probes see a buffer with a time ≥ `T` Stop (at most 600 ms), and only then closes the branch — hardware sources deliver data with a delay.
- The assumption "PTS = running time" holds for these sources (they are "live" and stamp buffers with the pipeline clock); recomputation through the segment will only be needed for network inputs.

Network inputs — state after version 1.6:

- SRT and RTSP go through `fallbacksrc` (`timeout=2 s`, `restart-timeout=3 s`, `retry-timeout=24 h`, `enable-dummy=true`, `immediate-fallback=true`): the element decodes the stream itself, on loss it holds the last frame until `timeout`, then delivers a black picture and silence and restarts the source until it succeeds. The rest of the pipeline sees a continuous signal.
- The loss is detected by `Channel::pollSource()` once a second: the active input of the internal `fallbackswitch`es has priority > 0. The element's `status` property is not suitable for this (a source waiting for a connection is also "running").
- **Segments**: a source starts a new time segment after reconnection. The probes at the input of the recording branch remember the source segment (picture and sound separately), replace the SEGMENT event with a fixed segment from zero, and recompute the buffer timestamps from the source segment to running time. Rewriting PTS without replacing the segment ended in frames rejected by the encoder (timestamps from before the start of the new segment). This replaces the earlier assumption "PTS = running time".
- NDI goes the same way: the `fallbacksrc` source is the bin `ndisrc ! ndisrcdemux` with fixed "video" and "audio" pads (`Channel::makeNdiSource`), with `restart-on-eos=true`; the demuxer pads are linked anew after every reconnection. The source name (`COMPUTER (name)`) is in `InputConfig::uri`, the list of sources is provided by `Devices::ndiSources()`. Only the picture decides about the loss (a source without audio gets silence).
- RTSP: `rtspsrc` has a 2 s buffer (jitterbuffer), so the picture is delayed by 2 s, after a break what was in the buffer is lost, and on reconnection a gap of about 1.9 s remains in the timestamps (`videorate` does not fill the break between segments). SRT does not have this gap.
- Stop waits for buffers up to `T` Stop for at most 2 s + pipeline latency, for network inputs at least 3 s.
- **Never** stop the RECONFIGURE event going from the `tee` to the source. In 1.6 there was a "shield" there (`identity` with a probe) — the source could then not negotiate the format with the recording branch, which cost about 0.1 core per channel (needless conversion) and saturated the machine at 16 channels. Removed in 1.7.
- **State changes with a timeout** (1.7): `setStateTimed()` performs `gst_element_set_state` in a helper thread (`gst_element_call_async`), and the window thread waits at most 2.5 s (start) or 2 s (stop). Device drivers can block a state change forever (a virtual camera without a source blocks the transition to NULL). After exceeding the timeout the pipeline is abandoned (`Channel::abandonPipeline`: preview and bus calls detached, generation number incremented), and the process exits through `TerminateProcess`, because hung threads would block `gst_deinit`.
- Test tool `tests/tools/rtsp_test_server.cpp` (GstRtspServer) is built together with the program and does not go into the package.

Source failures and log — state after version 2.0:

- **Automatic restart** (`Channel::sourceFailed`, `scheduleRetry`): an error from outside the recording and output branch or an EOS of the whole pipeline → if the channel was recording, the recording branch is detached and gets EOS directly from the window thread (the source is no longer transmitting, so the blocking probe would never be called), the file closes correctly (limit 3 s) → the pipeline is taken down, state Error → restart after 5, 10, 20, then every 30 s → after a successful start `autoRecordRequested()` and the manager starts a new recording. Changing the channel settings resets the retries.
- The start timeout ("the source does not respond") does not trigger retries: every attempt blocks the window for 2.5 s.
- **Reaction to signal loss** (`InputConfig::lossPolicy`, SRT/RTSP/NDI) works in `pollSource()`: `pause` → `pauseRecording()` on loss and `resumeRecording()` on return (the `m_autoPaused` flag, so as not to resume a manually enabled pause); `split` → `split()` on return. The loss is only detected after switching to the substitute picture, so before the pause another 2–3 s of the held frame still goes into the file.
- **Window**: `d3d11screencapturesrc capture-api=wgc window-handle=…`; the handle is looked up by title (`Devices::findWindow`: exact, then "contains") at every channel start. Closing the window = source error → retries until the window returns.
- **Camera mode**: sizes from `gst_device_get_caps`; forced through `capsfilter caps="video/x-raw,width=W,height=H;image/jpeg,width=W,height=H"` before `decodebin`.
- **Input volume**: the `volume name=avol` element in the audio path; changing only the volume or the reaction to loss does not restart the channel and works while recording.
- **Event log** (`src/core/EventLog`): everything that goes through the `ChannelManager::notice` signal, plus program start; a daily file `logs\events_YYYY-MM-DD.log` in the program data directory, opened for every entry; in test modes memory only (`--dump-log file` writes it at the end).

Settings, monitoring, folders — state after version 2.2:

- **Settings** (`src/app/SettingsDialog`, `src/core/AppSettings`): values in the registry next to the language and the recent files list. The default recording parameters are given to every channel added with the ADD SOURCE button (only in a normal run; test modes have built-in values).
- **Monitoring** is a **separate pipeline** (`appsrc → audioconvert → audioresample → wasapi2sink sync=false`), fed with shallow buffer copies from a probe on the `fakesink name=afake` pad in the channel's audio path. The first version was a branch attached to the `tee` with `errorignore` — a sound card failure then stopped the channel's audio path and spoiled the recording (`errorignore` does not convert FLUSHING). General conclusion: an output whose failure must not touch the recording has to be a separate pipeline, not a branch.
- Monitoring is exclusive (`ChannelManager::setMonitored`), the card is given by `AppSettings::monitorDevice()`; after a channel restart monitoring comes back by itself.
- **The location of file parts** is provided by the `format-location` signal of splitmuxsink (`Channel::onFormatLocation`), not the `location` pattern: the current part's folder is under a mutex and can be changed before the split (`splitToFolder`). The part number is counted by its own counter. The description file stores the part paths relative to each other.
- **Test clocks** (patterns 100 and 101): the frames are drawn by the program (`Channel::pushClockFrame`, QPainter) and fed through `appsrc name=gen`; a timer in the window thread, `videorate` behind the source evens out the intervals. The digital clock shows the frame number and a seconds bar.

### 3.1a Recording — state after version 0.5

- The recording branch (`queue → conversion → encoder → h264parse` and `queue → audioconvert → avenc_aac → aacparse` → `splitmuxsink` with `matroskamux`) is attached to the running pipeline on Rec and detached after Stop; the preview is not interrupted.
- `splitmuxsink`: the muxer is given through the `muxer` property **before** requesting pads (`muxer-factory` only works with `async-finalize=true`), `async-finalize=false`, `start-index=1`.
- Timestamps: the probe at the input of both queues subtracts a shared base (running time at the moment of Rec) and rejects buffers from before it — the file starts at zero, picture and sound have the same base. This is the same mechanism on which pause (3.1) and group start (3.4) will be built. The assumption of this version: PTS = running time (true for test sources; for real inputs a recomputation through the segment will come).
- Stop: blocking the `tee` outputs → detaching → EOS to the branch → waiting for the branch's EOS passed through the pipeline's `message-forward` (`GstBinForwarded`) → only then taking down the branch. Timeout 10 s, after which a forced close and a message.
- An error inside the recording branch ends only the recording; the channel preview keeps running.
- Closing the window while recording first finalizes all files.
- Encoder: a mini-pipeline trial for the resolution and frame rate, the result cached; order NVENC → Quick Sync → AMF → Media Foundation → OpenH264. GOP = 1 s.
- Until version 1.3 Rec for multiple channels started them one after another (about 60 ms per channel). **Since 1.4** the group has a shared instant `T`: all pipelines use the GStreamer system clock (`gst_pipeline_use_clock`), so one clock value means the same instant in every channel (running time = clock − the channel's `base_time`). Start: `startRecording` attaches the branches (base = infinity, nothing passes), then `beginRecordingAt(T)` with `T` = now + 80 ms sets the base in all channels. Pause, resume and Stop get one `T` = now; Stop rejects buffers from `T` in the probes and only then closes the branch. The description file has `startClockNs`, `firstFrameClockNs`, `lastFrameClockNs`. Result on 16 channels 720p25: first frames 1–39 ms after `T`, last frames in a spread of 33–35 ms, frame count 247–248, pause position within a spread of 33 ms.
- Results on the development machine (Quick Sync, 720p25, 8 Mb/s): 16 channels simultaneously without dropped frames; 50 Rec/Stop cycles on 2 channels — 100 correct files, handle count and memory without growth. Repeatable test: `tests\rec_test.ps1`.

### 3.1b Split, parts and description file — state after version 0.6

- **Manual split** (SPLIT on the tile, for selected channels, shortcut `X`): `force-key-unit` to the encoder + the `split-now` signal; the cut is on the nearest key frame, without losing frames (test: the sum of part frames = recording duration × frame rate).
- **Auto-split** (Output tab): every 1–60 min (`max-size-time` + `send-keyframe-requests`) or every 1/2/4 GB (`max-size-bytes`).
- **Parts**: `{part}` grows from 001; the current part number is visible on the tile next to the time. Every MKV part starts at zero (`matroskamux offset-to-zero`), in MPEG‑TS the timestamps are continuous between parts.
- **Containers**: MKV (default) and MPEG‑TS (`mpegtsmux`). MOV/MP4 in the stage with codecs.
- **Description file** `<name without the part number>.json` (schema `isorec.recording`), written after the recording ends: session, channel, source, format, encoder, bitrate, start and end time in UTC, pipeline running time at the moment of start, list of parts with `startMs`/`endMs` on the recording axis and size, the `clean` marker and the stop reason. It is used for synchronization in editing and is the basis of the `tests\rec_test.ps1` test.
- **Disk cannot keep up**: when a channel's recording queue is more than half full for 5 s, the program prints a warning (once per recording).

### 3.2 Stop, split and `splitmuxsink`

- **`async-finalize=false`** (the original in 5.4 gives `true`). With `true` the file closes in the background and the EOS message does not mean the file is ready; for MKV/TS finalization takes milliseconds anyway. Consider `true` only for MP4 with a large `moov`.
- `split-at-running-time` is an **action signal**, not a property (the original 9.6 suggests a property).
- The bus bridge from 9.3 returns `GST_BUS_DROP`, so **nothing in the application may use `gst_bus_pop`/`gst_bus_timed_pop`** — waiting for finalization relies solely on the message passed to Qt + a `QTimer` with a timeout.
- The bridge must hold a `QPointer<Channel>`/context object; the bare pointer from the original dangles after the channel is deleted, when messages are still in the queue.
- `fMP4` (`isofmp4mux`) inside `splitmuxsink` — "to be checked" status, not a promise. Guaranteed containers: **MKV, MPEG‑TS**; MOV/MP4 through `qtmux` in robust mode (`muxer-properties`).
- A channel without audio: `RecordBin` is built with the video branch only (the original assumes always two pads).

### 3.3 Encoders (replaces 9.7)

- `probeOpen()` (READY/PAUSED on the element alone) does not detect memory negotiation errors or the session limit. It is replaced by a **mini-pipeline trial**: `videotestsrc num-buffers=8 ! <target caps> ! [d3d11upload] ! <encoder with settings> ! fakesink`, synchronously, with a 3 s timeout; the result is cached for the session, key: encoder × resolution × fps × bit depth.
- The trial is repeated **at every Rec** for encoders with a session limit (NVENC); on failure — the next one from the list and a warning in the status bar.
- The NVENC session limit depends on the driver version — **do not hard-code a number**. The indicator in the header from the mockup ("NVENC 12/∞") becomes **"HW ENC n"** (number of active sessions, no denominator).
- The "Auto (HW)" order: NVENC → QSV → AMF → MF → OpenH264 (unchanged), but determined from the trial results, not from the mere presence of the factory.

### 3.4 Synchronization (replaces the criterion from 9.6 and ch. 11)

- Guaranteed: all channels from one group command start recording from the first frame with a running time ≥ the shared `T` (shared clock and `base-time`). This gives **±1 frame in the time the frame reaches the application**.
- Not guaranteed: content consistency between channels — different sources have different delays. For editing the sidecar is used: the UTC time and running time of the first frame of every part + RTC timecode.
- The acceptance criterion "±1 frame between channels" applies to `testsrc` and local inputs of the same type; for network ones — "start difference ≤ 1 frame + the declared source delay".

### 3.5 Preview (correction of 9.4)

- `videorate drop-only=true max-rate=15` must stand **before** scaling (the original scales all 50 frames/s, then throws away 70%).
- `d3d11scale` and `d3d11convert` are the same element today — `d3d11convert` is enough.
- Software sources (`videotestsrc`, SW decoders) need `d3d11upload`; the builder inserts it conditionally. A variant without GPU (`videoconvertscale`) must exist as a fallback — a virtual machine and an RDP session have no D3D11 with an encoder.
- The preview size depends on the view: 2×2 → 640×360, 3×3/4×4 → 480×270; the inspector uses the same frame as the active channel's tile (no second branch).

### 3.6 Environment and tools (corrections of ch. 2 and 4)

- **Qt "LTS" does not apply to the LGPL license** — LTS fixes after the first months go only to commercial customers. The note "Qt 6.8 LTS" becomes: **Qt ≥ 6.8, open-source release, version pinned in `CMakePresets.json`**. Installation through `aqtinstall` (no Qt account), not through the Online Installer.
- **MSVC**: "v143 / VS 2022" → **v143 or newer**. The development machine has VS Build Tools 18 (MSVC 14.51) with its own CMake and Ninja; the Qt `msvc2022_64` binaries are ABI-compatible with it.
- **GStreamer**: "1.26.x" → **the current stable MSVC x64 series, version pinned**; `whepsrc` from `webrtchttp` is outdated — use `whepclientsrc`.
- `main.cpp`: the application directory from `GetModuleFileNameW`, not from `argv[0]` (it fails when launched from a shortcut/PATH).
- GStreamer working mode: in a development build from the system installation (`GSTREAMER_1_0_ROOT_MSVC_X86_64`), in the package — from the application directory. This is switched by the presence of `gstreamer-1.0\` next to the EXE.
- **`IsoRecorder.exe --check-env`**: prints the GStreamer version and a table of required elements (present/missing) plus the encoder trial results; returns a code ≠ 0 when mandatory elements are missing. The same report is in the application (menu ☰ → Diagnostics).
- Version in CMake: `project(IsoRecorder VERSION 0.1.0)`; `createdWith` in the JSON takes it from the build (the original has "1.0.0" hard-coded).

### 3.7 Development machine — state as of 2026-11-09

| Item | State |
|---|---|
| System | Windows 10 IoT LTSC 2021 (19044) — WGC works, the yellow border cannot be disabled → for monitors DXGI by default |
| CPU / RAM | i5‑8400T (6 cores), 32 GB |
| GPU | Intel UHD 630 → **QSV only** (no NVENC/AMF) |
| MSVC, CMake, Ninja, Windows SDK | present (VS Build Tools 18) |
| Qt | 6.10.3 `msvc2022_64` in `C:\Qt` (installed 2026-11-10 through `aqtinstall`) |
| GStreamer | 1.28.8 MSVC x64 in `%LOCALAPPDATA%\Programs\gstreamer\1.0\msvc_x86_64` (per-user installation, **without** the `GSTREAMER_1_0_ROOT_MSVC_X86_64` variable — the scripts find this path themselves) |
| Plugins | `--check-env`: complete except `nvh264enc` and `amfh264enc` (no such GPU); present are, among others, `qsvh264enc`, `ndisrc`, `srtsrc`, `whepclientsrc`, `whipserversrc`, `fallbacksrc` |
| NDI Runtime 6 | present |
| ffmpeg/ffprobe | present (`D:\VideoTools\ffmpeg`) |
| HDMI cards / cameras | none detected |

Conclusions: the "16 × 1080p50 with encoding" profile is unattainable on this machine (realistically ~3–4 channels of 1080p through QSV; more only in passthrough). 16-channel tests should be run on `videotestsrc` at 720p25 or in passthrough. The DeckLink/UVC inputs can be implemented here, but **they cannot be verified here** — in the version notes they will be marked as "not verified on hardware".

### 3.8 Minor items

- Repo: in `.gitignore` — `build/`, `dist/`, `out/`, `*.user`, the recordings directory; `mockup/` stays in the repo; `/media/` (Pixabay photos for the mockup) has been local only since 2026-11-12 — the repo is public, and the photo license does not allow distributing them separately (the mockup without them shows empty tiles).
- `SetDefaultDllDirectories(APPLICATION_DIR | SYSTEM32)` from 12.21 blocks loading the NDI Runtime from its own directory → use `LOAD_LIBRARY_SEARCH_DEFAULT_DIRS` + `AddDllDirectory` for the application directory.
- Autosave "on every change" → with a 2 s delay (debounce), otherwise dragging a slider saves the file dozens of times per second.
- Group Stop with confirmation (6.3) — confirmation only when ≥ 2 recording channels are being stopped; a single Stop on a tile works immediately.

---

## 4. Feature scope — unchanged relative to F1–F8

All features from ch. 1.1 of `instrukcja.md` remain in scope. Only the delivery order changes (ch. 6).

---

## 5. Interface — according to the mockup

### 5.1 Window layout

```
┌ native Windows title bar: "ISO Recorder — <session>" ─────────────────────────────────┐
├ HEADER 72 px: Session │ Recording time + REC │ Timecode RTC │ Disk │ statistics │ ☰ │ View
├───────────────────────────────────────────────┬───────────────────────────────────────┤
│ VIDEO AREA                                    │ INSPECTOR                             │
│  4×4 grid of 16:9 tiles                       │  16:9 preview, L/R meters             │
│  equal margins on all sides                   │  Input / Output / Scheduler tabs      │
│  and between the tiles                        │  (tab content scrollable)             │
│                                               ├───────────────────────────────────────┤
│                                               │ CONTROL PANEL (4 groups vertically)   │
│                                               │  Selected channels: REC PAUSE STOP SPLIT
│                                               │  Selection: ALL NONE INVERT DUPLICATE REMOVE (small)
│                                               │  Active channel: MOVE UP · MOVE DOWN  │
│                                               │  Channel list (n / 16): ADD · LOAD · SAVE
├───────────────────────────────────────────────┴───────────────────────────────────────┤
└ STATUS BAR 22 px: Autosave · last events · message · state legend (REC / PAUSED / PREVIEW / WAITING)
```

**Video area proportions.** The video area takes the whole height between the header and the status bar. Its width is **computed from the height** so that 4 × 4 tiles (16:9 picture + 26 px bar + 4 px margin) fill it exactly, with equal margins on all sides and between the tiles:

```
tile height     th = (H − 2·4) / 4
picture width      = (th − 26 − 2·4) · 16/9
tile width      tw = picture width + 2·4
area width         = 4·tw + 2·4
right column       = window width − area width     (limited to 384…560 px)
```

At 1600×900 and 1920×1080 the right column is about 384–388 px. When the window is narrower or wider than the limit allows, the grid is centered in the area. The 2×2 and 3×3 views use the same area (grid centered).

Deviations from the mockup (deliberate):

| Mockup | Program | Reason |
|---|---|---|
| Fixed size 1920×1080 | Flexible layout, minimum 1280×720 | The program must work on other monitors and with DPI scaling |
| Control panel as an 86 px bar across the full width under the grid and inspector; inspector 500 px | Control panel **in the right column under the inspector**; the right column width follows from the video area proportions (see above) | Owner's decision: the video area is to be shaped exactly for 16 × 16:9 tiles with equal margins |
| Custom title bar | Native Windows title bar (dark through `DWMWA_USE_IMMERSIVE_DARK_MODE`) | A frameless window loses snapping, shadow and multi-monitor handling |
| No menu | **☰** button in the header: New list, Load, Save, Save as, Recent, Settings, Diagnostics, About | The mockup has no room for the F8 features and settings |
| "NVENC 12/∞" | "HW ENC n" | See 3.3 |
| Open Sans font from Google Fonts | Open Sans bundled in the resources (OFL license), fallback: Segoe UI | The program must not depend on the network |
| "Selection" group: SELECT ALL + ADD SOURCE; "Channel list" group: UP, DOWN, LOAD, SAVE | Four groups: **Selected channels** (transport), **Selection** (SELECT ALL / SELECT NONE / INVERT), **Active channel** (MOVE UP / MOVE DOWN), **Channel list** (ADD SOURCE / LOAD / SAVE) | Owner's decision: adding a source is not a selection, and moving applies to one channel, not the list |
| Mixed PL/EN labels | One language at a time: **English** by default, PL, DE, ES, IT, FR selectable (☰ → Language) | Owner's decision; see 5.8 |
| "List" view not designed | Table: no., name, state, source, format, time, size, VU horizontal, buttons | — |

Colors, dimensions and typography — exactly from the mockup's `:root` block and CSS rules (a single source of truth: `src/app/Theme.h`).

### 5.2 Channel tile (`ChannelTile`)

A single widget, the whole thing painted in `paintEvent` (`QPainter`), no child widgets — 16 tiles × a dozen controls would be too expensive to refresh at 15 Hz.

- **Picture always 16:9** — in the tile and in the inspector; the tile size follows from the tighter dimension of the grid, the free space stays as background. A source with other proportions (4:3, 9:16, 2.40:1, 1:1…) is **fitted into the picture in full**, with black bars; nothing is cropped (the mockup used `object-fit: cover` — rejected). The bars are added by `videoconvertscale add-borders=true` with fixed 16:9 preview `caps` with a square pixel, so this works for every input, including anamorphic.
- **State frame** (inside the picture): 3 px red (REC), amber (PAUSE), green (PREVIEW), 2 px grey #3c3c3c (idle/waiting).
- **Active channel** (one; shown in the inspector, moved by MOVE UP/DOWN): a 3 px orange frame **around the whole tile** and an orange label with dark text. The 1 px white line from the mockup was unreadable against the state frame — rejected. Orange is the same accent as the active inspector tab.
- **Selected channels** (any number; the target of the Selected channels buttons): a white, filled 18 px checkbox with a black mark and a lighter strip under the picture.
- **Overlays**: checkbox (top left), format `1080p50` (for proportions other than 16:9: `1024×768p25`), recording time with a state dot (top right; with a scheduled start "START 11:00"), vertical audio meter with 2 bars (right edge), label `NN NAME` (bottom, center), full-screen message (`RECONNECTING`, `NO SIGNAL`, `ERROR`) with the picture dimmed and desaturated.
- **Bar** 26 px: `REC` `II` `STOP` `SPLIT` (highlighted and greyed according to state), source description, `⋮⋮` handle, `✕`.
- **Mouse**: click on the picture = active channel (inspector); click on the checkbox = selection; Ctrl+click = toggle selection; Shift+click = range; double-click on the label = rename; dragging the tile (by the picture or the bar, outside the buttons) = reordering — a semi-transparent copy follows the cursor, an orange line shows the insertion point, dropping outside the grid cancels; double-click on the picture = large preview window (about 80% of the screen: picture, name, state, recording time, REC / PAUSE / STOP / SPLIT buttons, audio meters; closed by Esc or double-click).
- **Keyboard** (active channel): `R` Rec, `P` Pause/Resume, `S` Stop, `X` Split, `Del` remove, left/right arrows = change the active channel, `Space` = select; `Ctrl+A` select all. Since 3.5 the shortcuts can be edited in Settings (actions for selected channels have no default keys), since 3.6 `Ctrl+1`…`Ctrl+5` switch views.

### 5.3 Inspector

The Input / Output / Scheduler tabs apply to **the active channel** (not the selected ones). Sections as in the mockup; under the Input tab, collapsed summaries of Output and Scheduler (click = go to the tab). An orange dot in a section header = the section has values other than the defaults. While recording the Input/Output fields are locked; Scheduler remains editable.

### 5.4 Control panel and status bar

- The group buttons act on **selected** channels; when nothing is selected — inactive. `REC` is lit when at least one selected channel is recording.
- Selection shortcuts: `Ctrl+A` all, `Ctrl+Shift+A` none, `Ctrl+I` invert.
- The `MOVE UP` / `MOVE DOWN` buttons are gone since 2.3 — the order changes only by dragging.
- The `n / 16` counter stands in the title row of the Channel list group. The state legend (REC, PAUSED, PREVIEW, WAITING, ERROR only when > 0) is in the status bar, on the right — together with autosave and messages.
- **Managing selected channels** happens in the Selection row: `ALL`, `NONE`, `INVERT` change the selection, `DUPLICATE` and `REMOVE` act on the selected ones. The buttons of this row are smaller (26 px) than the transport.
  - `REMOVE` always asks for confirmation with multiple channels; a recording channel is first stopped and finalized, and only then removed.
  - `DUPLICATE` inserts a copy (with the Input and Output settings) right after the original, up to the limit of 16.
  - The same is in the context menu on the tile: on a selected tile it acts on all selected ones, on an unselected one — on that single channel.
  - Shortcuts: `Shift+Del` remove selected, `Ctrl+D` duplicate selected, `Del` remove the active channel, `R` / `S` Rec / Stop of the active channel.
  - Copying recording settings to many channels: the "Apply to selected channels" button in the Output tab (copies the active channel's Output to the selected ones).
- Stop for selected channels asks for confirmation when it stops at least 2 recordings.
- The buttons in a row divide the column width equally (not narrower than the text).
- Layout cost: at a height of 900 px about 150 px remain for the inspector tab content, which is why it is scrollable; at 1080 px — about 330 px.
- Status bar: time of the last autosave, the last two events from the log, a contextual message on the right.

### 5.5 Session and channel lists

- **Session** = the name of the current set of recordings. It goes into file and folder names through the `{session}` token and is the list file name. "New session" means a not-yet-saved list.
- **Channel list** = the file `<session>.isorec.json` (ch. 8 of `instrukcja.md`): all channels with the Input, Output and Scheduler settings, order, session name, target folders. It contains no passwords.
- **Interface** (the version with lists — see ch. 6):
  - the session name in the header is editable (click → text field); an asterisk by the name = unsaved changes;
  - the **Channel list** group: `LOAD` (file selection dialog), `SAVE` (save to the current file; for a new session it asks for a location);
  - the ☰ menu: New list, Load list…, Save list, Save as…, Recent (last 8 files);
  - autosave to `%LOCALAPPDATA%\IsoRecorder\autosave.json` and a restore offer after a crash;
  - at start the program opens the most recently used list (an option in the settings).
- Loading a list while recordings are running requires confirmation and first finalizes them.
- State after 1.2: implemented as above. File schema: `isorec.list`, version 1 — `session`, `channels[]` with `name`, `selected`, `input` (test generator: pattern, format, audio), `output` (`dir`, `nameTemplate`, `container`, `video`, `audio`, `autoSplit`), `live` (`type`, `ndiName`, `srtAddress`, `bitrateKbps`). The autosave is deleted on a clean exit, so its presence at start means a crash. The "open last list" option is in the ☰ menu (there is no separate settings window yet). The schedule will be added to the file together with the Scheduler.

### 5.6 Recording to several disks

- **The target folder is a channel setting** (Output tab), with one default folder for the session. Channels can therefore be spread over any number of disks — with 16 channels this is usually a necessity.
- The program groups channels by volume and computes for each separately: free space, the sum of the channels' bitrates, time to fill.
- **Header**: the "Disk" cell shows the volume with the **shortest** time to fill and the number of volumes in use ("DISK D: · 3 DISKS"); the tooltip lists them all, a click opens the **Disks** window (also ☰ → Disks…). The mockup assumed one disk.
- **Disks window**: for each volume the free space, the number of channels (and how many are recording), the required stream, the time to fill, the result of the last write test and test buttons.
- The time to fill is computed from the set bitrates of the recording channels; when nobody is recording — from the bitrates of all channels on the volume ("if they were all recording").
- Thresholds: a warning below 30 min or 10% of free space (the time in the header turns amber), a controlled Stop with file finalization below 1 GB.
- Warnings and the controlled Stop on low space work **per volume** — only channels on the disk that is running out are stopped.
- Spare folder (a channel option): when the primary volume reaches the critical threshold or disappears, the next part (split) goes to the spare folder instead of ending the recording.
- A warning when choosing a folder: FAT32 (4 GB limit), network or USB disk, the same disk as the system.

### 5.7 Write speed test

Needed — with many channels it is the disk, not the processor, that most often drops frames, and this only shows after a dozen or so minutes.

- **Where**: the Disks window (click on the Disk cell in the header or ☰ → Disks…), the "Test 10 s" and "Test 60 s" buttons at each volume; from the command line `IsoRecorder.exe --disk-test <folder> [seconds]`.
- **How**: writing a temporary file in the target folder for 10 s (quick mode) or 60 s (full mode), without the system cache (`FILE_FLAG_NO_BUFFERING | FILE_FLAG_WRITE_THROUGH`), in 1 MB blocks, with as many parallel streams as there are channels assigned to the volume. The file is deleted after the test. The test requires free space (max. 8 GB) and does not start while recording to that volume.
- State after 0.6: implemented as below; the result is remembered until the program closes (saving results between runs will come with the lists).
- **Result**: average MB/s, **worst second** (more important than the average — SSDs with a cache slow down after it fills, which only the full mode detects), the longest single write in ms.
- **Verdict**: comparing the worst second with the sum of the channels' bitrates on the volume: green ≥ 3×, yellow 1.5–3×, red < 1.5×. The result is stored with the volume with a date and shown in the disk list.
- **While recording** the measure is the fill level of the queues before the muxer (ch. 12.30 of `instrukcja.md`): > 50% for 5 s = a "disk too slow" warning on the tile and in the header.

### 5.8 Languages

- The interface always appears in one language. The default is English; additional: Polish, German, Spanish, Italian, French.
- Selection: ☰ → Language; remembered in the user settings; the change works immediately, without a restart and without interrupting channels (the window is rebuilt, the pipelines stay).
- The translation key is the English text (`T("...")`, the table in `src/core/Lang.cpp`); no translation = English text. Every new interface string must get a row in all five languages.
- Industry terms and proper names are not translated: REC, PAUSE, STOP, SPLIT, Input, Output, Scheduler, Timecode, Autosave, CPU, GPU, Drop, protocol and device names.
- Buttons have a width matched to the text; the layout must fit at 1600 px width in the longest language (German, French).
- The `--check-env` report and the technical log are English only.

### 5.9 Live output (added after the owner's remarks, version 1.1)

In `instrukcja.md` the word "passthrough" means recording the stream without re-encoding. Here it is something else: a channel is to record to a file and go out simultaneously.

- A per-channel setting in the Output tab, the **Live output** section: Off / NDI / SRT. It works independently of recording (also in preview alone); pause and split do not affect it.
- **NDI**: `tee → errorignore → queue (leaky) → videoconvert → UYVY → ndisinkcombiner → ndisink`, audio F32LE to `ndisinkcombiner`. Requires the NDI environment on the computer (NDI Tools / Runtime).
- **SRT**: a separate H.264 encoder (the choice as for recording) + AAC 128 kb/s → `mpegtsmux` → `srtsink` (`wait-for-connection=false`). A bare port = listener mode, `host:port` = caller. A separate encoder costs a second encoder session per channel, but the stream has its own bitrate and does not depend on the recording's pause or split.
- Since version 1.3 the output branch is a separate bin attached to the running pipeline (`Channel::attachLive` / `detachLive`), like the recording branch: state → `tee` pad request → link; detach: unlink → release pads → `NULL` → remove. Thanks to this the output can be changed while recording and paused. `errorignore` at the input of the branch isolates a failure during operation, and an error with the source inside the bin (recognised by the ancestor, with the attachment number) turns off only the output: the source, preview and recording keep running, the user gets a message.
- Overhead measured on the development machine (8 × 720p25 recorded through Quick Sync, 6 logical cores): recording alone 2.2 cores and 537 MB; with NDI on every channel 2.9 cores and 632 MB (without a connected receiver); with SRT 6 Mb/s 2.5 cores and 825 MB. SRT takes a second encoder session per channel — relevant with the NVENC session limit.
- **Virtual camera**: Windows 10 has no system API (MFCreateVirtualCamera is from Windows 11). For now: NDI output + "Webcam" from NDI Tools. A possible next step: writing frames into the shared memory of the OBS virtual camera (one device, picture only, requires OBS installed).
- To be done later: SRT with a password and `streamid`, RTMP, retrying the connection in caller mode.

---

### 5.10 Remote control (version 3.5)

OSC (UDP), MIDI and the Bitfocus Companion module control the same commands as the window buttons: REC / STOP / PAUSE / SPLIT / SELECT
of a channel, the same commands for selected channels, selection (all / none / invert) and view (2×2, 3×3, 4×4, 2+8, list).

Since 3.6 the grid has the **2+8** view: two large tiles (each spanning two columns) and below them small ones four per row
(`ChannelGrid::TwoPlusEight`). Dragging computes the insertion point from the tile rectangles (`m_cells`), so it works
the same in all layouts.
Feedback: channel states, counters, view. OSC paths, MIDI note map, Companion actions / feedbacks / variables / presets:
`docs/Remote-Control.md`. Settings: Settings → Remote control; disabled by default.

## 6. Version plan

Every version: a working program, commit, tag, push. The criterion = what can be checked on the development machine.

| Version | Scope | Criterion |
|---|---|---|
| **0.1** | Repo, CMake, `--check-env`, window per the mockup (header, grid, inspector, panel, status bar), painted tile, `testsrc` channels with preview and VU, add/remove/select/active channel, 2×2/3×3/4×4 views | **released** |
| **0.2** | Languages (EN default + PL, DE, ES, IT, FR), new control panel layout, SELECT NONE and INVERT, self-contained package `dist\` | **released** |
| **0.3** | Picture always 16:9 (other proportions fitted with bars), clear marking of the active and selected channels, test generator format selection | **released** |
| **0.4** | Control panel moved under the inspector; video area with proportions computed for a 4×4 grid of 16:9 tiles with equal margins | **released** |
| **0.5** | Recording: Rec/Stop → MKV (H.264 + AAC), encoder with a trial, name template, folder per channel, Output tab, finalization with a timeout, closing waits for the files; DUPLICATE and REMOVE for selected channels, context menu, legend in the status bar | **released** — `tests\rec_test.ps1` |
| **0.6** | Manual and automatic split (time/size), part numbering, JSON description file, MPEG‑TS; volume monitoring, Disks window and write speed test (5.6, 5.7) | **released** — `tests\rec_test.ps1 -SplitEvery/-AutoSplit/-Container` |
| **0.7** | Changing the channel order by dragging the tile (insertion marker, cancel outside the grid) | **released** — `--drag-test A B` |
| **0.8** | Large channel preview after double-clicking the picture: a window of about 80% of the screen, name, state, recording time, audio meters; 1280×720 preview while it is open | **released** — `--shot-big K file.png` |
| **0.9** | REC / PAUSE / STOP / SPLIT buttons in the large preview window | **released** — `--shot-big K file.png --big-rec` |
| **1.0** | Pause per 3.1: PAUSE/resume in the same file, shared time offset of picture and sound, pause list in the description file, shortcut `P` | **released** — `tests\rec_test.ps1 -PauseAt/-PauseFor/-PauseCount` |
| **1.1** | Channel live output in parallel with recording: NDI and SRT (5.9) | **released** — `tests\live_test.ps1 -Type srt/ndi` |
| **1.2** | Session and lists (5.5): save/load, editable session name, autosave and crash recovery, recent files, opening the last list | **released** — `tests\list_test.ps1` |
| **1.3** | Live output switchable while recording (branch attached on the fly) | **released** — `tests\rec_test.ps1 -LiveCycle`, `tests\live_test.ps1 -EnableAfter` |
| **1.4** | Group operations with a shared `T` (shared start, pause and stop moment of many channels) | **released** — `tests\sync_test.ps1`: 16 × testsrc starts, pauses and ends within ±1 frame |
| **1.5** | Local inputs: Screen grab (`d3d11screencapturesrc`), camera (`mfvideosrc`), WASAPI audio (device, loopback); selection in the Input tab; Stop waiting for delayed sources | **released** — `tests\rec_test.ps1 -Source screen -Audio loopback`; camera not verified on hardware |
| **1.6** | SRT and RTSP inputs through `fallbacksrc`: signal loss does not interrupt recording (last frame → black picture), automatic reconnection, RECONNECTING on the tile | **released** — `tests\net_test.ps1 -Type srt/rtsp` |
| **1.7** | Fixes: channel start and stop timeout (a source that does not respond does not hang the program), emergency start with Shift, removal of the processor usage regression from 1.6 | **released** |
| **1.8** | Channel list view; inspector drop-downs sized to the column width, labels not truncated, correct arrow | **released** |
| **1.9** | List view: larger thumbnails (rows fitted to the height, 16 without scrolling), "select all" and group buttons in the header | **released** |
| **2.0** | Selectable reaction to signal loss (continue / pause / new part), window capture, camera modes, input volume; automatic source restart with resuming recording; event log; row dragging in the list view; README; **first GitHub Release** | **released** — `tests\net_test.ps1 -Loss`, `tests\rec_test.ps1 -Source window` |
| **2.1** | Maximized start, README in English, package without GPL plugins | **released** |
| **2.2** | Settings window (default recording parameters, monitoring card, folder template), channel monitoring on a separate sound card, split to a new folder, test clocks (digital, analog), log options, delete confirmation, template variable tooltip | **released** — `tests\rec_test.ps1 -SplitFolderEvery / -Pattern` |
| **2.3** | Removal of MOVE UP / MOVE DOWN — order by dragging only | **released** |
| **2.4** | "Split to folder" in the transport button row; Recordings button (recording folders) in the top bar | **released** |
| **2.5** | NDI input (type "NDI", list of network sources, loss and reconnection as with SRT/RTSP) | **released** — `tests\net_test.ps1 -Type ndi` |
| **2.6** | Asking for the channel name by source (with "Do not ask again" and a setting in Settings), correct process shutdown after recording from remote NDI, "connected to the source" message, NDI\|HX verified | **released** |
| **2.7** | Input type "None (input off)" — a channel without a signal and without a pipeline | **released** |
| **2.8** | Scheduler: recording windows (weekly and one-off) with file splitting, start to the second, late start, resilience to sleep and clock changes, sleep blocking; live output "as in the recording schedule" or "all the time" | **released** — `tests\sched_test.ps1` |
| **2.9** | Recording without re-encoding ("stream copy") for SRT/RTSP as an encoder option, with a description in Settings: file consistent with the stream, start / split / resume on a source key frame, loss closes the file and recording starts over | **released** — `tests\copy_test.ps1` |
| **3.0** | Fixes: "Reconnect source" button, list sorting by columns, channel frame rate and camera modes with frame rate, window buttons in the interface language | **released** |
| **3.1** | Codecs H.265, AV1 and ProRes 422; MP4 and MOV containers; DeckLink input (not verified on hardware); program icon. DNxHR does not come in — no GStreamer container accepts it | **released** — `tests\codec_test.ps1` |
| **3.2** | Second recording location: spare folder (switching on low space, without losing frames) and dual recording (failure of the second folder does not interrupt recording) | **released** — `tests\dir2_test.ps1` |
| **3.3** | WebRTC (WHEP) input, recording recovery after a crash (MKV repair), Inno Setup installer next to the portable version | **released** — `tests\recovery_test.ps1`, `tests\net_test.ps1 -Type whep` |
| **3.4** | Growing files (MP4 / MOV readable while recording) | **released** |
| **3.5** | Remote control: OSC, MIDI (with learning), Companion module; editable keyboard shortcuts | **released** |
| **3.6** | 2+8 view, fix for SRT input with live output, default view shortcuts | **released** |
| **3.7** | Fixes: DeckLink input selection on multi-input cards, Visual C++ libraries in the package | **released** |
| **3.8** | Fractional frame rates, 3840×2160, GPU scaling | `testsormats_test.ps1` |
| **3.9** | Timecode and markers (EDL, XML) | `tests\markers_test.ps1` |
| **4.0** | Fix: input selection on DeckLink cards with several inputs (issue #1); not verified on a card | `tests\decklink_test.ps1` |
| **4.1** | Timecode from LTC on the audio input (issue #3): one `LtcReader` (libltc) on the system clock; on REC the channel converts the last frame to the start instant (channel frame rate, drop-frame, `ltcOffset` correction), then counts the file's frames; after a pause `ltcAtResume` in `.json`; without LTC the computer clock. This is not genlock | `tests\ltc_test.ps1` |
| **4.2** | DeckLink input: picture mode, connection, pixel format and card audio selectable on the Input tab (auto = the card detects the signal); signal state (size, frame rate, pixel format) refreshed every second. Field names checked against the plugin enumerations. Not verified on hardware | `tests\decklink_test.ps1` |

**Owner's decisions of 2026-11-11 (they change the earlier chapters):** (1) the word "passthrough" is understood by the owner as passing the signal on — that is what the live output does (5.9). Recording the stream **without re-encoding** first dropped out of the plan, and came back the same day as an **encoder option** ("No re-encoding (stream copy)", stage 2.9), provided there is a clear description of what the user gets and what they lose — the description is in the Settings window; (2) virtual camera output will not be done (NDI + NDI Webcam is enough); (3) the RTSP password stays in the address; (4) SRT input already exists (1.6), NDI input and the scheduler are still needed — hence the order 2.2 and 2.3.

Every round of fixes after the owner's remarks gets its own number, so the items below the current version shift by one. The version numbers from which the announced features will be available are in one place in the code: `Roadmap` in `src/core/Lang.h`.

---

## 7. Repository structure (correction of 5.1)

```
iso-recorder/
├─ CMakeLists.txt, CMakePresets.json
├─ instrukcja.md, instrukcja_koncowa.md, rozmowa.md, CHANGELOG.md
├─ mockup/, media/, interfejs.png        # interface reference
├─ src/
│  ├─ main.cpp
│  ├─ app/      Theme.h, MainWindow, HeaderBar, ChannelGrid, ChannelTile, Inspector, ControlPanel
│  ├─ core/     Channel, ChannelManager, EnvCheck, Lang   (+ Scheduler, SystemHealth later)
│  ├─ media/    PipelineBuilder, InputFactory, PreviewSink, GstBusBridge   (+ RecordBin, EncoderFactory with recording)
│  └─ util/     GstPtr.h, FileNameTemplate
├─ resources/   fonts, icons, app.manifest, app.rc
├─ tests/       (with recording: tests with ffprobe)
├─ scripts/     build.ps1, run.ps1
└─ installer/   (the last plan version)
```

---

## 8. Open questions for the project owner

1. Target recording hardware (GPU, HDMI cards) — this determines whether 3.1 (DeckLink) and the 16-channel profile can be confirmed at all.
2. ~~Whether WHIP as a server in the application is required~~ — settled 2026-11-14: WHIP will not be done, WHEP stays next to SRT/RTSP.
