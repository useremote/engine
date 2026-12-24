# Architecture

How Remote Engine works, and every line and record it exchanges with the app that starts it. How to run it is in [commands.md](commands.md).

## Overview

One engine process is one stream. Remote Connect starts it, writes to its stdin and reads its stdout.

```text
Remote Connect ---- stdin ----> remote-engine.exe   settings line, then commands and input
Remote Connect <--- stdout ---- remote-engine.exe   video, sound, display and statistics records
```

1. Remote Connect starts the engine with an [access level](security.md#access-levels).
2. It writes one [settings line](#settings-line).
3. The engine captures the display, encodes it and writes [records](#output-records).
4. Remote Connect sends the records on over its own connection, and writes [commands](#commands-while-streaming) and input back.

The captured picture stays on the graphics card until it is encoded. Sign-in, pairing, permissions and the network belong to Remote Connect and the dashboard.

## Components

| Component | Path | Role |
| --- | --- | --- |
| Process | `backend/headless/` | `remote-engine.exe`: arguments, settings line, commands and records |
| Native host | `backend/native-host/` | Capture, encoding, sound and input |
| Stream page modules | `backend/headless/*.js`, `stream/`, `util/` there | Upstream's sizing, quality and drawing code for the browser, used by Remote Server |

The native host uses what the PC offers:

| Part | Windows | Other systems, not tested by this fork |
| --- | --- | --- |
| Capture | Desktop Duplication (DXGI), Windows Graphics Capture | KMS, PipeWire, ScreenCaptureKit |
| Video encoding | NVENC, AMF, oneVPL (Intel), OpenH264 in software | VA-API, Vulkan Video, VideoToolbox, OpenH264 in software |
| Sound, encoded as Opus | WASAPI | PipeWire |

With the automatic pipeline, Intel cards use Direct3D 12, and NVIDIA and AMD cards Direct3D 11. The rest of the repository is upstream code that isn't built, see [fork.md](fork.md#what-is-left-out).

## Settings line

The first line on stdin has 25 fields with one space between them, and at most 1,024 bytes. Flags are `0` or `1`. A missing, wrong or extra field ends the engine with exit code `1`.

| # | Field | Values |
| --- | --- | --- |
| 1 | Width | 0 to 8192, `0` for the display's own |
| 2 | Height | 0 to 8192, `0` for the display's own |
| 3 | Frames per second | 0 to 240, `0` for the display's own rate |
| 4 | Bitrate in kbps | 500 to 250000 |
| 5 | Sound | Flag |
| 6 | Draw the pointer in the picture | Flag |
| 7 | Display | A [display number](#displays), or `-1` for the primary display |
| 8 | Codec | `h264`, `hevc` or `av1` |
| 9 | HDR | Flag |
| 10 | Full color (4:4:4) | Flag |
| 11 | Mute this PC's speakers | Flag. Only works with `full` and with sound on |
| 12 | Sound source | `all`, `focused` or `app:<filename.exe>` |
| 13 | Treat width and height as a box to fit | Flag |
| 14 | Allow a picture larger than the display | Flag. Needs field 13 |
| 15 | Follow the display when its shape changes | Flag |
| 16 | Intra refresh | Flag |
| 17 | Lowest bitrate the engine may drop to by itself, percent of field 4 | 1 to 100 |
| 18 | Video pipeline | `0` automatic, `11` Direct3D 11, `12` Direct3D 12 |
| 19 | Encode on this GPU, for benchmarks | -1 to 63, `-1` for automatic |
| 20 | NVENC preset | 0 to 7, `0` for the engine's choice |
| 21 | oneVPL target usage | 0 to 7, `0` for the engine's choice |
| 22 | VBV size in frames | 0 to 16, `0` for the engine's choice |
| 23 | Reference pictures (DPB) | 0 to 16, `0` for the engine's choice |
| 24 | oneVPL bitrate window in frames | 0 to 600, `0` for none |
| 25 | Lowest NVENC QP | -1 to 255, `0` for the engine's choice, `-1` for none |

HDR and 4:4:4 are wishes. When the display or the encoder can't do them, the stream runs without them, and [record 6](#output-records) says what it uses.

### Encoder GPU

Two more fields can follow, to name the graphics card that encodes:

| # | Field | Values |
| --- | --- | --- |
| 26 | Name | The name from the [probe](commands.md#probe), as lowercase hex of its UTF-8 bytes, or `-` for automatic |
| 27 | Number | The number from the probe, 1 to 16 |

This is a wish too. If the card is gone or can't encode what the viewer needs, the engine chooses by itself: the display's own card, unless that one can't encode. Encoding on a card other than the display's costs a copy of every frame, which the log says. Field 19 wins over this choice, and a stream it can't serve fails.

## Commands while streaming

Every line after the settings line is a command of at most 64 bytes. The engine ignores malformed, too long and incomplete commands, and commands it doesn't know.

| Command | What it does |
| --- | --- |
| `display <id>` | Switches to another [display](#displays) |
| `adapt <kbps> <fps> <scale>` | Changes the [quality](#live-quality) |
| `keyframe` | Makes the next frame a keyframe, also on a still screen |
| `stats` | Asks for one [statistics](#statistics) record |
| `stop` | Ends the stream |

The engine sends no periodic keyframes, so Remote Connect asks for one when another viewer joins. The engine doesn't limit how often it is asked.

These commands are input. `view` ignores all of them:

| Command | What it does |
| --- | --- |
| `down <key>`, `up <key>` | Presses or releases a key, by its Windows virtual key code, 8 to 254 |
| `press <button>`, `release <button>` | Presses or releases a mouse button, 1 to 5 |
| `move <x> <y>` | Moves the pointer, 0 to 10000 across and down the display |
| `relative <x> <y>` | Moves the pointer by a distance, -32767 to 32767, within the display |
| `wheel <amount>` | Scrolls, -1200 to 1200 |
| `touch <phase> <id> <x> <y> [pressure]` | Moves one finger, see [Touch](#touch) |
| `attention` | Presses Ctrl+Alt+Del. Only with `elevated` and `full` |

### Displays

A display number counts the displays Windows has attached, from `0`, in the order DXGI lists them: `EnumAdapters1`, then `EnumOutputs`, without software adapters, failed descriptors and detached outputs. It can differ from the number in Windows Settings, and changes when displays are added or removed. `-1` is the primary display.

A switch to an unknown display leaves the stream running. Otherwise the engine restarts capture and sound with the same settings, so expect a short gap and maybe another picture size. The pointer stays where it is, and the last quality change still applies. If the new display can't start, the engine goes back to the previous one, and exits with code `2` if that fails too.

### Live quality

| Value | Range |
| --- | --- |
| `kbps` | 500 to 250000. Never above the bitrate in the settings line |
| `fps` | `0` for no limit, or 5 to 240. Never above the rate in the settings line |
| `scale` | 25 to 100, percent of the starting picture size. Windows only |

A line outside these ranges changes nothing.

### Touch

One line is one finger. The phase is `down`, `move`, `up` or `cancel`, the id 0 to 9, x and y the same as for `move`, and the pressure 0 to 1024, where `0` or nothing means unknown. Up to ten fingers work at once, each checked like a click. A host that can't make a touch screen (macOS, the sign-in screen, Linux with several monitors) drops these lines.

## Output records

Everything on stdout is a record: a 4-byte big-endian length, a type byte, then the data. The length counts the type byte. The data has at most 16 MiB.

| Type | Data |
| --- | --- |
| 1 | A video keyframe |
| 2 | A video frame that builds on the ones before |
| 3 | An Opus sound packet |
| 4 | The display now streaming, as a big-endian signed 32-bit number. Sent after the start and after every `display` command, also when the display stayed the same |
| 5 | [Statistics](#statistics) |
| 6 | The color format, one byte: `0` SDR 4:2:0, `1` HDR 4:2:0, `2` SDR 4:4:4. Sent before the first frame and at every change, only if the settings line asked for HDR or 4:4:4 |

## Statistics

Every `stats` command returns one record of type 5: a JSON object in UTF-8, with no line break at the end. Video and sound records may come first. Ask about once a second. Older engines don't answer.

All values are numbers. Totals count from the start of the current capture and start again after a display switch, so treat a smaller value as a restart. Each request starts a new window, which leaves the totals, the queue and pending input as they are.

| Field | Meaning |
| --- | --- |
| `version` | The format, `1` |
| `displayId` | The display now streaming |
| `windowMs` | Milliseconds since the last request, or since the start |
| `captured`, `encoded` | Total new pictures captured, and frames encoded. Encoded frames include repeats and are counted before delivery |
| `capturedFps`, `encodedFps` | The same per second, in this window |
| `captureMissed` | Total pictures Windows made that the engine never got, or `null` if unknown. Only Desktop Duplication, ScreenCaptureKit and PipeWire report it |
| `captureDuplicates` | Total times capture reported that it took the same desktop again. Pixels aren't compared |
| `captureTimeouts` | Total waits that ended without a new picture. Normal on a still screen |
| `encodedRepeats` | The part of `encoded` made without a new picture: retakes, pointer changes, refinement and idle resends |
| `preEncodeDrops` | Total pictures skipped before encoding: by the frame rate limit or policy, replaced by a newer one, dropped at the end or lost in conversion |
| `cadenceSkips` | The part of `preEncodeDrops` skipped on purpose by the frame rate limit |
| `encoderDrops` | Total encodes that failed, lost the pipeline or gave no data |
| `encoderQueueOverflows` | Total waiting pictures replaced by a newer one, on Direct3D 12. Not part of the two drop totals |
| `encoderQueueDepth` | Pictures waiting now, without the one being encoded: `0` or `1`. Always `0` where encoding is synchronous |
| `encodeSamples` | Successful encodes timed in this window. Only the latest 512 are kept |
| `encodeMsAvg`, `encodeMsP95` | Their average and 95th percentile (nearest rank) in milliseconds, or `null` without samples. From entering the encode call to its return, without the wait in the queue or writing to stdout |
| `hostInputToEncodeMs` | Milliseconds from accepting an input command to the first encoded frame captured after it, or `null`. More input before that frame counts with the first |

Don't add timeouts, duplicates and repeats up as lost frames. `hostInputToEncodeMs` doesn't show whether Windows applied the input or the picture shows it, and leaves out the network, decoding and the viewer's screen.

## More detail

The design notes and measurements behind the native host are upstream's, listed under [From upstream](README.md#from-upstream).
