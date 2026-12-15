// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "input.h"
#include "stats.h"
#include <atomic>
#include <charconv>
#include <functional>
#include <memory>
#include <optional>
#include <ostream>

namespace remote {
inline std::optional<int> displayCommand(const std::string& line)
{
    if (line.size() > 64 || line.compare(0, 8, "display ") != 0) return {};
    if (line == "display -1") return -1;
    if (line.size() == 8 || line[8] == '-') return {};
    int id;
    const auto end = line.data() + line.size();
    const auto parsed = std::from_chars(line.data() + 8, end, id);
    if (parsed.ec != std::errc{} || parsed.ptr != end) return {};
    return id;
}

// One stdin reader owns the session. Only the display changes; the factory
// retains the trusted settings, access policy and packet callbacks.
// create(id, error, onEnded) returns a session that has not started, with
// onEnded as its end callback. ended() hears only the live session's own end.
template<class Create>
int runSession(Access access, int initial, Create create, std::istream& commands, std::ostream& errors,
               void (*selected)(int), void (*ended)(const std::string&),
               void (*report)(const std::string&))
{
    using Stopping = std::shared_ptr<std::atomic<bool>>;
    std::string error, line;
    // A session reports an end from inside a stop() too: Windows says "the
    // session was stopped while the display was away" when stop() lands during
    // a capture restart, on the capture thread while stop() joins it. Each
    // session's callback is muted before runSession stops it on purpose, so
    // only an end of the live session reaches ended().
    auto open = [&](int id, Stopping& stopping) {
        stopping = std::make_shared<std::atomic<bool>>(false);
        return create(id, error, [stopping, ended](const std::string& reason) {
            if (!stopping->load()) ended(reason);
        });
    };
    Stopping stopping;
    auto session = open(initial, stopping);
    if (!session || !session->start(error)) {
        errors << error << '\n';
        stopping->store(true);
        return 2;
    }
    selected(session->info().displayId);
    while (std::getline(commands, line)) {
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
                errors << error << '\n';
                stopping->store(true);
                session.reset();
                session = open(previous, stopping);
                if (!session || !session->start(error)) {
                    errors << error << '\n';
                    stopping->store(true);
                    return 2;
                }
            }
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
