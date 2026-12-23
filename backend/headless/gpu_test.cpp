// SPDX-License-Identifier: GPL-3.0-or-later
#include "probe.h"
#include <iostream>

using namespace mw::native;

static bool decoding()
{
    std::string name;
    if (!remote::decodeGpuName("-", name) || !name.empty()) return false;
    // "NVIDIA RTX" with its space survives the space-separated settings line.
    if (!remote::decodeGpuName("4e5649444941205254582034303730", name) || name != "NVIDIA RTX 4070") return false;
    for (const char* bad : {"", "4", "4E", "zz", "00", "0a41", "7f", "4e 5"})
        if (remote::decodeGpuName(bad, name)) return false;
    if (remote::decodeGpuName(std::string(2 * (remote::kGpuNameMax + 1), '4') , name)) return false;
    if (!remote::decodeGpuName(std::string(2 * remote::kGpuNameMax, '4'), name)) return false;
    return true;
}

static GpuInfo gpu(int id, const char* name, std::vector<Codec> codecs, bool encodes = true)
{
    GpuInfo g;
    g.id = id;
    g.name = name;
    g.codecs = std::move(codecs);
    if (encodes) g.encoders = {EncoderApi::Nvenc};
    return g;
}

static bool report()
{
    Capabilities caps;
    caps.available = true;
    caps.gpus = {gpu(0, "Card \"A\"", {Codec::H264, Codec::Hevc}), gpu(1, "Basic", {}, false),
                 gpu(2, "Card \"A\"", {Codec::H264}), gpu(3, "Card \"A\"", {Codec::H264}, false)};
    caps.gpus[0].supports10Bit = true;
    caps.gpus[0].codecs10Bit = {Codec::Hevc};
    caps.gpus[0].codecs444 = {Codec::Hevc};
    const std::string got = remote::gpuReport(caps, remote::codecName);
    const std::string want = R"([{"name":"Card \"A\"","number":1,"codecs":["hevc","h264"],"hdrCodecs":["hevc"],"yuv444":["hevc"]},)"
                             R"({"name":"Card \"A\"","number":2,"codecs":["h264"],"hdrCodecs":[],"yuv444":[]}])";
    if (got != want) {
        std::cerr << got << "\n";
        return false;
    }
    return remote::jsonString(std::string("a\x01" "b")) == R"("a\u0001b")";
}

int main()
{
    int failed = 0;
    for (auto [name, test] : {std::pair{"decoding", decoding}, std::pair{"report", report}})
        if (!test()) {
            std::cerr << "FAIL " << name << "\n";
            ++failed;
        }
    std::cout << (failed ? "gpu choice tests failed\n" : "gpu choice tests passed\n");
    return failed ? 1 : 0;
}
