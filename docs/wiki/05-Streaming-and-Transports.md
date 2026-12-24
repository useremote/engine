[← Architecture](02-Architecture.md) · **Streaming & Transports** · [Next: Build, CI & Testing →](11-Build-CI-Testing.md)

---

# 5. Streaming & Transports

In upstream this chapter covered five browser transports (WebRTC, WSS and their fallbacks). The fork has **one transport: the engine's stdout**. WebRTC, ICE, STUN, UPnP and the fallback chain no longer exist here; the controller carries the records to the viewer by its own means.

## 5.1 Video path

`capture -> convert -> encode -> record -> stdout`. The native host keeps the captured GPU surface on the GPU and hands it to the encoder. Each encoded picture is written as one record of type 1 (keyframe) or 2 (delta). The codec comes from the settings line (H.264, HEVC or AV1); use the codec probe to learn which ones the machine can encode, best first. The video pipeline field selects the chain (0 automatic, 11 or 12 for Direct3D 11 or 12). Frame size follows the retained sizing rules; the fit box and allow-upscale fields bound it.

## 5.2 HDR and 4:4:4

HDR and 4:4:4 are settings-line flags. The probe reports `hdr` and the codecs that can do `yuv444`. A flag the machine cannot honor is not an error of the process contract; check the probe first.

## 5.3 Audio path

WASAPI loopback (Windows) or PipeWire is encoded to Opus and written as type 3 records. The audio field takes `all`, `focused` or `app:filename.exe`, and the host-mute field mutes the host's own output for the session.

## 5.4 Input path

Input lines on stdin are parsed by [input.h](../../backend/headless/input.h): keys, buttons, wheel, `move` in 0-10000 units and native touch, `touch <down|move|up|cancel> <id> <x> <y> [pressure]`. The `view` scope rejects all of them; only `elevated` and `full` allow elevated input. Gamepads follow upstream's virtual device drivers where the host provides them.

## 5.5 Session lifecycle

One engine process is one session. EOF on stdin ends it. A display switch (`display <id>`) validates first, then restarts capture and audio with the original settings; a failed switch tries to reopen the previous display and exits 2 if that fails too. Exit code 3 means the live session ended on its own, for example when capture was lost. A type 4 record reports the actual display after startup or a switch attempt. Statistics are polled with `stats`.
