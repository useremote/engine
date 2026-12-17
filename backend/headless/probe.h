// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <mw/native/Capabilities.h>
#include "gpu_choice.h"
#include <algorithm>
#include <string>
#include <vector>

namespace remote {
// What a session on this machine can encode, as one JSON line for the host app:
// {"codecs":["av1","hevc","h264"],"hardware":true,"yuv444":["hevc","h264"],"hdr":true,"gpus":[...]}
// "gpus" lists the GPUs that encode, for the owner's encoder GPU choice (see gpu_choice.h).
// Read from NativeHost::probe(), which asks the encoder APIs and captures nothing.
// Codecs are in the engine's preference order. A codec is listed only when the
// GPU the Selector would encode on for every display can produce it, so a display
// switch during a session keeps the codec. With no GPU encoding, the list is the
// fallback encoder's and `hardware` says whether that runs in fixed-function silicon.
inline const char* codecName(mw::native::Codec codec)
{
    using mw::native::Codec;
    return codec == Codec::Av1 ? "av1" : codec == Codec::Hevc ? "hevc" : "h264";
}

inline std::string codecReport(const mw::native::Capabilities& caps)
{
    using namespace mw::native;
    const auto encodes = [](const GpuInfo* gpu) { return gpu && !gpu->encoders.empty() && !gpu->codecs.empty(); };
    const GpuInfo* any = nullptr;
    for (const GpuInfo& gpu : caps.gpus)
        if (!any && encodes(&gpu)) any = &gpu;

    std::vector<Codec> codecs, yuv444, hdrCodecs;
    bool hardware = false;
    if (caps.available && any) {
        std::vector<const GpuInfo*> used;
        for (const DisplayInfo& display : caps.displays) {
            const GpuInfo* own = caps.gpuFor(display);
            used.push_back(encodes(own) ? own : any);
        }
        if (used.empty()) used.push_back(any);
        hardware = true;
        for (Codec codec : {Codec::Av1, Codec::Hevc, Codec::H264}) {
            bool all = true, all444 = true, allHdr = true;
            for (const GpuInfo* gpu : used) {
                const bool has = std::find(gpu->codecs.begin(), gpu->codecs.end(), codec) != gpu->codecs.end();
                all &= has;
                all444 &= has && gpu->supports444(codec);
                allHdr &= has && gpu->supportsHdr(codec);
            }
            if (all) codecs.push_back(codec);
            if (all444) yuv444.push_back(codec);
            if (allHdr) hdrCodecs.push_back(codec);
        }
    } else if (caps.available) {
        if (const FallbackEncoder* fallback = bestFallback(caps)) {
            hardware = fallback->hardware;
            for (Codec codec : {Codec::Av1, Codec::Hevc, Codec::H264})
                if (std::find(fallback->codecs.begin(), fallback->codecs.end(), codec) != fallback->codecs.end())
                    codecs.push_back(codec);
        }
    }
    const auto list = [](const std::vector<Codec>& items) {
        std::string out = "[";
        for (size_t i = 0; i < items.size(); ++i) out += std::string(i ? ",\"" : "\"") + codecName(items[i]) + "\"";
        return out + "]";
    };
    return "{\"codecs\":" + list(codecs) + ",\"hardware\":" + (hardware && !codecs.empty() ? "true" : "false") +
           ",\"yuv444\":" + list(yuv444) + ",\"hdr\":" + (!hdrCodecs.empty() ? "true" : "false") +
           ",\"hdrCodecs\":" + list(hdrCodecs) + ",\"gpus\":" + (caps.available ? gpuReport(caps, codecName) : std::string("[]")) + "}";
}
} // namespace remote
