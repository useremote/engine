// SPDX-License-Identifier: GPL-3.0-or-later
// One child per authorized stream. Only the desktop host owns the pipes.
#include "session.h"
#include "probe.h"
#include <mw/native/NativeHost.h>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <mutex>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

using namespace mw::native;

static void packet(uint8_t type, const uint8_t* bytes, size_t size)
{
    if (!size || size > 16 * 1024 * 1024) std::_Exit(2);
    const uint32_t n = static_cast<uint32_t>(size + 1);
    const uint8_t header[] = {uint8_t(n >> 24), uint8_t(n >> 16), uint8_t(n >> 8), uint8_t(n), type};
    static std::mutex output;
    std::lock_guard<std::mutex> lock(output);
    if (fwrite(header, 1, sizeof header, stdout) != sizeof header ||
        fwrite(bytes, 1, size, stdout) != size || fflush(stdout)) std::_Exit(2);
}

int main(int argc, char** argv)
{
    if (argc < 2 || argc > 3) return 1;
    const std::string scope(argv[1]);
    // "probe" reports what this machine encodes and exits: no capture, no session.
    if (scope == "probe") {
        if (argc != 2) return 1;
        const auto caps = NativeHost::probe();
        std::cout << remote::codecReport(caps) << std::endl;
        return caps.available ? 0 : 2;
    }
    if (scope != "full" && scope != "elevated" && scope != "user" && scope != "view") return 1;
    const auto access = scope == "full" ? remote::Access::Full :
                        scope == "elevated" ? remote::Access::Elevated :
                        scope == "user" ? remote::Access::User : remote::Access::View;
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    SessionConfig cfg;
    cfg.allowElevatedInput = access == remote::Access::Full || access == remote::Access::Elevated;
#ifdef _WIN32
    cfg.defaultDesktopOnly = !cfg.allowElevatedInput;
    if (argc == 3) {
        const std::string pid(argv[2]);
        const auto end = pid.data() + pid.size();
        const auto result = std::from_chars(pid.data(), end, cfg.protectedWindowProcess);
        if (access == remote::Access::Full || result.ec != std::errc{} || result.ptr != end ||
            cfg.protectedWindowProcess == 0) return 1;
    }
#else
    if (argc != 2) return 1;
#endif
    std::string line, codec;
    if (remote::readLine(std::cin, line, remote::kSettingsLineLimit) != remote::LineResult::Read) return 1;
    std::istringstream settings(line);
    bool audio;
    std::string source;
    int pipeline;
    if (!remote::readFields(settings, cfg.width, cfg.height, cfg.fps, cfg.bitrateKbps, audio,
          cfg.captureCursor, cfg.displayId, codec, cfg.hdr, cfg.yuv444, cfg.muteHostAudio,
          source, cfg.fitRequestedBox, cfg.allowUpscale, cfg.followDisplayShape,
          cfg.intraRefresh, cfg.governorFloorPercent, pipeline,
          cfg.encodeGpuId, cfg.tuning.nvencPreset, cfg.tuning.vplTargetUsage,
          cfg.tuning.vbvFrames, cfg.tuning.dpbFrames, cfg.tuning.vplWinBrcFrames,
          cfg.tuning.nvencMinQp) ||
        cfg.width < 0 || cfg.width > 8192 || cfg.height < 0 || cfg.height > 8192 ||
        cfg.fps < 0 || cfg.fps > 240 || cfg.bitrateKbps < 500 || cfg.bitrateKbps > 250000) return 1;
    if (cfg.displayId < -1 || (codec != "h264" && codec != "hevc" && codec != "av1") ||
        (pipeline != 0 && pipeline != 11 && pipeline != 12)) return 1;
    if (cfg.governorFloorPercent < 1 || cfg.governorFloorPercent > 100) return 1;
    cfg.videoPipeline = pipeline == 11 ? VideoPipeline::D3d11 :
                        pipeline == 12 ? VideoPipeline::D3d12 : VideoPipeline::Auto;
    if (source != "focused" && source != "all" && (source.size() == 4 || source.rfind("app:", 0) != 0))
        return 1;
    cfg.audioSource = parseAudioSource(source);
    const auto& t = cfg.tuning;
    if (cfg.encodeGpuId < -1 || cfg.encodeGpuId > 63 || t.nvencPreset < 0 || t.nvencPreset > 7 ||
        t.vplTargetUsage < 0 || t.vplTargetUsage > 7 || t.vbvFrames < 0 || t.vbvFrames > 16 ||
        t.dpbFrames < 0 || t.dpbFrames > 16 || t.vplWinBrcFrames < 0 || t.vplWinBrcFrames > 600 ||
        t.nvencMinQp < -1 || t.nvencMinQp > 255) return 1;
    // Two optional fields: the encoder GPU the owner chose, see gpu_choice.h.
    if (!(settings >> std::ws).eof()) {
        std::string gpuHex;
        if (!remote::readFields(settings, gpuHex, cfg.encodeGpuNumber) || !remote::decodeGpuName(gpuHex, cfg.encodeGpuName) ||
            cfg.encodeGpuNumber < 1 || cfg.encodeGpuNumber > 16) return 1;
    }
    if (!(settings >> std::ws).eof()) return 1;
    cfg.maxFps = cfg.fps;
    cfg.clientCodecs = {codec == "av1" ? Codec::Av1 : codec == "hevc" ? Codec::Hevc : Codec::H264};
    cfg.muteHostAudio &= audio && access == remote::Access::Full;
    int created = 0;
    auto create = [&](int id, std::string& error, SessionEndedCallback onEnded) {
        auto requested = cfg;
        requested.displayId = id;
        // Every session after the first is a display switch: the host's pointer stays where it is.
        requested.keepPointer = created++ > 0;
        return NativeHost::createSession(requested,
            [reportFormat = cfg.hdr || cfg.yuv444, previous = -1](const EncodedFrame& f) mutable {
                const uint8_t format = f.hdr ? 1 : f.yuv444 ? 2 : 0;
                if (reportFormat && format != previous) {
                    packet(6, &format, sizeof format);
                    previous = format;
                }
                packet(f.keyframe ? 1 : 2, f.data, f.size);
            },
            audio ? AudioCallback([](const AudioPacket& p) { packet(3, p.data, p.size); }) : AudioCallback{},
            {}, {}, std::move(onEnded), error);
    };
    return remote::runSession(access, cfg.displayId, create, std::cin, std::cerr, [](int display) {
        const uint32_t id = static_cast<uint32_t>(display);
        const uint8_t bytes[] = {uint8_t(id >> 24), uint8_t(id >> 16), uint8_t(id >> 8), uint8_t(id)};
        packet(4, bytes, sizeof bytes);
    }, [](const std::string& reason) {
        std::fprintf(stderr, "The stream stopped on the host. %s\n",
                     reason.empty() ? "Try starting it again." : reason.c_str());
        std::fflush(stderr);
        std::_Exit(3);
    }, [](const std::string& json) {
        packet(5, reinterpret_cast<const uint8_t*>(json.data()), json.size());
    }, cfg.bitrateKbps, cfg.fps);
}
