<p align="center"><img src="docs/assets/useremote-wordmark.svg" alt="useremote" width="320"></p>

<p align="center">
  <a href="https://github.com/useremote/remote-engine/actions/workflows/ci.yml"><img alt="Headless engine workflow" src="https://img.shields.io/github/actions/workflow/status/useremote/remote-engine/ci.yml?branch=main&label=build&style=flat-square"></a>
  <a href="https://github.com/useremote/remote-engine/actions/workflows/security.yml"><img alt="Security workflow" src="https://img.shields.io/github/actions/workflow/status/useremote/remote-engine/security.yml?branch=main&label=security%20scans&style=flat-square"></a>
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/github/license/useremote/remote-engine?style=flat-square"></a>
  <a href="https://github.com/useremote/remote-engine/commits/main"><img alt="Last commit" src="https://img.shields.io/github/last-commit/useremote/remote-engine/main?style=flat-square"></a>
  <img alt="Language: C++" src="https://img.shields.io/badge/language-C%2B%2B-00599C?style=flat-square">
  <img alt="Platform: Windows" src="https://img.shields.io/badge/platform-Windows-0078D4?style=flat-square">
  <a href="https://github.com/linckosz/moonlight-web"><img alt="Fork of moonlight-web" src="https://img.shields.io/badge/fork%20of-moonlight--web-8957E5?style=flat-square"></a>
</p>

<p align="center">
  <em><b>Remote Engine</b> is the <b>headless streaming engine</b> of <a href="https://github.com/useremote/remote">Remote</a>: a pipe-only child process that captures and encodes this machine and speaks a small text and binary protocol over <b>stdin and stdout</b>.</em>
</p>

<p align="center">
  <b>English</b> &middot; <a href="README.ja.md">Japanese</a>
</p>

---

## What it does

