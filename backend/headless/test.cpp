// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.h"
#include "probe.h"
#include <functional>
#include <iostream>
#include <memory>
#include <vector>
using namespace remote;
// Ends the way a WindowsSession can: from inside stop() (a stop during a
// capture restart) and, for the live session, on its own (here, at input).
struct FakeSession {
    int displayId;
    std::vector<int>& trace;
    std::function<void(const std::string&)> onEnded;
    bool broken = false;
    std::unique_ptr<mw::native::StreamStats> stats = std::make_unique<mw::native::StreamStats>();
    mw::native::StreamStats& streamStats() { return *stats; }

    bool start(std::string&) {
        trace.push_back(100 + displayId);
        return displayId != 3 && !broken;
    }
    void stop() {
        trace.push_back(200 + displayId);
        onEnded("the session was stopped while the display was away");
    }
    const FakeSession& info() const { return *this; }
    void sendInput(const mw::native::InputEvent&) {
        trace.push_back(300 + displayId);
        onEnded("encode failed");
    }
};

static bool switches(Access access)
{
    std::vector<int> trace;
    auto create = [&](int id, std::string&, std::function<void(const std::string&)> onEnded)
        -> std::unique_ptr<FakeSession> {
        trace.push_back(id);
        if (id == 9) return {};
        return std::make_unique<FakeSession>(FakeSession{id == -1 ? 1 : id, trace, std::move(onEnded)});
    };
    std::istringstream commands("display 1\ndisplay 9\ndisplay 0\ndown 65\nattention\n"
                                "display 3\ndisplay -1\n");
    std::ostringstream errors;
    static std::vector<int> selected;
    static std::vector<std::string> ended;
    selected.clear();
    ended.clear();
    if (runSession(access, -1, create, commands, errors, [](int id) { selected.push_back(id); },
                   [](const std::string& reason) { ended.push_back(reason); }, [](const std::string&) {}))
        return false;
    if (selected != std::vector<int>{1, 1, 1, 0, 0, 1}) return false;
    // Only the live session's own ends, never the ones of a deliberate stop.
    const size_t inputs = access == Access::Full || access == Access::Elevated ? 2 : access == Access::User ? 1 : 0;
    if (ended != std::vector<std::string>(inputs, "encode failed")) return false;
    std::vector<int> expected{-1, 101, 9, 0, 201, 100};
    if (access != Access::View) expected.push_back(300);
    if (access == Access::Full || access == Access::Elevated) expected.push_back(300);
    expected.insert(expected.end(), {3, 200, 103, 0, 100, -1, 200, 101, 201});
    return trace == expected;
}

// The requested display and then the previous one fail to start: exit 2,
// with no end reported for the sessions stopped on the way.
static bool unrecoverable()
{
    std::vector<int> trace;
    int opened = 0;
    auto create = [&](int id, std::string&, std::function<void(const std::string&)> onEnded) {
        trace.push_back(id);
        auto session = std::make_unique<FakeSession>(FakeSession{id, trace, std::move(onEnded)});
        session->broken = id == 0 && opened++ > 0;
        return session;
    };
    std::istringstream commands("display 3\ndown 65\n");
    std::ostringstream errors;
    static std::vector<int> selected;
    static int ended;
    selected.clear();
    ended = 0;
    if (runSession(Access::Full, 0, create, commands, errors, [](int id) { selected.push_back(id); },
                   [](const std::string&) { ++ended; }, [](const std::string&) {}) != 2)
        return false;
    return selected == std::vector<int>{0} && !ended &&
           trace == std::vector<int>{0, 100, 3, 200, 103, 0, 100} &&
           errors.str() == "The selected display could not start streaming.\n"
                           "The previous display could not restart streaming.\n";
}

