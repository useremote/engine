[← Home](Home.md) · **Architecture** · [Next: Streaming & Transports →](05-Streaming-and-Transports.md)

---

# 2. Architecture

## 2.1 System diagram

```
  REMOTE DESKTOP APP (controller)                REMOTE ENGINE (remote-engine.exe)
 +--------------------------------+   stdin    +---------------------------------------+
 | sign-in, pairing, authorization| ---------> | view | user | elevated | full | probe |
 | transport to the viewer        |            | settings line, input lines,           |
 |                                |   stdout   | "display <id>", "stats"               |
 |                                | <--------- |                                       |
 +--------------------------------+  records   | native host (backend/native-host)     |
                                               |   capture  DXGI, WGC, KMS, PipeWire,  |
                                               |            ScreenCaptureKit           |
                                               |   encode   NVENC, AMF, QSV, VA-API,   |
                                               |            VideoToolbox, OpenH264     |
                                               |   audio    WASAPI, PipeWire -> Opus   |
                                               +---------------------------------------+
```

The engine has **no listener**. The controller starts it with an access level, writes the settings line and then commands, and reads binary records: keyframes, deltas, Opus packets, the selected display and statistics. The wire format is in [Architecture](../architecture.md#output-records). Authentication, authorization, transport and encryption to the viewer belong to the controller.

## 2.2 What the fork keeps and removes

| Kept | Removed |
|---|---|
| The native host: capture, GPU encode, audio, input injection | The Qt server, HTTP and HTTPS, the REST API |
| `backend/headless`: the pipe-only process, its tests, the retained sizing, preset and bitrate rules (`AutoBitrate.js`, `StreamPreset.js`, `StreamResolution.js`) | The web frontend, translations, the LAN HTTP and TV pages |
| The upstream renderers kept as a UI-independent library (`backend/headless/stream/renderers`) | Guests, PIN, session sharing |
| Upstream protocol libraries and configuration sources, kept in the tree for merges but not built | Installers, Docker images, the tray, the rendezvous and DNS stack, pairing of Sunshine, Wolf and MultiSeat hosts |

Fork additions: the process contract, the codec probe, monitor switching with fallback, native touch (upstream pull request #70), `stats` records, and the Headless engine and Security workflows.

## 2.3 Technology stack

| Layer | Choice |
|---|---|
| Language | C++17 |
| Build | CMake 3.22 or later, `project(RemoteEngine)` with `add_subdirectory(headless)` |
| Encoders | NVENC, AMF, oneVPL (QSV), VA-API, Vulkan Video, VideoToolbox, OpenH264 software fallback |
| Audio | WASAPI loopback, PipeWire, encoded with libopus |
| Dependencies | OpenH264 and Opus as submodules under `backend/native-host/third_party`, vendor SDK headers |

## 2.4 Repository layout

| Path | Content |
|---|---|
| `backend/CMakeLists.txt` | Top level, adds `headless` |
| `backend/headless/` | `main.cpp`, `input.h`, `probe.h`, `session.h`, `stats.h`, tests, retained JavaScript rules |
| `backend/native-host/` | Native capture, encode, audio and input, its tests and third-party headers |
| `backend/src`, `backend/installer`, `backend/libs`, `deploy/`, `scripts/` | Upstream orphans, not built |
| `docs/` | This wiki, design notes, benchmarks, upstream review |
| `.github/workflows/` | `ci.yml` (Headless engine) and `security.yml` (Security) |

## 2.5 Code architecture principles

The native host stays **separable**: it links no GPL dependency such as `moonlight-common-c` and includes no header from the Qt server. See [backend/native-host/LICENSE.md](../../backend/native-host/LICENSE.md). Diagnostics go to stderr so that stdout carries only records.
