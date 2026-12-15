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

The only argument, argv[1], must be exactly full, user, view or probe, otherwise the process exits 1. With probe, the engine asks the encoder APIs what this machine can encode, captures nothing, writes one JSON line such as `{"codecs":["av1","hevc","h264"],"hardware":true,"yuv444":["hevc","h264"],"hdr":true}` and exits 0. When the native engine is unavailable here it still writes a line, with no codecs, and exits 2. The host app ignores the report of a failed probe. Codecs are listed best first and only when the encoder every display would use can produce them. The host writes one line of 25 fields containing width, height, fps, kbps, audio, composite cursor, display ID, codec, HDR, 4:4:4, host mute, audio source, fit box, allow upscale, follow shape, intra refresh, governor floor percent, video pipeline (0, 11 or 12), GPU, NVENC preset, VPL usage, VBV frames, DPB frames, VPL window and minimum NVENC QP. Fields are space-separated. Audio takes all, focused or app:filename.exe. Flags are 0 or 1. Subsequent lines select a display or send an input command defined in [input.h](backend/headless/input.h). Native touch is one finger per line, `touch <down|move|up|cancel> <id 0-9> <x 0-10000> <y 0-10000> [pressure 0-1024]`, with x and y in the units of `move`; the native host tracks up to ten contacts and gates each like a click, and a host that cannot make a touch screen (macOS, the sign-in screen, a multi-monitor Linux desktop) drops the lines. The viewer cannot set the access argument. View rejects touch like every other input. Only full allows elevated input. EOF ends the session. Exit codes: 1 for a bad argument or settings line, 2 for a startup or output failure, 3 when the live session ends on its own.

Send `display <id>` followed by a newline to switch monitors in the same child. All three scopes can select a display. View still rejects every input event. Both the startup field and the command use native `DisplayInfo::id`. Use `-1` for the primary display or a nonnegative decimal ID. On Windows, count attached DXGI outputs from zero across adapters in `EnumAdapters1` then `EnumOutputs` order, skipping software adapters, failed descriptors and detached outputs. Windows Settings numbers and GDI enumeration order can differ. Refresh IDs after topology changes.

The engine validates the target before stopping capture. An unknown ID leaves the stream running. A switch restarts native capture and audio with the original settings, so expect a brief gap and possibly a different frame size. If startup fails, the child tries to reopen the previous display and exits with code 2 if recovery fails.

Each stdout record starts with a big-endian uint32 payload length, then one byte (1 keyframe, 2 delta, 3 Opus or 4 selected display), then encoded data. Diagnostics go to stderr. The lengths include the type byte. Type 4 carries the actual display ID as a big-endian signed 32-bit integer after startup or a switch attempt, including fallback. The desktop relays the records over its authenticated dashboard connection.
