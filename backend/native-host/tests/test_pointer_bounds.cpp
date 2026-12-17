/*
 * MoonlightWeb — native capture & encoding engine, test suite.
 * Copyright (C) 2026 Bruno Martin <brunoocto@gmail.com>. GPLv3.
 */
#include "native_test_framework.h"

#include "input/PointerBounds.h"

using namespace mw::native::input;

// What keeps the host's pointer on the display the viewer is streaming. A
// relative move that crossed the border would put the pointer on a screen the
// viewer cannot see.

void run_pointer_bounds_tests()
{
    SECTION("Pointer bounds — the pointer stays on the streamed display");

    int dx = 0;
    int dy = 0;
    int64_t x = 0;
    int64_t y = 0;
    const PointerBounds main{0, 0, 1920, 1080};

    // Inside: the move is untouched.
    clampMove(main, 100, 100, 30, -20, dx, dy);
    CHECK_EQ(dx, 30);
    CHECK_EQ(dy, -20);

    // Pushed through the right edge: stops on the last column, not on the neighbour at 1920.
    clampMove(main, 1900, 500, 400, 0, dx, dy);
    CHECK_EQ(dx, 19);
    CHECK_EQ(dy, 0);

    // Through the left and top edges of a display that sits right of another one.
    const PointerBounds second{1920, 0, 3840, 1080};
    clampMove(second, 1930, 10, -500, -500, dx, dy);
    CHECK_EQ(dx, -10);
    CHECK_EQ(dy, -10);

    // A wall is slid along: only the blocked axis is cut.
    clampMove(main, 1919, 500, 50, 25, dx, dy);
    CHECK_EQ(dx, 0);
    CHECK_EQ(dy, 25);

    // A pointer that starts on the neighbour is measured from the nearest point inside.
    clampMove(main, 2500, 400, 10, 0, dx, dy);
    CHECK_EQ(dx, 0);
    CHECK_EQ(dy, 0);
    clampMove(main, 2500, 400, -10, 5, dx, dy);
    CHECK_EQ(dx, -10);
    CHECK_EQ(dy, 5);

    // Negative coordinates (a display left of the primary one) are ordinary.
    const PointerBounds left{-1920, -100, 0, 980};
    clampMove(left, -5, 900, 100, 200, dx, dy);
    CHECK_EQ(dx, 4);
    CHECK_EQ(dy, 79);

    // No rectangle yet: nothing is cut and nothing is claimed to be outside.
    clampMove(PointerBounds{}, 10, 10, 77, -33, dx, dy);
    CHECK_EQ(dx, 77);
    CHECK_EQ(dy, -33);
    CHECK(!needsReturn(PointerBounds{}, 5000, 5000));

    // The far edge is exclusive, as everywhere else.
    CHECK(!needsReturn(main, 1919, 1079));
    CHECK(needsReturn(main, 1920, 1079));
    CHECK(needsReturn(main, -1, 0));

    clampPoint(main, 4000, -50, x, y);
    CHECK_EQ(x, 1919);
    CHECK_EQ(y, 0);

    // The start of a stream may bring the pointer in; a display switch never does.
    CHECK(recentreAtStart(false, false));
    CHECK(!recentreAtStart(false, true));
    CHECK(!recentreAtStart(true, false));
}
