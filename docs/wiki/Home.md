# Remote Engine - Technical Wiki

> **A headless streaming engine.** Remote Engine is a fork of [Moonlight Web](https://github.com/linckosz/moonlight-web) that keeps only upstream's **native capture and encode engine** and runs it as a pipe-only child process of the Remote desktop app. It captures and encodes the machine it runs on and exchanges length-prefixed records over stdin and stdout.

This wiki is the technical documentation of the fork, trimmed from upstream's wiki. Chapters that only described the web server, the browser frontend, guests, installers and infrastructure were removed with the code they described. The numbering of the remaining chapters is upstream's, so older links keep their meaning.

## How to read this wiki

- **New contributor?** Read the [commands](../commands.md) and the [settings line, commands and records](../architecture.md), then [Architecture](02-Architecture.md), then [Build, CI & Testing](11-Build-CI-Testing.md) before opening a pull request.
- **Integrating the engine?** The exit codes and the codec probe are in [Commands](../commands.md). The settings line, native touch, monitor switching and the statistics record are in [Architecture](../architecture.md).
- **Tracking upstream?** See [Fork and license](../fork.md#taking-changes-from-upstream).

## Table of contents

| # | Chapter | What it covers |
|---|---------|----------------|
| 2 | [Architecture](02-Architecture.md) | The engine in its parent process, repository layout, what was removed from upstream |
| 5 | [Streaming & Transports](05-Streaming-and-Transports.md) | Video, audio and input path of the pipe-only engine, HDR, session lifecycle |
| 11 | [Build, CI & Testing](11-Build-CI-Testing.md) | CMake build, the Headless engine and Security workflows, tests |
| 13 | [Roadmap & Constraints](13-Roadmap-and-Constraints.md) | Constraints and open leads of the fork |
| 14 | [Conclusion](14-Conclusion.md) | Summary and pointers |
| 15 | [Client Presentation Benchmarks](15-Client-Presentation-Benchmarks.md) | Upstream's browser presentation measurements (reference only) |
| 16 | [Auto Bitrate Benchmarks](16-Auto-Bitrate-Benchmarks.md) | Picture quality and latency against bitrate: NVENC and AMF, ten resolution and frame rate combinations |
| 17 | [Learned Auto Ceiling](17-Learned-Auto-Ceiling.md) | Upstream's learned Auto ceiling (reference only) |

Removed chapters (upstream numbers): 1 Overview, 3 Backend, 4 Frontend, 6 Security, 7 Settings Reference, 8 REST API, 9 Installers & Packaging, 10 Infrastructure Stack, 12 Agentic Coding, 18 Command Line. They are available in upstream.

## Project at a glance

| | |
|---|---|
| **License** | GPL-3.0 (Copyright 2026 Bruno Martin), see [COPYRIGHT](../../COPYRIGHT) |
| **Executable** | `remote-engine.exe`, driven over stdin and stdout |
| **Build** | CMake, Visual Studio 2022 and the Windows SDK, root `backend/` |
| **Built parts** | `backend/headless` (process and tests), `backend/native-host` (capture, encode, audio, input) |
| **Upstream** | [linckosz/moonlight-web](https://github.com/linckosz/moonlight-web), remote `upstream` |

## Conventions used throughout

- File references are repo-relative, e.g. `backend/headless/main.cpp`.
- "Host" is the machine being streamed. "Controller" is the Remote desktop app that owns the pipes.
- Code comments in the repo are always English; commit messages follow [Conventional Commits](https://www.conventionalcommits.org/).
