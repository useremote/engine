// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <mw/native/Capabilities.h>
#include <string>

namespace remote {
// The owner's encoder GPU choice, backport of moonlight-web 868e2893 (Bruno Martin): a GPU named as the probe
// lists it, by its name and its rank among GPUs of that name. On the settings line it is two optional fields
// after the 25th: the name as lowercase hex of its UTF-8 bytes ("-" for Auto), then the rank (1 to 16).
// The Selector treats it as a wish: a GPU that is gone, does not encode, or makes no codec the client decodes
// leaves Auto in place and the session still starts.
constexpr size_t kGpuNameMax = 128;

// Decodes the hex field. "-" gives an empty name (Auto). False on odd length, a non-hex digit, uppercase,
// a NUL or control byte, or a name longer than kGpuNameMax bytes.
inline bool decodeGpuName(const std::string& hex, std::string& out)
{
    out.clear();
    if (hex == "-") return true;
    if (hex.empty() || hex.size() % 2 || hex.size() / 2 > kGpuNameMax) return false;
    const auto digit = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
    for (size_t i = 0; i < hex.size(); i += 2) {
        const int hi = digit(hex[i]), lo = digit(hex[i + 1]);
        if (hi < 0 || lo < 0) return false;
        const unsigned char byte = static_cast<unsigned char>(hi * 16 + lo);
        if (byte < 0x20 || byte == 0x7f) return false;
        out.push_back(static_cast<char>(byte));
    }
    return true;
}

inline std::string jsonString(const std::string& text)
{
    std::string out = "\"";
    for (const unsigned char c : text) {
        if (c == '"' || c == '\\') out += '\\', out += static_cast<char>(c);
        else if (c < 0x20 || c == 0x7f) {
            static const char* hexDigits = "0123456789abcdef";
            out += "\\u00";
            out += hexDigits[c >> 4];
            out += hexDigits[c & 15];
        } else out += static_cast<char>(c);
    }
    return out + "\"";
}

// The GPUs that can encode, as the owner can choose them:
// [{"name":"NVIDIA GeForce RTX 4070","number":1,"codecs":["hevc","h264"]}]. "number" is the rank among GPUs
// of the same name, in the probe's order, which is what the settings line names. Names longer than
// kGpuNameMax bytes are left out, since the settings line could not name them.
template <typename CodecName>
std::string gpuReport(const mw::native::Capabilities& caps, CodecName codecName)
{
    using namespace mw::native;
    std::string out = "[";
    bool first = true;
    for (size_t i = 0; i < caps.gpus.size(); ++i) {
        const GpuInfo& gpu = caps.gpus[i];
        int number = 0;
        for (size_t j = 0; j <= i; ++j)
            if (caps.gpus[j].name == gpu.name) ++number;
        if (gpu.encoders.empty() || gpu.codecs.empty() || gpu.name.empty() || gpu.name.size() > kGpuNameMax) continue;
        const auto list = [&](auto supported) {
            std::string codecs = "[";
            for (Codec codec : {Codec::Av1, Codec::Hevc, Codec::H264}) {
                if (std::find(gpu.codecs.begin(), gpu.codecs.end(), codec) == gpu.codecs.end() ||
                    !supported(codec)) continue;
                if (codecs.size() > 1) codecs += ',';
                codecs += std::string("\"") + codecName(codec) + '"';
            }
            return codecs + "]";
        };
        out += std::string(first ? "" : ",") + "{\"name\":" + jsonString(gpu.name) + ",\"number\":" +
               std::to_string(number) + ",\"codecs\":" + list([](Codec) { return true; }) +
               ",\"hdrCodecs\":" + list([&](Codec codec) { return gpu.supportsHdr(codec); }) +
               ",\"yuv444\":" + list([&](Codec codec) { return gpu.supports444(codec); }) + "}";
        first = false;
    }
    return out + "]";
}
} // namespace remote
