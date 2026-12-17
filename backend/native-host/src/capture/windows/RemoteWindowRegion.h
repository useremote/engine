// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../CaptureTypes.h"
#include "DisplayRotation.h"
#include <algorithm>
#include <vector>

namespace mw::native::capture {

inline DesktopRect intersect(const DesktopRect& a, const DesktopRect& b)
{
    return {std::max(a.left, b.left), std::max(a.top, b.top),
            std::min(a.right, b.right), std::min(a.bottom, b.bottom)};
}

inline bool insideProtectedWindow(const std::vector<DesktopRect>& windows, int64_t x, int64_t y)
{
    return std::any_of(windows.begin(), windows.end(), [=](const DesktopRect& rect) {
        return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
    });
}

// Clip in upright desktop coordinates before mapping the pixels into the capture texture.
inline DesktopRect textureRegion(const DesktopRect& window, const DesktopRect& display, int turn)
{
    const DesktopRect clipped = intersect(window, display);
    if (!clipped.valid()) return {};
    int x1, y1, x2, y2;
    panelTexel(clipped.left - display.left, clipped.top - display.top,
               display.width(), display.height(), turn, x1, y1);
    panelTexel(clipped.right - display.left - 1, clipped.bottom - display.top - 1,
               display.width(), display.height(), turn, x2, y2);
    return {std::min(x1, x2), std::min(y1, y2), std::max(x1, x2) + 1, std::max(y1, y2) + 1};
}

} // namespace mw::native::capture
