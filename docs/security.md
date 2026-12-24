# Security

What Remote Engine protects, and what it leaves to Remote Connect. To report a problem, see [SECURITY.md](../SECURITY.md).

## Who controls it

The engine can show this PC's screen and use its keyboard, mouse and touch. It has no sign-in and trusts whoever holds its stdin and stdout.

It has no listener and opens no network port. [Remote Connect](https://github.com/useremote/connect/blob/main/docs/security.md) and the dashboard decide who may connect. Remote Connect then starts one engine per stream, with the narrowest command that fits, and sends the stream over its own signed-in connection.

## Access levels

The [command](commands.md#commands) fixes what a stream may do until it ends. Nothing sent to stdin can raise it.

| Allowed | `view` | `user` | `elevated` | `full` |
| --- | --- | --- | --- | --- |
| Watch, switch displays, change quality, read statistics | Yes | Yes | Yes | Yes |
| Keyboard, mouse and touch | No | Yes | Yes | Yes |
| Input in administrator windows, Ctrl+Alt+Del | No | No | Yes | Yes |
| Mute the PC's speakers | No | No | No | Yes |

Windows can still refuse input in administrator windows, depending on how the engine was started.

On Windows, `view` and `user` only act on the unlocked desktop. While the PC is locked, or shows a permission prompt or the Ctrl+Alt+Del screen, they send no picture and drop input.

## Covered windows

On Windows, `view`, `user` and `elevated` can get the process id of the app that started them. The engine then covers that app's windows in the picture with **Hidden during stream** and keeps remote input out of them. So a viewer can't see or change Remote Connect's own window. `full` never covers anything.

## Input checks

- Only the [commands listed here](architecture.md#commands-while-streaming) exist. None of them runs a program, opens a file or changes the access level.
- The settings line may have 1,024 bytes and a command 64. Longer, incomplete or malformed commands are ignored. A wrong settings line ends the engine.
- Every number has a fixed range. Live quality changes can't go above what the stream started with.

## Checks on the code

Every pull request is scanned for secrets with gitleaks and for C++ problems with CodeQL, and the default branch again every week. See [continuous integration](development.md#continuous-integration).
