#include "input.h"
using namespace remote;
int main()
{
    mw::native::InputEvent e;
    for (const auto line : {"move 0 10000", "relative -12 0", "down 65", "up 65", "press 1", "release 1", "wheel -120"})
        if (decode(Access::View, line, e) || !decode(Access::User, line, e) || !decode(Access::Full, line, e)) return 1;
    if (!decode(Access::Full, "attention", e) || decode(Access::User, "attention", e) ||
        decode(Access::View, "attention", e)) return 2;
    for (const auto line : {"down 300", "move -1 1", "press 6", "down 13\nattention", "config full", "wheel 5000"})
        if (decode(Access::Full, line, e)) return 3;
}
