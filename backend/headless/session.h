// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "input.h"
#include "stats.h"
#include <atomic>
#include <charconv>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <ostream>

namespace remote {
inline std::optional<int> displayCommand(const std::string& line)
{
    if (line.size() > kCommandLineLimit || line.compare(0, 8, "display ") != 0) return {};
    if (line == "display -1") return -1;
    if (line.size() == 8 || line[8] == '-') return {};
    int id;
    const auto end = line.data() + line.size();
    const auto parsed = std::from_chars(line.data() + 8, end, id);
    if (parsed.ec != std::errc{} || parsed.ptr != end) return {};
    return id;
}

// "adapt <kbps> <fps> <scale>": the viewer's runtime quality controls, which change a
// running stream without restarting it. The bitrate is the encoder's ceiling, the
// frame rate a cap (0 lifts it) and the scale the picture's size as a percent of the
// size the stream started at. None of them can go above what the stream started with:
// the settings line stays the limit, so a viewer can only ask for less. The host app
// checks the same ranges before it writes the line.
struct Adapt {
    int kbps = 0;
    int fps = 0;
    int scale = 100;
    bool operator==(const Adapt& o) const { return kbps == o.kbps && fps == o.fps && scale == o.scale; }
};

inline std::optional<Adapt> adaptCommand(const std::string& line, int maxKbps, int maxFps)
{
    if (line.size() > 40 || line.compare(0, 6, "adapt ") != 0 || maxKbps < 500) return {};
    int values[3];
    const char* at = line.data() + 6;
    const char* const end = line.data() + line.size();
    for (int i = 0; i < 3; ++i) {
        if (at == end || *at < '0' || *at > '9') return {};
        const auto parsed = std::from_chars(at, end, values[i]);
        if (parsed.ec != std::errc{}) return {};
        at = parsed.ptr;
        if (i < 2) {
            if (at == end || *at != ' ') return {};
            ++at;
        }
    }
    if (at != end) return {};
    Adapt out{values[0], values[1], values[2]};
    if (out.kbps < 500 || out.kbps > 250000 || out.fps > 240 || (out.fps != 0 && out.fps < 5) ||
        out.scale < 25 || out.scale > 100) return {};
    if (out.kbps > maxKbps) out.kbps = maxKbps;
    if (maxFps > 0 && out.fps > maxFps) out.fps = maxFps;
    return out;
}

// Sessions that can't change at runtime (the test doubles, a platform without the
// setters) are left alone: the host and the dashboard stay correct without them.
template<class S>
auto applyAdapt(S& session, const Adapt& a, int)
    -> decltype(session.setTargetBitrate(0), session.setClientFpsCap(0), session.setClientScale(0), void())
{
    session.setTargetBitrate(a.kbps);
    session.setClientFpsCap(a.fps);
    session.setClientScale(a.scale);
}
template<class S>
void applyAdapt(S&, const Adapt&, long) {}

// "keyframe": someone joined a stream that is already running and has nothing to
// decode against. The encoder sends no periodic keyframes, so without this a joiner
// would wait for the next one indefinitely. A still screen sends one too.
template<class S>
auto askKeyframe(S& session, int) -> decltype(session.requestKeyframe(), void()) { session.requestKeyframe(); }
template<class S>
void askKeyframe(S&, long) {}

// One stdin reader owns the session. Only the display changes; the factory
// retains the trusted settings, access policy and packet callbacks.
// create(id, error, onEnded) returns a session that has not started, with
// onEnded as its end callback. ended() hears only the live session's own end.
template<class Create>
int runSession(Access access, int initial, Create create, std::istream& commands, std::ostream& errors,
               void (*selected)(int), void (*ended)(const std::string&),
               void (*report)(const std::string&), int maxKbps = 0, int maxFps = 0)
{
    using Stopping = std::shared_ptr<std::atomic<bool>>;
    std::string error, line;
    // A session reports an end from inside a stop() too: Windows says "the
    // session was stopped while the display was away" when stop() lands during
    // a capture restart, on the capture thread while stop() joins it. Each
    // session's callback is muted before runSession stops it on purpose, so
    // only an end of the live session reaches ended().
    auto open = [&](int id, Stopping& stopping) {
        error.clear();
        stopping = std::make_shared<std::atomic<bool>>(false);
        return create(id, error, [stopping, ended](const std::string& reason) {
            if (!stopping->load()) ended(reason);
        });
    };
    Stopping stopping;
    auto session = open(initial, stopping);
    if (!session || !session->start(error)) {
        stopping->store(true);
        errors << (error.empty() ? "The stream could not start. Check that the host display is awake." : error)
               << '\n';
        return 2;
    }
    selected(session->info().displayId);
    // What the viewer last asked for, laid over each session the display switch starts.
    std::optional<Adapt> adapted;
    auto restore = [&] { if (adapted) applyAdapt(*session, *adapted, 0); };
    for (;;) {
        const auto result = readLine(commands, line, kCommandLineLimit);
        if (result == LineResult::End) break;
        if (result == LineResult::TooLong) {
            commands.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        if (line == "stop") break;
        if (const auto change = adaptCommand(line, maxKbps, maxFps)) {
            adapted = change;
            restore();
            continue;
        }
        if (line == "keyframe") {
            askKeyframe(*session, 0);
            continue;
        }
        if (line == "stats") {
            report(statsReport(session->info().displayId, session->streamStats().take()));
            continue;
        }
        if (const auto id = displayCommand(line)) {
            const int previous = session->info().displayId;
            if (*id == previous) { selected(previous); continue; }

            // Created first, which checks the display and captures nothing, so
            // an unknown or unplugged one leaves the stream running. Then the
            // old session is stopped and released before the new one starts:
            // never two capture sessions at once, since the native host keeps
            // per-display and per-process capture state that a second live one
            // disturbs. A display that cannot stream falls back to the previous.
            Stopping next;
            auto replacement = open(*id, next);
            if (!replacement) {
                errors << error << '\n';
                selected(previous);
                continue;
            }
            stopping->store(true);
            session->stop();
            session = std::move(replacement);
            stopping = next;
            if (!session->start(error)) {
                stopping->store(true);
                errors << (error.empty() ? "The selected display could not start streaming." : error) << '\n';
                session.reset();
                session = open(previous, stopping);
                if (!session || !session->start(error)) {
                    stopping->store(true);
                    errors << (error.empty() ? "The previous display could not restart streaming." : error) << '\n';
                    return 2;
                }
            }
            restore();
            selected(session->info().displayId);
            continue;
        }
        mw::native::InputEvent event;
        if (decode(access, line, event)) {
            session->streamStats().input();
            session->sendInput(event);
        }
    }
    stopping->store(true);
    session->stop();
    return 0;
}
} // namespace remote
