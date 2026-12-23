// SPDX-License-Identifier: GPL-3.0-or-later
#include "mw/native/StreamStats.h"

#include <algorithm>
#include <chrono>
#include <numeric>

namespace mw::native {

int64_t StreamStats::nowUs()
{
    using namespace std::chrono;
    return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count();
}

void StreamStats::acquired(bool retaken, int accumulated)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    if (retaken) ++m_Report.captureDuplicates;
    else ++m_Report.captured;
    if (accumulated >= 0)
        m_Report.captureMissed = m_Report.captureMissed.value_or(0) + std::max(0, accumulated - 1);
}

void StreamStats::timeout()
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    ++m_Report.captureTimeouts;
}

void StreamStats::skipped()
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    ++m_Report.preEncodeDrops;
}

void StreamStats::cadenceSkipped()
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    ++m_Report.preEncodeDrops;
    ++m_Report.cadenceSkips;
}

void StreamStats::queueChanged(bool waiting, bool overflow)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_Report.encoderQueueDepth = waiting ? 1 : 0;
    if (overflow) ++m_Report.encoderQueueOverflows;
}

void StreamStats::input(int64_t receivedUs)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    if (!m_InputUs) m_InputUs = receivedUs;
}

void StreamStats::encoded(bool produced, int64_t startUs, int64_t endUs, int64_t freshCaptureUs)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    if (!produced) {
        ++m_Report.encoderDrops;
        return;
    }
    ++m_Report.encoded;
    if (!freshCaptureUs) ++m_Report.encodedRepeats;
    if (endUs >= startUs) {
        m_EncodeUs[m_Next] = endUs - startUs;
        m_Next = (m_Next + 1) % m_EncodeUs.size();
        if (m_Report.encodeSamples < m_EncodeUs.size()) ++m_Report.encodeSamples;
    }
    if (m_InputUs && freshCaptureUs && freshCaptureUs >= *m_InputUs && endUs >= freshCaptureUs) {
        m_Report.hostInputToEncodeMs = (endUs - *m_InputUs) / 1000.0;
        m_InputUs.reset();
    }
}

StreamReport StreamStats::take(int64_t now)
{
    StreamReport report;
    decltype(m_EncodeUs) samples;
    {
        std::lock_guard<std::mutex> lock(m_Mutex);
        report = m_Report;
        report.windowMs = std::max<int64_t>(0, now - m_StartUs) / 1000.0;
        if (report.windowMs > 0) {
            report.capturedFps = (report.captured - m_LastCaptured) * 1000.0 / report.windowMs;
            report.encodedFps = (report.encoded - m_LastEncoded) * 1000.0 / report.windowMs;
        }
        m_StartUs = now;
        m_LastCaptured = report.captured;
        m_LastEncoded = report.encoded;
        std::copy_n(m_EncodeUs.begin(), report.encodeSamples, samples.begin());
        m_Next = m_Report.encodeSamples = 0;
        m_Report.hostInputToEncodeMs.reset();
    }
    if (report.encodeSamples) {
        const auto end = samples.begin() + report.encodeSamples;
        report.encodeMsAvg = std::accumulate(samples.begin(), end, 0.0) / report.encodeSamples / 1000;
        const auto p95 = samples.begin() + (95 * report.encodeSamples - 1) / 100;
        std::nth_element(samples.begin(), p95, end);
        report.encodeMsP95 = *p95 / 1000.0;
    }
    return report;
}

} // namespace mw::native
