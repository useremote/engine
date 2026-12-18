// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "line.h"
#include <mw/native/InputEvent.h>
#include <sstream>
#include <string>

namespace remote {
// Elevated is Control plus elevated keys (Ctrl+Alt+Del, elevated windows) without Full's other powers.
enum class Access { View, User, Elevated, Full };

// One finger per line: touch <down|move|up|cancel> <id 0..9> <x 0..10000> <y 0..10000> [pressure 0..1024].
// x and y are the absolute mouse path's units; pressure 0 or absent means unknown.
// The native host tracks the contacts (TouchTrack) and gates each one like a click.
inline bool decodeTouch(std::istream& in, mw::native::InputEvent& event)
{
    using Phase = mw::native::InputEvent::TouchPhase;
    std::string phase;
    int id, x, y, pressure = 0;
    if (!readFields(in, phase, id, x, y)) return false;
    if (!(in >> std::ws).eof() && !readField(in, pressure)) return false;
    if (id < 0 || id >= mw::native::InputEvent::kTouchContacts || x < 0 || x > 10000 || y < 0 || y > 10000 ||
        pressure < 0 || pressure > 1024) return false;
    auto& point = event.touches[0];
    if (phase == "down") point.phase = Phase::Down;
    else if (phase == "move") point.phase = Phase::Move;
    else if (phase == "up") point.phase = Phase::Up;
    else if (phase == "cancel") point.phase = Phase::Cancel;
    else return false;
    event.type = mw::native::InputEvent::Type::Touch;
    event.touchCount = 1;
    point.id = static_cast<uint8_t>(id);
    point.x = x / 10000.0f;
    point.y = y / 10000.0f;
    point.pressure = pressure / 1024.0f;
    return true;
}

// A closed vocabulary. No native event type, shell command or config from the viewer.
inline bool decode(Access access, const std::string& line, mw::native::InputEvent& event)
{
    if (access == Access::View || line.size() > kCommandLineLimit) return false;
    using Type = mw::native::InputEvent::Type;
    std::istringstream in(line);
    std::string op;
    int a, b;
    if (!(in >> op)) return false;
    if (op == "attention" && (access == Access::Full || access == Access::Elevated)) {
        event.type = Type::SecureAttention;
    } else if (op == "touch") {
        if (!decodeTouch(in, event)) return false;
    } else if (!readField(in, a)) {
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
    } else if (op == "move" && readField(in, b) && a >= 0 && a <= 10000 && b >= 0 && b <= 10000) {
        event.type = Type::MouseMoveAbsolute;
        event.referenceWidth = event.referenceHeight = 10001;
        event.positionX = static_cast<int16_t>(a);
        event.positionY = static_cast<int16_t>(b);
    } else if (op == "relative" && readField(in, b) && a >= -32767 && a <= 32767 && b >= -32767 && b <= 32767) {
        event.type = Type::MouseMoveRelative;
        event.deltaX = static_cast<int16_t>(a);
        event.deltaY = static_cast<int16_t>(b);
    } else {
        return false;
    }
    return (in >> std::ws).eof();
}
} // namespace remote