Remote Engine is a **headless fork** of [Moonlight Web](https://github.com/linckosz/moonlight-web) by Bruno Martin (upstream branch `main`). It keeps upstream's **native engine**, which captures the desktop on the GPU, hands the surface straight to the GPU encoder and encodes Opus audio, and drops everything around it. The only executable built is `remote-engine.exe`, a **child process of the Remote desktop app**. It has no listener, no web assets, no account database, no guest links and no tray. **Remote owns sign-in, pairing and authorization**; the engine trusts whoever holds its pipes.

What the fork removed from upstream: the web frontend and its server, the REST API, the PIN and guest accounts, session sharing, the installers and Docker images, the tray, the translations, the LAN HTTP and TV pages, and the pairing of external GameStream hosts (Sunshine, Wolf, MultiSeat). Upstream's protocol libraries and configuration sources remain in the tree so that upstream changes can still be merged; they are not built. See the [upstream sync workflow](https://github.com/useremote/remote/blob/main/.github/workflows/sync-upstream.yml).

What the fork added:

- A **headless process contract**: three access scopes, a 25-field settings line with two optional fields, fixed exit codes and a typed binary output stream ([Process contract](#process-contract)).
- A **codec probe** (`probe`) that reports what this machine can encode, so the desktop can choose a codec automatically.
- An **encoder GPU choice**: on a machine with several GPUs, the owner can name the GPU that encodes, backported from upstream 868e2893 ([Encoder GPU choice](#encoder-gpu-choice)).
- **Monitor switching** inside a running session, with fallback to the previous display when the new one fails.
- **Native touch**, one finger per line, backported from upstream (credited to moonlight-web pull request #70).
- **Capture and encode statistics** on request, as type 5 records ([Stream statistics](#stream-statistics-version-1)).
- A **CI** pipeline on Windows with CodeQL and gitleaks scans and Dependabot updates.

## How it works

1. **Remote starts the engine** as a child process with one argument, the access scope: `full`, `user`, `view` or `probe`.
2. **Remote writes one settings line** to stdin: size, frame rate, bitrate, audio, display, codec and the encoder tuning.
3. **The engine captures, encodes and writes records** to stdout: video keyframes and deltas, Opus audio, the selected display and statistics.
4. **Remote relays the records** over its own authenticated connection to the viewer, and writes input and control lines back to stdin.

**The native engine** hands the captured GPU surface straight to the GPU encoder: `capture -> encode (zero-copy) -> stdout`. No loopback hop, RTSP, RTP or FEC. Video and Opus audio leave the process as length-prefixed records; transport, encryption and WebRTC belong to the desktop app.

Upstream's pipeline notes still apply to the engine: an Intel GPU takes a D3D12 chain, NVIDIA and AMD keep their D3D11 path, and the video pipeline is chosen by the pipeline field of the settings line. Design notes are in [docs/design](docs/design/) and the measurements in [docs/bench-native-host.md](docs/bench-native-host.md).

## Architecture

```
  REMOTE DESKTOP APP                              REMOTE ENGINE (remote-engine.exe)
 +-------------------------------+   stdin      +--------------------------------------+
 | sign-in, pairing, access      | -----------> | settings line, then input commands,  |
 | control, transport to viewer  |              | "display <id>", "stats", "adapt ..." |
 |                               |   stdout     |                                      |
 |                               | <----------- | native host:                         |
 +-------------------------------+  records     |   capture  DXGI, WGC, KMS, PipeWire, |
                                                |            ScreenCaptureKit          |
                                                |   encode   NVENC, AMF, QSV, VA-API,  |
                                                |            VideoToolbox, OpenH264    |
                                                |   audio    WASAPI, PipeWire -> Opus  |
                                                +--------------------------------------+
```

The build has two parts, [backend/headless](backend/headless/) (the `remote-engine` executable and its tests) and [backend/native-host](backend/native-host/) (capture, encode, audio and input). The Windows build is the one exercised by CI. See [docs/wiki/02-Architecture.md](docs/wiki/02-Architecture.md).

## Build

With Visual Studio 2022 C++ Build Tools, the Windows SDK and CMake, run

```sh
git submodule update --init backend/native-host/third_party/openh264 backend/native-host/third_party/opus
cmake -S backend -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --prefix out --config Release
```

Set `REMOTE_ENGINE` on the desktop to the absolute path of `out/bin/remote-engine.exe`. NASM is optional for OpenH264 acceleration (`REMOTE_ENGINE_NASM`). See [CONTRIBUTING.md](CONTRIBUTING.md) and [docs/wiki/11-Build-CI-Testing.md](docs/wiki/11-Build-CI-Testing.md).

## Process contract

The only argument, argv[1], must be exactly `full`, `user`, `view` or `probe`, otherwise the process exits 1.

| Scope | Meaning |
| --- | --- |
| `full` | Streams and accepts every input, including elevated input. |
| `user` | Streams and accepts input without elevated input. |
| `view` | Streams only. Every input event is rejected, native touch included. |
| `probe` | Captures nothing and reports the encoders, see [Codec probe](#codec-probe). |

### Settings line

The host writes one line of 25 space-separated fields: width, height, fps, kbps, audio, composite cursor, display ID, codec (`h264`, `hevc` or `av1`), HDR, 4:4:4, host mute, audio source, fit box, allow upscale, follow shape, intra refresh, governor floor percent, video pipeline (0, 11 or 12), GPU, NVENC preset, VPL usage, VBV frames, DPB frames, VPL window and minimum NVENC QP. Two optional fields may follow: the encoder GPU the owner chose, see [Encoder GPU choice](#encoder-gpu-choice). Audio takes `all`, `focused` or `app:filename.exe`. Flags are 0 or 1. The settings line is limited to 1,024 bytes before the newline.

Subsequent lines select a display, tune the running stream, request statistics or send an input command defined in [input.h](backend/headless/input.h). Commands are limited to 64 bytes before the newline. The engine ignores malformed, oversized and incomplete commands. The host can end capture with `stop\n` or by closing stdin.

### Exit codes

| Code | Meaning |
| --- | --- |
| 0 | Normal end, or a successful probe. |
| 1 | Bad argument or bad settings line. |
| 2 | Startup or output failure. A probe on a machine without the native engine also exits 2 after writing a line with no codecs. |
| 3 | The live session ended on its own. The engine writes the reason to stderr. |

### Codec probe

With `probe`, the engine asks the encoder APIs what this machine can encode, captures nothing, writes one JSON line such as `{"codecs":["av1","hevc","h264"],"hardware":true,"yuv444":["hevc","h264"],"hdr":true,"gpus":[{"name":"NVIDIA GeForce RTX 3060","number":1,"codecs":["hevc","h264"]}]}` and exits 0. When the native engine is unavailable here it still writes a line, with no codecs, and exits 2. The host app ignores the report of a failed probe. Codecs are listed best first and only when the encoder every display would use can produce them.

### Encoder GPU choice

Backported from upstream 868e2893 by Bruno Martin, which lets a display card name the GPU that encodes the display. The probe lists every GPU that can encode in `gpus`: its name, its rank `number` among GPUs of the same name in the probe's order (1 when it is the only one), and the codecs it produces. GPUs whose names are longer than 128 bytes are left out.

To choose one, the settings line carries two more fields after the 25th: the GPU name as lowercase hex of its UTF-8 bytes, so that spaces survive the line, or `-` for Auto, then its rank from 1 to 16. A malformed name or rank exits 1. Older lines of 25 fields keep Auto.

The choice is a wish, never a failure: when the named GPU is gone, cannot encode, or produces no codec the client decodes, the Selector keeps its own rule (the display's own GPU, unless it cannot encode) and the session starts. Encoding on a GPU other than the display's costs a copy of every frame between GPUs, which the log states. The bench GPU field (field 19) still wins over it and still fails a session it cannot serve.

### Monitor switching

Send `display <id>` followed by a newline to switch monitors in the same child. All three streaming scopes can select a display. View still rejects every input event. Both the startup field and the command use native `DisplayInfo::id`. Use `-1` for the primary display or a nonnegative decimal ID. On Windows, count attached DXGI outputs from zero across adapters in `EnumAdapters1` then `EnumOutputs` order, skipping software adapters, failed descriptors and detached outputs. Windows Settings numbers and GDI enumeration order can differ. Refresh IDs after topology changes.

The engine validates the target before stopping capture. An unknown ID leaves the stream running. A switch restarts native capture and audio with the original settings, so expect a brief gap and possibly a different frame size. If startup fails, the child tries to reopen the previous display and exits with code 2 if recovery fails. On Windows, switching displays leaves the pointer in place. Relative mouse input stays within the selected display.

### Native touch

Touch is one finger per line, `touch <down|move|up|cancel> <id 0-9> <x 0-10000> <y 0-10000> [pressure 0-1024]`, with x and y in the units of `move`. The native host tracks up to ten contacts and gates each like a click. A host that cannot make a touch screen (macOS, the sign-in screen, a multi-monitor Linux desktop) drops the lines. The `view` scope rejects touch like every other input. This is a backport of moonlight-web native touch (upstream pull request #70).

### Windows window covers

For Control and View Only streams, Windows capture covers protected Remote windows, including the host Settings window, with **Hidden during stream**. The host chooses which windows to protect.

### Output records

Each stdout record starts with a big-endian uint32 payload length, followed by a type byte and the data. The lengths include the type byte. Diagnostics go to stderr. Types 1–3 carry a video keyframe, video delta or Opus audio. Type 4 carries the actual display ID as a big-endian signed 32-bit integer after startup or a switch attempt, including fallback. Type 5 carries requested statistics.

When the request asks for HDR or 4:4:4, type 6 reports the actual encoded color format before the first video frame and whenever it changes. Its single data byte is 0 for SDR 4:2:0, 1 for HDR 4:2:0, or 2 for SDR 4:4:4. The desktop relays the records over its authenticated dashboard connection.

### Live quality tuning

After startup the controller can write exactly `adapt <kbps> <fps> <scale>\n` to change the running stream without restarting the session: `kbps` is the target bitrate (500 to 250000, never above the bitrate the session started with), `fps` is the frame-rate cap (`0` for none, otherwise 5 to 240, never above the starting rate) and `scale` is the picture size as a percentage of the display (25 to 100, Windows only; other platforms ignore it). A malformed or out-of-range line is ignored and the previous values stay. A display switch keeps the last accepted values. Older engines ignore the line.

The controller can write exactly `keyframe\n` when another viewer joins the running stream. The next frame is then a keyframe, also on a still screen. The engine sends no periodic keyframes. It does not limit how often it is asked, so the controller must. Older engines ignore the line.

### Stream statistics (version 1)

After startup the controller can write exactly `stats\n` to stdin in any access scope. Each request returns one **type 5** record containing a UTF-8 JSON object with no newline or terminator. Read records normally while waiting, since media may arrive first. Poll about once per second. Older engines ignore the command, so allow a missing response.

The desktop bridge currently reads the length, prepends the 16-byte stream ID to the payload and forwards it. To consume statistics locally, poll from the controller and handle type 5 before forwarding. The viewer input allowlist in `engine-client` does not need to change. The desktop's existing machine health report and the engine's one-shot codec probe are separate.

All fields are JSON numbers unless marked nullable. Counters are cumulative from native session creation. A display switch that opens a new session resets everything, including recovery that reopens the previous display. An invalid or unchanged selection keeps the session. Treat decreases as a reset. The first window includes startup. Each poll starts a new window, leaving totals, queue depth and any pending input intact.

| Field | Meaning |
| --- | --- |
| `version`, `displayId` | Integer 1 and the actual display ID. |
| `windowMs` | Elapsed steady-clock milliseconds since creation or the previous poll. |
| `captured`, `encoded` | Fresh captures acquired and successful nonempty video encodes, respectively. Encoded frames include repeats and are counted before delivery. |
| `capturedFps`, `encodedFps` | Changes in those totals divided by elapsed seconds, zero for a zero-length window. |
| `captureMissed` | Sum of reported accumulated frames beyond the one acquired, or `null` until available. Counts only Desktop Duplication presents and superseded ScreenCaptureKit or PipeWire buffers. Other routes contribute no observations. |
| `captureDuplicates` | Explicit retakes of the same desktop reported by capture. No pixel comparison. |
| `captureTimeouts` | Acquire calls returning Timeout. A still desktop or a nonblocking poll can produce these without losing a frame. |
| `encodedRepeats` | Encodes without a fresh capture, including retakes, cursor redraws, refinement and idle resends. A subset of `encoded`. |
| `preEncodeDrops` | Pictures skipped by cadence or policy, superseded while held, discarded during queue shutdown or lost in fresh-frame conversion. Includes intentional rate limiting. |
| `cadenceSkips` | Subset of `preEncodeDrops` intentionally skipped by the frame-rate gate. |
| `encoderDrops` | Encode attempts that failed, lost the pipeline or returned no bitstream. |
| `encoderQueueOverflows` | Waiting pictures displaced by a newer picture in pipelined D3D12. Separate from both drop counters above. |
| `encoderQueueDepth` | Jobs waiting at poll time, excluding active work and driver internals. Zero on synchronous paths, zero or one on pipelined D3D12. |
| `encodeSamples` | Count of timed successful encodes in this window, retaining the latest 512. |
| `encodeMsAvg`, `encodeMsP95` | Arithmetic mean and exact nearest-rank 95th percentile of those samples in milliseconds. Both are `null` when empty. Timed from entry to return of the encode call, including its waits, excluding time in the waiting slot and writing stdout. |
| `hostInputToEncodeMs` | Latest completed host-side measurement in this window, or `null`. Measured from acceptance of a decoded stdin input command to completion of the first successful encode with a fresh capture timestamp at or after acceptance. Further inputs coalesce behind the first pending command. |

Input timing cannot establish whether the OS applied the input or the picture reflects it. Transport, client decoding and display presentation are outside this measurement. No input-to-display estimate is reported. Avoid summing timeouts, retakes and repeats as lost frames.

## Documentation

- [docs/wiki](docs/wiki/Home.md): architecture, streaming path, build and CI, roadmap and benchmarks, trimmed from upstream's wiki to what this fork still contains.
- [docs/design](docs/design/): design notes of the native capture and encode work.
- [CONTRIBUTING.md](CONTRIBUTING.md) and [SECURITY.md](SECURITY.md).

## Credits

Remote Engine is based on [Moonlight Web](https://github.com/linckosz/moonlight-web) by **Bruno Martin** ([linckosz](https://github.com/linckosz)), whose native capture and encode engine does the work here. The native touch backport is credited to upstream pull request #70. Third-party components keep their own licenses, listed in the [native library notices](backend/native-host/LICENSE.md).

## License

GNU **GPL-3.0**. Free to use, study, modify, fork and redistribute, provided it stays open-source under the same license and **keeps the copyright notice and credits the original author**.

> Copyright (c) 2026 Bruno Martin &lt;brunoocto@gmail.com&gt;

See [LICENSE](LICENSE) and [COPYRIGHT](COPYRIGHT) for third-party component licenses.
