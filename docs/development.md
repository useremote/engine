# Development

How to build Remote Engine, test it and try it in Remote Connect.

## Prerequisites

- Windows with Visual Studio 2022 and its "Desktop development with C++" workload, or the Build Tools (MSVC v143 and the Windows SDK).
- CMake 3.22 or newer. The workload includes it, on the PATH of the Developer PowerShell for VS 2022.
- Git with submodule support.

Qt, OpenSSL and Node aren't needed.

## Checkout

```sh
git clone https://github.com/useremote/engine.git
cd engine
git submodule update --init backend/native-host/third_party/openh264 backend/native-host/third_party/opus
```

The other submodules belong to upstream code that isn't built.

## Build

```sh
cmake -S backend -B build -A x64
cmake --build build --config Release
cmake --install build --prefix out --config Release
```

This makes `out/bin/remote-engine.exe`. Check it with:

```sh
out/bin/remote-engine.exe probe
```

| Option | Default | What it does |
| --- | --- | --- |
| `REMOTE_ENGINE_NASM` | `OFF` | Builds OpenH264's faster NASM code. It doesn't link with the Visual Studio generator yet |
| `MW_BUILD_TESTS` | Not set | Also builds the native host's own tests |
| `MW_BUILD_TOOLS` | `OFF` | Builds upstream's lab tools, which are never shipped |

Every build also checks that the native host includes no GPL or Qt code (`backend/native-host/cmake/boundary_check.cmake`). See [fork.md](fork.md#license).

### Try it in Remote Connect

Set `REMOTE_ENGINE` to the absolute path of your `remote-engine.exe` before you start a development build of Remote Connect. See [its configuration](https://github.com/useremote/connect/blob/main/docs/configuration.md).

## Tests

```sh
ctest --test-dir build -C Release --output-on-failure
```

| Test | Covers |
| --- | --- |
| `input-policy` | Access levels, commands, line limits, display switches and the probe's report (`backend/headless/test.cpp`) |
| `stream-stats` | The statistics record (`backend/headless/stats_test.cpp`) |
| `gpu-choice` | The encoder GPU fields and the probe's list (`backend/headless/gpu_test.cpp`) |
| `native-host`, `native-host-boundary` | Capture, encoders and input, and the license boundary. Only with `-DMW_BUILD_TESTS=ON` when configuring |

The browser modules have one test, which needs Node: `node --test backend/headless/util/BrowserDetect.test.js`.

## Branches

Changes land on `dev` first and reach `main` when a person merges `dev` into it. The engine has no releases of its own. Remote Connect and Remote Server each pin one commit of it as the submodule `engine/`, see [Remote Connect's engine page](https://github.com/useremote/connect/blob/main/docs/engine.md).

## Continuous integration

Both workflows run on every pull request, on pushes to `main`, `dev` and `experimental`, and by hand. Actions are pinned to a commit and get read access only.

| Workflow | Runner | Steps |
| --- | --- | --- |
| `ci.yml` (Headless engine) | Windows | Builds the Release engine and runs `ctest`, without the native host's own tests |
| `security.yml` (Security) | Ubuntu | Scans the full history for secrets with gitleaks. Also runs every Monday |

CodeQL checks the C++ code through GitHub's default setup, a repository setting. It refuses results from a workflow while that is on, so there is no CodeQL job. Dependabot proposes updates for actions and submodules every week, into `dev`.

## Conventions

- C++17, simple code, short comments in English.
- stdout carries only [records](architecture.md#output-records). Messages go to stderr.
- `backend/native-host/` includes no GPL or Qt code and nothing from `backend/src/`.
- Code from Moonlight Web stays recognizable, so changes from there stay easy to merge.
