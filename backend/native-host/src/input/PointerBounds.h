// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstdint>

namespace mw::native::input {

/// Where the host's pointer may go while a viewer steers it: the rectangle of
/// the display it is streaming (right and bottom exclusive, as DesktopRect).
/// Pure integers, so a test can drive it without a display.
struct PointerBounds
{
    int64_t left = 0;
    int64_t top = 0;
    int64_t right = 0;
    int64_t bottom = 0;

    bool valid() const { return right > left && bottom > top; }
    bool contains(int64_t x, int64_t y) const { return x >= left && x < right && y >= top && y < bottom; }
};

/// The nearest point of `bounds` to (x, y). An invalid rectangle leaves the point as it is.
inline void clampPoint(const PointerBounds& bounds, int64_t x, int64_t y, int64_t& outX, int64_t& outY)
{
    outX = x;
    outY = y;
    if (!bounds.valid()) return;
    outX = std::clamp<int64_t>(x, bounds.left, bounds.right - 1);
    outY = std::clamp<int64_t>(y, bounds.top, bounds.bottom - 1);
}

/// A relative move from (x, y) by (dx, dy), cut so the pointer stops at the
/// display's edge instead of crossing onto the neighbouring screen. Each axis
/// is cut alone, so pushing into a wall still slides along it. A pointer that
/// starts outside is first taken to the nearest point inside, and the move is
/// measured from there.
inline void clampMove(const PointerBounds& bounds, int64_t x, int64_t y, int dx, int dy, int& outDx, int& outDy)
{
    outDx = dx;
    outDy = dy;
    if (!bounds.valid()) return;
    int64_t fromX = 0;
    int64_t fromY = 0;
    clampPoint(bounds, x, y, fromX, fromY);
    int64_t toX = 0;
    int64_t toY = 0;
    clampPoint(bounds, fromX + dx, fromY + dy, toX, toY);
    outDx = static_cast<int>(toX - fromX);
    outDy = static_cast<int>(toY - fromY);
}

/// Whether the pointer a move left at (x, y) must be put back: it is on the
/// streamed display's neighbour. `x` and `y` are where Windows says it is.
inline bool needsReturn(const PointerBounds& bounds, int64_t x, int64_t y)
{
    return bounds.valid() && !bounds.contains(x, y);
}

/// Whether a session that has just started may pull a pointer it draws itself onto its display.
/// Only the session that opens a stream does: a session that replaces another, because the viewer
/// chose another display, leaves the host's pointer where it is.
inline bool recentreAtStart(bool done, bool keepPointer)
{
    return !done && !keepPointer;
}

} // namespace mw::native::input