static bool commandBoundaries()
{
    std::vector<int> trace;
    auto create = [&](int id, std::string&, std::function<void(const std::string&)> ended) {
        trace.push_back(id);
        return std::make_unique<FakeSession>(FakeSession{id, trace, std::move(ended)});
    };
    for (const auto& input : {
             "down 65" + std::string(65536, ' ') + "down 66\ndown 67\nstop\ndown 68\n",
             std::string("down 67\ndown 68"), // EOF in a partial command.
         }) {
        std::istringstream commands(input);
        std::ostringstream errors;
        trace.clear();
        if (runSession(Access::User, 0, create, commands, errors, [](int) {},
                       [](const std::string&) {}, [](const std::string&) {})) return false;
        if (trace != std::vector<int>{0, 100, 300, 200}) {
            std::cerr << "Unexpected command trace:";
            for (const int step : trace) std::cerr << ' ' << step;
            std::cerr << '\n';
            return false;
        }
    }
    std::istringstream settings(std::string(kSettingsLineLimit + 2, 'x'));
    std::string line;
    if (readLine(settings, line, kSettingsLineLimit) != LineResult::TooLong ||
        line.size() != kSettingsLineLimit || settings.peek() != 'x') return false;
    std::istringstream exact(std::string(kCommandLineLimit, 'x') + "\n");
    return readLine(exact, line, kCommandLineLimit) == LineResult::Read &&
           line.size() == kCommandLineLimit;
}

// The codec report follows the Selector: each display's own GPU when it
// encodes, else the first that does; a codec only when all of them have it.
static bool reports()
{
    using namespace mw::native;
    Capabilities caps;
    if (codecReport(caps) != R"({"codecs":[],"hardware":false,"yuv444":[],"hdr":false,"hdrCodecs":[],"gpus":[]})") return false;
    caps.available = true;
    GpuInfo nvidia, igpu;
    nvidia.id = 0;
    nvidia.encoders = {EncoderApi::Nvenc};
    nvidia.codecs = {Codec::Av1, Codec::Hevc, Codec::H264};
    nvidia.codecs444 = {Codec::Hevc, Codec::H264};
    nvidia.supports10Bit = true;
    igpu.id = 1;
    igpu.encoders = {EncoderApi::Vpl};
    igpu.codecs = {Codec::Hevc, Codec::H264};
    caps.gpus = {nvidia, igpu};
    DisplayInfo a, b;
    a.gpuId = 0;
    b.gpuId = 1;
    caps.displays = {a};
    if (codecReport(caps) != R"({"codecs":["av1","hevc","h264"],"hardware":true,"yuv444":["hevc","h264"],"hdr":true,"hdrCodecs":["hevc"],"gpus":[]})")
        return false;
    caps.displays = {a, b};
    if (codecReport(caps) != R"({"codecs":["hevc","h264"],"hardware":true,"yuv444":[],"hdr":false,"hdrCodecs":[],"gpus":[]})") return false;
    caps.gpus[1].codecs.clear(); // the iGPU encodes nothing: its display is encoded on the NVIDIA card
    if (codecReport(caps) != R"({"codecs":["av1","hevc","h264"],"hardware":true,"yuv444":["hevc","h264"],"hdr":true,"hdrCodecs":["hevc"],"gpus":[]})")
        return false;
    caps.gpus[0].codecs.clear();
    FallbackEncoder cpu;
    cpu.api = EncoderApi::Software;
    cpu.codecs = {Codec::H264};
    caps.fallbacks = {cpu};
    return codecReport(caps) == R"({"codecs":["h264"],"hardware":false,"yuv444":[],"hdr":false,"hdrCodecs":[],"gpus":[]})";
}

// Touch lines reach the session as one-contact Touch events, except under View.
struct RecordingSession {
    std::vector<mw::native::InputEvent>& events;
    int displayId = 0;
    std::unique_ptr<mw::native::StreamStats> stats = std::make_unique<mw::native::StreamStats>();
    mw::native::StreamStats& streamStats() { return *stats; }
    bool start(std::string&) { return true; }
    void stop() {}
    const RecordingSession& info() const { return *this; }
    void sendInput(const mw::native::InputEvent& event) { events.push_back(event); }
};

