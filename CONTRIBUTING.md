# Contributing to Remote Engine

Thanks for wanting to contribute! This guide covers how to build the engine, run the tests and open a pull request. Remote Engine is a headless fork of [Moonlight Web](https://github.com/linckosz/moonlight-web); the fork builds only `backend/headless` and `backend/native-host` through **CMake**.

---

## 1. Install the toolchain

| Tool | Why | Link |
|---|---|---|
| **Git** | clone and submodules | <https://git-scm.com/downloads> |
| **CMake 3.22 or later** | build system | <https://cmake.org/download/> |
| **Visual Studio 2022** | install the "Desktop development with C++" workload (MSVC v143, Windows SDK) | <https://visualstudio.microsoft.com/downloads/> |
| **NASM** (optional) | OpenH264 acceleration, used when `REMOTE_ENGINE_NASM` is on | <https://www.nasm.us/> |

Qt, Node.js and OpenSSL are not required.

---

## 2. Clone and build

```bash
git clone https://github.com/useremote/remote-engine.git
cd remote-engine
git submodule update --init backend/native-host/third_party/openh264 backend/native-host/third_party/opus

cmake -S backend -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The executable is `remote-engine.exe`; it takes one argument (`full`, `user`, `view` or `probe`) and reads its settings line from stdin. See the process contract in the [README](README.md#process-contract).

---

## 3. Open a pull request

- **Branch** from `dev`, keep changes focused on one area.
- **Commit messages** follow **[Conventional Commits](https://www.conventionalcommits.org/)**, see the git history for the style.
- Make sure `ctest` passes. CI runs the **Headless engine** and **Security** workflows (build, tests, gitleaks, CodeQL) on every pull request.
- Update [README.md](README.md) when the process contract changes (settings line, commands, exit codes, record types).
- When you backport an upstream change, name the upstream commit or pull request in the message and note it in [docs/upstream-review.md](docs/upstream-review.md).

---

## Code style

- Clean, simple, robust. Avoid over-engineering.
- **Comments in code: always in English**, concise (1-2 lines max).
- C++17. Keep upstream-derived code recognizable so merges from `upstream/main` stay cheap.
