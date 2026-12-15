// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>

namespace mw::native {

struct StreamReport
{
    // Session totals. Only some capture backends report accumulated frames.
    uint64_t captured = 0;
    uint64_t encoded = 0;
    std::optional<uint64_t> captureMissed;
    uint64_t captureDuplicates = 0;
    uint64_t captureTimeouts = 0;
    uint64_t encodedRepeats = 0;
    uint64_t preEncodeDrops = 0;
    uint64_t cadenceSkips = 0;
    uint64_t encoderDrops = 0;
    uint64_t encoderQueueOverflows = 0;
    int encoderQueueDepth = 0;

    // Since the preceding poll. No samples means unavailable, never zero latency.
    double windowMs = 0;
    double capturedFps = 0;
    double encodedFps = 0;
    size_t encodeSamples = 0;
    double encodeMsAvg = 0;
    double encodeMsP95 = 0;
    std::optional<double> hostInputToEncodeMs;
};

// One per session. Capture, encoder and controller can run on different threads.
// No allocation on the frame path and no lock held across encoding or pipe I/O.
class StreamStats
{
public:
    static int64_t nowUs();
    explicit StreamStats(int64_t startUs = nowUs()) : m_StartUs(startUs) {}

    void acquired(bool retaken = false, int accumulated = -1);
    void timeout();
    void skipped();
    void cadenceSkipped();
    void queueChanged(bool waiting, bool overflow = false);
    void input(int64_t receivedUs = nowUs());
    // freshCaptureUs is zero for repeats, pointer redraws and synthetic frames.
    void encoded(bool produced, int64_t startUs, int64_t endUs, int64_t freshCaptureUs);
    StreamReport take(int64_t now = nowUs());

private:
    std::mutex m_Mutex;
    StreamReport m_Report;
    int64_t m_StartUs;
    uint64_t m_LastCaptured = 0;
    uint64_t m_LastEncoded = 0;
    std::optional<int64_t> m_InputUs;
    std::array<int64_t, 512> m_EncodeUs{};
    size_t m_Next = 0;
};

} // namespace mw::native
