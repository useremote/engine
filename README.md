# Remote Engine

Headless desktop capture for Remote, based on [Moonlight Web](https://github.com/linckosz/moonlight-web) by Bruno Martin. See [COPYRIGHT](COPYRIGHT), [LICENSE](LICENSE) and the [native library notices](backend/native-host/LICENSE.md).

The only executable shipped is a child process of the desktop app. It has no listener, web assets, account database, guest links, or tray. Remote owns sign-in, pairing and authorization. The upstream protocol libraries and configuration sources remain in the tree for sync. The Remote target uses the native capture backend directly, without the Qt application or a Sunshine server.

## Build

With Visual Studio 2022 C++ Build Tools, the Windows SDK and CMake, run

```sh
git submodule update --init backend/native-host/third_party/openh264 backend/native-host/third_party/opus
cmake -S backend -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --prefix out --config Release
```

Set REMOTE_ENGINE on the desktop to the absolute path of out/bin/remote-engine.exe. NASM is optional for OpenH264 acceleration.

## Process contract

One trusted argument selects full, user or view. The host writes one line containing width, height, fps, kbps, audio, composite cursor, display ID, codec, HDR, 4:4:4 host mute, audio source, fit box, allow upscale, follow shape, intra refresh, governor floor percent, video pipeline (0, 11 or 12), GPU, NVENC preset, VPL usage, VBV frames, DPB frames, VPL window and minimum NVENC QP. Fields are space-separated. Audio takes all, focused or app:filename.exe. Flags are 0 or 1. Subsequent lines are input commands defined in [input.h](backend/headless/input.h). The viewer cannot set the access argument. Only full allows elevated input. EOF ends the session.

Each stdout record starts with a big-endian uint32 payload length, then one byte (1 keyframe, 2 delta or 3 Opus), then encoded data. Diagnostics go to stderr. The lengths include the type byte. The desktop relays the records over its authenticated dashboard connection.