static bool touches(Access access)
{
    using Phase = mw::native::InputEvent::TouchPhase;
    std::vector<mw::native::InputEvent> events;
    auto create = [&](int, std::string&, std::function<void(const std::string&)>) {
        return std::make_unique<RecordingSession>(RecordingSession{events});
    };
    std::istringstream commands("touch down 0 5000 5000\ntouch down 1 0 10000 300\ntouch move 0 5001 5000\n"
                                "touch up 1 0 10000\ntouch down 10 0 0\ntouch cancel 0 5001 5000\n");
    std::ostringstream errors;
    if (runSession(access, 0, create, commands, errors, [](int) {}, [](const std::string&) {},
                   [](const std::string&) {})) return false;
    if (access == Access::View) return events.empty();
    const std::vector<std::pair<Phase, int>> expected{
        {Phase::Down, 0}, {Phase::Down, 1}, {Phase::Move, 0}, {Phase::Up, 1}, {Phase::Cancel, 0}};
    if (events.size() != expected.size()) return false;
    for (size_t i = 0; i < events.size(); ++i)
        if (events[i].type != mw::native::InputEvent::Type::Touch || events[i].touchCount != 1 ||
            events[i].touches[0].phase != expected[i].first || events[i].touches[0].id != expected[i].second)
            return false;
    return true;
}

// The viewer's runtime quality controls: parsed strictly, held to what the stream started with,
// applied to the live session and laid over the one a display switch starts.
struct TuningSession {
    std::vector<std::string>& trace;
    int displayId = 0;
    std::unique_ptr<mw::native::StreamStats> stats = std::make_unique<mw::native::StreamStats>();
    mw::native::StreamStats& streamStats() { return *stats; }
    bool start(std::string&) { return true; }
    void stop() {}
    const TuningSession& info() const { return *this; }
    void sendInput(const mw::native::InputEvent&) { trace.push_back("input"); }
    void setTargetBitrate(int kbps) { trace.push_back("kbps " + std::to_string(kbps)); }
    void setClientFpsCap(int fps) { trace.push_back("fps " + std::to_string(fps)); }
    void setClientScale(int percent) { trace.push_back("scale " + std::to_string(percent)); }
    void requestKeyframe() { trace.push_back("keyframe"); }
};

static bool tuning(Access access)
{
    const auto parsed = adaptCommand("adapt 6000 30 50", 20000, 60);
    if (!parsed || !(*parsed == Adapt{6000, 30, 50})) return false;
    // Never above what the stream started with, and never malformed.
    const auto high = adaptCommand("adapt 90000 144 100", 20000, 60);
    if (!high || !(*high == Adapt{20000, 60, 100})) return false;
    const auto uncapped = adaptCommand("adapt 20000 0 100", 20000, 60);
    if (!uncapped || uncapped->fps != 0) return false;
    for (const auto line : {"adapt", "adapt ", "adapt 6000 30", "adapt 6000 30 50 1", "adapt 6000 30 50 ", "adapt 6000  30 50",
                            "adapt -1 30 50", "adapt 499 30 50", "adapt 6000 4 50", "adapt 6000 241 50", "adapt 6000 30 24",
                            "adapt 6000 30 101", "adapt 6000 30 5\n0", "adapt 6000 3o 50", "adapt 99999999999 30 50", "ADAPT 6000 30 50"})
        if (adaptCommand(line, 20000, 60)) return false;
    if (adaptCommand("adapt 6000 30 50", 0, 0)) return false;

    std::vector<std::string> trace;
    auto create = [&](int id, std::string&, std::function<void(const std::string&)>) {
        trace.push_back("open " + std::to_string(id));
        return std::make_unique<TuningSession>(TuningSession{trace, id});
    };
    std::istringstream commands("adapt 6000 30 50\nadapt 1 2 3\nkeyframe\nkeyframe 1\ndown 65\ndisplay 1\nadapt 20000 0 100\n");
    std::ostringstream errors;
    if (runSession(access, 0, create, commands, errors, [](int) {}, [](const std::string&) {},
                   [](const std::string&) {}, 20000, 60)) return false;
    std::vector<std::string> expected{"open 0", "kbps 6000", "fps 30", "scale 50", "keyframe"};
    if (access != Access::View) expected.push_back("input");
    expected.insert(expected.end(), {"open 1", "kbps 6000", "fps 30", "scale 50", "kbps 20000", "fps 0", "scale 100"});
    return trace == expected;
}

