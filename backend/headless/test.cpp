// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.h"
#include <functional>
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
                   [](const std::string& reason) { ended.push_back(reason); }))
        return false;
    if (selected != std::vector<int>{1, 1, 1, 0, 0, 1}) return false;
    // Only the live session's own ends, never the ones of a deliberate stop.
    const size_t inputs = access == Access::Full ? 2 : access == Access::User ? 1 : 0;
    if (ended != std::vector<std::string>(inputs, "encode failed")) return false;
    std::vector<int> expected{-1, 101, 9, 0, 201, 100};
    if (access != Access::View) expected.push_back(300);
    if (access == Access::Full) expected.push_back(300);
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
                   [](const std::string&) { ++ended; }) != 2)
        return false;
    return selected == std::vector<int>{0} && !ended && trace == std::vector<int>{0, 100, 3, 200, 103, 0, 100};
}

int main()
{
    mw::native::InputEvent e;
    for (const auto line : {"move 0 10000", "relative -12 0", "down 65", "up 65", "press 1", "release 1", "wheel -120"})
        if (decode(Access::View, line, e) || !decode(Access::User, line, e) || !decode(Access::Full, line, e)) return 1;
    if (!decode(Access::Full, "attention", e) || decode(Access::User, "attention", e) ||
        decode(Access::View, "attention", e)) return 2;
    for (const auto line : {"down 300", "move -1 1", "press 6", "down 13\nattention", "config full", "wheel 5000"})
        if (decode(Access::Full, line, e)) return 3;
    for (const auto line : {"display", "display ", "display -2", "display +1", "display 2.5",
                            "display 2147483648", "display 1 down 65", "display 0\nattention"})
        if (displayCommand(line)) return 4;
    if (displayCommand("display " + std::string(57, '0'))) return 5;
    for (auto access : {Access::View, Access::User, Access::Full})
        if (!switches(access)) return 6;
    if (!unrecoverable()) return 7;
}
