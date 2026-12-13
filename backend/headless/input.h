// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <mw/native/InputEvent.h>
#include <sstream>
#include <string>

namespace remote {
enum class Access { View, User, Full };

// A closed vocabulary. No native event type, shell command or config from the viewer.
inline bool decode(Access access, const std::string& line, mw::native::InputEvent& event)
{
    if (access == Access::View || line.size() > 64) return false;
    using Type = mw::native::InputEvent::Type;
    std::istringstream in(line);
    std::string op;
    int a, b;
    if (!(in >> op)) return false;
    if (op == "attention" && access == Access::Full) {
        event.type = Type::SecureAttention;
    } else if (!(in >> a)) {
        return false;
    } else if ((op == "down" || op == "up") && a >= 8 && a <= 254) {
        event.type = op == "down" ? Type::KeyDown : Type::KeyUp;
        event.keyCode = static_cast<int16_t>(a);
    } else if ((op == "press" || op == "release") && a >= 1 && a <= 5) {
        event.type = op == "press" ? Type::MouseButtonDown : Type::MouseButtonUp;
        event.button = a;
    } else if (op == "wheel" && a >= -1200 && a <= 1200) {
        event.type = Type::MouseScrollVertical;
        event.scrollAmount = static_cast<int16_t>(a);
    } else if (op == "move" && (in >> b) && a >= 0 && a <= 10000 && b >= 0 && b <= 10000) {
        event.type = Type::MouseMoveAbsolute;
        event.referenceWidth = event.referenceHeight = 10001;
        event.positionX = static_cast<int16_t>(a);
        event.positionY = static_cast<int16_t>(b);
    } else if (op == "relative" && (in >> b) && a >= -32767 && a <= 32767 && b >= -32767 && b <= 32767) {
        event.type = Type::MouseMoveRelative;
        event.deltaX = static_cast<int16_t>(a);
        event.deltaY = static_cast<int16_t>(b);
    } else {
        return false;
    }
    return (in >> std::ws).eof();
}
} // namespace remote
