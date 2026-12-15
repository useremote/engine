// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <mw/native/StreamStats.h>
#include <iomanip>
#include <locale>
#include <sstream>

namespace remote {
inline std::string statsReport(int display, const mw::native::StreamReport& s)
{
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(3)
        << R"({"version":1,"displayId":)" << display
        << R"(,"windowMs":)" << s.windowMs
        << R"(,"captured":)" << s.captured
        << R"(,"encoded":)" << s.encoded
        << R"(,"capturedFps":)" << s.capturedFps
        << R"(,"encodedFps":)" << s.encodedFps
        << R"(,"captureMissed":)";
    if (s.captureMissed) out << *s.captureMissed;
    else out << "null";
    out << R"(,"captureDuplicates":)" << s.captureDuplicates
        << R"(,"captureTimeouts":)" << s.captureTimeouts
        << R"(,"encodedRepeats":)" << s.encodedRepeats
        << R"(,"preEncodeDrops":)" << s.preEncodeDrops
        << R"(,"cadenceSkips":)" << s.cadenceSkips
        << R"(,"encoderDrops":)" << s.encoderDrops
        << R"(,"encoderQueueOverflows":)" << s.encoderQueueOverflows
        << R"(,"encoderQueueDepth":)" << s.encoderQueueDepth
        << R"(,"encodeSamples":)" << s.encodeSamples
        << R"(,"encodeMsAvg":)";
    if (s.encodeSamples) out << s.encodeMsAvg;
    else out << "null";
    out << R"(,"encodeMsP95":)";
    if (s.encodeSamples) out << s.encodeMsP95;
    else out << "null";
    out << R"(,"hostInputToEncodeMs":)";
    if (s.hostInputToEncodeMs) out << *s.hostInputToEncodeMs;
    else out << "null";
    out << '}';
    return out.str();
}
} // namespace remote
