[← Streaming & Transports](05-Streaming-and-Transports.md) · **Build, CI & Testing** · [Next: Roadmap & Constraints →](13-Roadmap-and-Constraints.md)

---

# 11. Build, CI & Testing

## 11.1 Building from source

With Visual Studio 2022 C++ Build Tools, the Windows SDK and CMake:

```sh
git submodule update --init backend/native-host/third_party/openh264 backend/native-host/third_party/opus
cmake -S backend -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --prefix out --config Release
```

The result is `out/bin/remote-engine.exe`; point `REMOTE_ENGINE` at it on the desktop. NASM is optional and used for OpenH264 only when `REMOTE_ENGINE_NASM` is on.

Qt, Node.js and OpenSSL are not needed: upstream's Qt server and frontend are not built.

## 11.2 CI (`.github/workflows/ci.yml`, "Headless engine")

Runs on pull requests, on pushes to `main`, `dev` and `experimental`, and on demand. One job on `windows-latest` initializes the two submodules, configures, builds in Release and runs `ctest`. Actions are pinned by commit SHA and the token has read-only contents access.

## 11.3 Security scans (`.github/workflows/security.yml`, "Security")

On pull requests, pushes to the same branches and weekly (Monday). A `gitleaks` job (Linux) scans for secrets with the CLI directly. CodeQL analyzes the C++ code through GitHub's default setup. Dependabot keeps the actions current.

## 11.4 Testing

| Suite | Where | Notes |
|---|---|---|
| Process contract | `backend/headless/test.cpp` | Argument handling, settings line, exit codes, probe report |
| Statistics | `backend/headless/stats_test.cpp` | Type 5 record fields and window arithmetic |
| Native host | `backend/native-host/tests` | Selector, encoders and boundary checks. Built only with `-DMW_BUILD_TESTS=ON` |
| JavaScript rules | `backend/headless/util/BrowserDetect.test.js` | Device detection backported from upstream. Run with `node --test` |

Run the C++ suites with `ctest` as above. There are no release or container workflows: the engine ships inside Remote.

## 11.5 Code quality conventions

Comments in English, short. Keep upstream-derived code recognizable so merges from `upstream/main` stay cheap, and record each decision about an upstream change in [docs/upstream](../upstream/review-2026-12-23.md).