int main()
{
    mw::native::InputEvent e;
    for (const auto line : {"move 0 10000", "relative -12 0", "down 65", "up 65", "press 1", "release 1", "wheel -120"})
        if (decode(Access::View, line, e) || !decode(Access::User, line, e) || !decode(Access::Elevated, line, e) || !decode(Access::Full, line, e)) return 1;
    if (!decode(Access::Full, "attention", e) || !decode(Access::Elevated, "attention", e) || decode(Access::User, "attention", e) ||
        decode(Access::View, "attention", e)) return 2;
    for (const auto line : {"down 300", "move -1 1", "press 6", "down 13\nattention", "config full", "wheel 5000",
                            "move 1+2", "relative 1-2", "touch down 0 1+2"})
        if (decode(Access::Full, line, e)) return 3;
    for (const auto line : {"display", "display ", "display -2", "display +1", "display 2.5",
                            "display 2147483648", "display 1 down 65", "display 0\nattention"})
        if (displayCommand(line)) return 4;
    if (displayCommand("display " + std::string(57, '0'))) return 5;
    for (auto access : {Access::View, Access::User, Access::Elevated, Access::Full})
        if (!switches(access)) return 6;
    if (!unrecoverable()) return 7;
    for (auto access : {Access::View, Access::User, Access::Elevated, Access::Full})
        if (!tuning(access)) return 20;
    if (!reports()) return 8;
    for (const auto line : {"touch down 0 0 0", "touch move 9 10000 10000 1024", "touch up 3 5000 5000",
                            "touch cancel 1 1 1 0", "touch down 0 0 0 "})
        if (decode(Access::View, line, e) || !decode(Access::User, line, e) || !decode(Access::Elevated, line, e) || !decode(Access::Full, line, e)) return 9;
    if (!decode(Access::User, "touch move 2 2500 7500 512", e) || e.type != mw::native::InputEvent::Type::Touch ||
        e.touchCount != 1 || e.touches[0].phase != mw::native::InputEvent::TouchPhase::Move || e.touches[0].id != 2 ||
        e.touches[0].x != 0.25f || e.touches[0].y != 0.75f || e.touches[0].pressure != 0.5f) return 10;
    if (!decode(Access::Full, "touch down 4 10000 0", e) || e.touches[0].x != 1.0f || e.touches[0].pressure != 0.0f)
        return 11;
    for (const auto line : {"touch", "touch down", "touch down 0", "touch down 0 0", "touch hover 0 0 0",
                            "touch Down 0 0 0", "touch down 10 0 0", "touch down -1 0 0", "touch down 0 10001 0",
                            "touch down 0 0 -1", "touch down 0 0 0 1025", "touch down 0 0 0 -1",
                            "touch down 0 0 0 1 2", "touch down 0 0.5 0", "touch down 0 0 0 x",
                            "touch down 0 0 0 0.5", "touch down 0 0 0\nattention", "touch 0 down 0 0",
                            "touchdown 0 0 0"})
        if (decode(Access::Full, line, e)) return 12;
    if (decode(Access::Full, "touch down 0 0 0" + std::string(49, ' '), e)) return 13;
    for (auto access : {Access::View, Access::User, Access::Elevated, Access::Full})
        if (!touches(access)) return 14;
    if (!commandBoundaries()) return 15;
}
