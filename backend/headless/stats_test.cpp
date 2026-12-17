// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.h"
#include <iostream>
#include <vector>

using mw::native::StreamStats;
using remote::Access;

// Each output has an explicit steady-clock timestamp. No desktop, GPU or sleeps.
static bool counters()
{
    StreamStats stats(0);
    stats.acquired(false, 4);
    stats.acquired(false, 1);
    stats.acquired(true, 1);
    stats.timeout();
    stats.skipped();
    stats.cadenceSkipped();
    stats.queueChanged(true);
    stats.queueChanged(true, true); // waiting job replaced at submission
    stats.encoded(false, 100, 200, 50);
    stats.encoded(true, 200, 1200, 50);
    stats.encoded(true, 1300, 4300, 0);
    const auto first = stats.take(500000);
    if (remote::statsReport(2, first) !=
        R"({"version":1,"displayId":2,"windowMs":500.000,"captured":2,"encoded":2,)"
        R"("capturedFps":4.000,"encodedFps":4.000,"captureMissed":3,"captureDuplicates":1,)"
        R"("captureTimeouts":1,"encodedRepeats":1,"preEncodeDrops":2,"cadenceSkips":1,"encoderDrops":1,)"
        R"("encoderQueueOverflows":1,"encoderQueueDepth":1,"encodeSamples":2,)"
        R"("encodeMsAvg":2.000,"encodeMsP95":3.000,"hostInputToEncodeMs":null})") return false;
    stats.queueChanged(false, true); // waiting surface reclaimed for conversion
    const auto next = stats.take(1500000);
    return next.encoderQueueDepth == 0 && next.encoderQueueOverflows == 2 &&
           next.captured == 2 && next.encoded == 2 && next.capturedFps == 0 &&
           next.encodedFps == 0 && next.encodeSamples == 0 &&
           remote::statsReport(2, next).find(R"("encodeMsAvg":null,"encodeMsP95":null)") != std::string::npos;
}

static bool timing()
{
    StreamStats stats(0);
    stats.input(1000);
    stats.input(1200); // coalesced
    stats.encoded(true, 900, 1300, 800); // already in flight
    stats.encoded(true, 1400, 1500, 0); // repeat
    stats.encoded(false, 1600, 1700, 1550); // dropped
    if (stats.take(1800).hostInputToEncodeMs) return false;
    stats.encoded(true, 1900, 3000, 1850);
    stats.encoded(true, 3100, 5000, 3050);
    const auto next = stats.take(5100);
    if (next.hostInputToEncodeMs != 2.0 || next.captureMissed ||
        stats.take(5200).hostInputToEncodeMs) return false;
    for (int i = 1; i <= 20; ++i) stats.encoded(true, 10000, 10000 + i * 1000, 9000);
    const auto tail = stats.take(31000);
    if (tail.encodeMsAvg != 10.5 || tail.encodeMsP95 != 19) return false;
    stats.encoded(true, 32000, 132000, 31500);
    for (int i = 0; i < 512; ++i) stats.encoded(true, 133000, 134000, 132500);
    const auto wrapped = stats.take(1031000);
    return wrapped.encodeSamples == 512 && wrapped.encodeMsAvg == 1 &&
           wrapped.encodeMsP95 == 1 && wrapped.encodedFps == 513;
}

struct Session {
    explicit Session(int id) : displayId(id) {}
    int displayId;
    StreamStats stats;
    StreamStats& streamStats() { return stats; }
    const Session& info() const { return *this; }
    bool start(std::string&) { return true; }
    void stop() {}
    void sendInput(const mw::native::InputEvent&) {
        const auto now = StreamStats::nowUs();
        stats.acquired();
        stats.encoded(true, now, now + 1000, now);
    }
};

static bool protocol(Access access)
{
    static std::vector<std::string> reports;
    reports.clear();
    auto create = [](int id, std::string&, auto) { return std::make_unique<Session>(id); };
    std::istringstream commands("stats 1\nstats \nSTATS\ndown 65\nstats\nstats\ndisplay 1\nstats\n");
    if (remote::runSession(access, 0, create, commands, std::cerr, [](int) {},
                           [](const std::string&) {}, [](const std::string& s) { reports.push_back(s); }))
        return false;
    const std::string empty = R"("hostInputToEncodeMs":null)";
    return reports.size() == 3 &&
           (reports[0].find(empty) != std::string::npos) == (access == Access::View) &&
           reports[1].find(empty) != std::string::npos &&
           reports[1].find(access == Access::View ? R"("encoded":0)" : R"("encoded":1)") != std::string::npos &&
           reports[2].find(R"("displayId":1)") != std::string::npos &&
           reports[2].find(R"("encoded":0)") != std::string::npos &&
           reports[2].find(R"("captureMissed":null)") != std::string::npos;
}

int main()
{
    if (!counters()) return 1;
    if (!timing()) return 2;
    for (auto access : {Access::View, Access::User, Access::Elevated, Access::Full})
        if (!protocol(access)) return 3;
}
