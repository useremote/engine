# Commands

Every way to run `remote-engine`, what it reads and prints, and its exit codes.

## Before you start

Remote Connect starts the engine by itself. Its installer also adds a `remote-engine` command to your PATH. Open a new terminal after installing, so it finds it.

```sh
remote-engine <command> [process id]
```

If you built the engine yourself, run `build/headless/Release/remote-engine.exe` instead.

## Commands

| Command | What it does |
| --- | --- |
| `probe` | Shows which video encoders this PC has, and exits |
| `view` | Streams. Accepts no input |
| `user` | Streams and accepts input, except in administrator windows |
| `elevated` | Like `user`, and also accepts input in administrator windows and Ctrl+Alt+Del |
| `full` | Like `elevated`, and can also mute this PC's speakers |

There is no `help`. Anything else exits with code `1`.

On Windows, `view`, `user` and `elevated` take the process id of the app that started them as an optional second argument. The engine then [covers that app's windows](security.md#covered-windows) in the stream. `full` and `probe` refuse a second argument.

## Probe

```sh
remote-engine probe
```

It captures nothing and prints one line of JSON. This is the answer of a PC with one graphics card, spread over several lines here:

```json
{
  "codecs": ["hevc", "h264"],
  "hardware": true,
  "yuv444": ["hevc", "h264"],
  "hdr": true,
  "hdrCodecs": ["hevc"],
  "gpus": [
    {
      "name": "NVIDIA GeForce RTX 3060",
      "number": 1,
      "codecs": ["hevc", "h264"],
      "hdrCodecs": ["hevc"],
      "yuv444": ["hevc", "h264"]
    }
  ]
}
```

| Field | Meaning |
| --- | --- |
| `codecs` | Codecs a stream can use on every display, best first: `av1`, `hevc`, `h264` |
| `hardware` | Whether hardware does the encoding |
| `yuv444` | Codecs that can stream full color (4:4:4) |
| `hdr` | Whether any codec can stream HDR |
| `hdrCodecs` | Codecs that can stream HDR |
| `gpus` | Graphics cards that can encode, each with its own `codecs`, `hdrCodecs` and `yuv444` |
| `gpus[].name` | The card's name. Cards with names over 128 bytes are left out |
| `gpus[].number` | Its number among cards of the same name, from 1 |

In PowerShell, read one field like this:

```powershell
(remote-engine probe | ConvertFrom-Json).codecs
```

If the engine can't work on this PC, it still prints a line, with no codecs, and exits with code `2`.

## Streaming

`view`, `user`, `elevated` and `full` are meant for a program, not a terminal: they wait for a line of settings and then write binary data.

| Pipe | Carries |
| --- | --- |
| stdin | One [settings line](architecture.md#settings-line), then [commands](architecture.md#commands-while-streaming), one per line |
| stdout | [Records](architecture.md#output-records): video, sound, the display and statistics |
| stderr | Messages for people, such as why the stream stopped |

Send `stop` or close stdin to end the stream.

## Exit codes

| Code | Meaning |
| --- | --- |
| `0` | The stream ended normally, or the probe worked |
| `1` | A wrong argument, or a missing or wrong settings line |
| `2` | The stream couldn't start or its output couldn't be written, or the probe found that the engine can't work here |
| `3` | The stream ended by itself. The reason is on stderr |
