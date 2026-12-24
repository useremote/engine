# Fork and license

What Remote Engine changed from Moonlight Web, how it takes upstream's changes, and its license.

## Credits

Remote Engine is a modified version of [Moonlight Web](https://github.com/linckosz/moonlight-web) by **Bruno Martin** ([linckosz](https://github.com/linckosz)). The capture and encoding engine that does the work here is Bruno Martin's. The changes began in December 2026, from upstream commit `27610d1d`, and the Git history shows each one with its date and author.

These parts were taken from later upstream work:

| Part | From |
| --- | --- |
| Native touch | Upstream pull request #70 |
| [Encoder GPU](architecture.md#encoder-gpu) | Upstream commit `868e2893` by Bruno Martin |
| Android tablet detection | Upstream commits `6e95f38d` by Poyrazkalender and `80f54091` by Bruno Martin |
| The message for a missing display | Upstream commit `ab930330` by Bruno Martin |

## What was added

- A program without a window, `remote-engine.exe`, that talks over stdin and stdout, with fixed [access levels](security.md#access-levels) and [exit codes](commands.md#exit-codes).
- The [probe](commands.md#probe), so Remote Connect can choose a codec.
- Switching displays while streaming, going back to the previous one if the new one fails.
- Live quality changes, keyframes on request and [statistics](architecture.md#statistics).
- [Covered windows](security.md#covered-windows).
- Its own CI, secret and code scans.

## What is left out

Upstream's web page and its server, REST API, PIN and guest accounts, stream sharing, installers, Docker images, tray, translations, TV pages and connections to other streaming hosts (Sunshine, Wolf, MultiSeat).

Upstream's protocol libraries and server sources stay in the repository, so its changes can still be merged: `backend/src/`, `backend/libs/`, `backend/third_party/`, `backend/installer/`, `deploy/`, `mwsr/` and most of `scripts/`. They aren't built. Remote Connect takes the Virtual Display Driver from `backend/installer/drivers/vdd/`.

## Taking changes from upstream

A workflow in Remote Connect, [`sync-upstream.yml`](https://github.com/useremote/connect/blob/main/.github/workflows/sync-upstream.yml), proposes upstream's changes here as a pull request. A person reviews and merges it. See [the update pipeline](https://github.com/useremote/connect/blob/main/docs/engine.md#update-pipeline).

When you take a single change by hand, name the upstream commit or pull request and its author in the commit message. Record each review of upstream's changes in `docs/upstream/`:

- [2026-12-23](upstream/review-2026-12-23.md)
- [2026-12-18](upstream/review-2026-12-18.md)

## License

Copyright (c) 2026 Bruno Martin &lt;brunoocto@gmail.com&gt;.

Remote Engine is free software under the GNU [GPL-3.0](../LICENSE), or any later version, and comes without any warranty. You may use, study, change and share it. If you share it, changed or not, keep it under the same license, give people its source code, and keep the [copyright notice](../COPYRIGHT) and the credit to Bruno Martin.

Other parts keep their own licenses:

| Where | What it lists |
| --- | --- |
| [COPYRIGHT](../COPYRIGHT) | Upstream's third-party parts, including the Virtual Display Driver |
| [Native library notices](../backend/native-host/LICENSE.md) | The libraries in the native host, such as Opus, OpenH264 and the graphics card makers' headers (in French) |
| [mwsr/LICENSE](../mwsr/LICENSE) | MWSR, upstream's upscaler, under MIT |

Bruno Martin holds the copyright of the native host and keeps it free of GPL dependencies, so upstream can license it separately. The build checks this. Read its [notice](../backend/native-host/LICENSE.md) before you send a change to it upstream.
