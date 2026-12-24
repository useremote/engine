<p align="center"><img src="docs/assets/useremote-wordmark.svg" alt="useremote" width="320"></p>

<p align="center">
  <a href="https://github.com/useremote/engine/commits/main"><img alt="Last commit" src="https://img.shields.io/github/last-commit/useremote/engine/main?label=last%20commit&style=flat-square"></a>
  <a href="https://github.com/useremote/engine/actions/workflows/ci.yml"><img alt="Build" src="https://img.shields.io/github/actions/workflow/status/useremote/engine/ci.yml?branch=main&label=build&style=flat-square"></a>
  <a href="https://github.com/useremote/engine/actions/workflows/security.yml"><img alt="Security" src="https://img.shields.io/github/actions/workflow/status/useremote/engine/security.yml?branch=main&label=security&style=flat-square"></a>
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-97CA00?style=flat-square"></a>
</p>

<p align="center"><b>Remote Engine</b> captures a Windows PC's screen and sound and streams them for Remote Connect.</p>

<p align="center">It comes with <a href="https://github.com/useremote/connect">Remote Connect</a>, so there is nothing to download here.<br>It is a modified version of <a href="https://github.com/linckosz/moonlight-web">Moonlight Web</a> by Bruno Martin.</p>

---

## What it does

- Captures a display and encodes it on the graphics card, in H.264, HEVC or AV1.
- Streams the PC's sound, or the sound of one app.
- Passes on keyboard, mouse and touch, as far as Remote Connect allows.
- Switches displays and changes quality while it streams.
- Reports which video encoders the PC has.
- Opens no network port. It only talks to the app that started it.

## Get started

Remote Connect starts the engine by itself. To build it, you need Windows, Git, CMake and Visual Studio 2022 with the C++ workload:

```sh
git clone https://github.com/useremote/engine.git
cd engine
git submodule update --init backend/native-host/third_party/openh264 backend/native-host/third_party/opus
cmake -S backend -B build -A x64
cmake --build build --config Release
```

## Commands

```sh
remote-engine probe      # show which video encoders this PC has
remote-engine view       # stream only
remote-engine user       # stream and accept input
remote-engine elevated   # also accept input in administrator windows
remote-engine full       # allow everything
```

Only `probe` is useful in a terminal. All commands are in [docs/commands.md](docs/commands.md).

## The three parts

| Part | What it does |
| --- | --- |
| [Remote Connect](https://github.com/useremote/connect) | Goes on each Windows PC you want to control |
| [Remote Server](https://github.com/useremote/server) | Runs your dashboard on one computer that stays on |
| [Remote Engine](https://github.com/useremote/engine) | Captures and streams the screen, included in Remote Connect |

## Documentation

- [Commands](docs/commands.md): run it and read its answers
- [Architecture](docs/architecture.md): how it works
- [Security](docs/security.md): what it protects and what it doesn't
- [Development](docs/development.md): build and test
- [Fork and license](docs/fork.md): what changed from Moonlight Web

## License

Copyright (c) 2026 Bruno Martin &lt;brunoocto@gmail.com&gt;. Remote Engine is a version of [Moonlight Web](https://github.com/linckosz/moonlight-web) modified since December 2026, under [GPL-3.0](LICENSE) or later. If you share it, keep the [copyright notice](COPYRIGHT) and credit Bruno Martin. Third-party parts are listed in [COPYRIGHT](COPYRIGHT) and the [native library notices](backend/native-host/LICENSE.md).
