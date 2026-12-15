# Security Policy

## Reporting a vulnerability

Report it privately through the **Security** tab of this repository on GitHub ("Report a vulnerability"). Please do not open a public issue.

Please include what you need to reproduce it: the commit or build of `remote-engine.exe`, the platform, the access argument (`full`, `user`, `view` or `probe`), and the steps. A proof of concept helps but is not required.

- **Acknowledgement:** within 7 days.
- **Assessment:** within 30 days, with a decision on whether it will be fixed and a rough timeline.
- **Disclosure:** please give 90 days before publishing, or until a fix ships if that comes sooner.

These timelines are targets rather than guarantees. A problem that is in upstream's native host and not in this fork's changes may also be reported to the [Moonlight Web](https://github.com/linckosz/moonlight-web) maintainer.

## Supported versions

Only the latest `dev` build shipped inside Remote receives fixes.

## What this software does

Remote Engine captures a desktop and injects keyboard, mouse, touch and gamepad input into it. **It has no listener and does no authentication**: whoever holds its stdin and stdout controls the machine. Remote owns sign-in, pairing and authorization, and starts the engine with the narrowest scope that fits (`view` accepts no input, `user` no elevated input). Treat the engine and its parent like any remote-desktop host.

The repository is scanned on every pull request and weekly with gitleaks (secrets) and CodeQL (C++).
