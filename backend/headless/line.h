// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <charconv>
#include <istream>
#include <string>

namespace remote {
constexpr size_t kCommandLineLimit = 64;
constexpr size_t kSettingsLineLimit = 1024; // The host's settings limit.

enum class LineResult { Read, TooLong, End };

// Only a complete line is a command. Leave an oversized line's remainder
// unread so the caller can either reject startup or discard the command.
inline LineResult readLine(std::istream& input, std::string& line, size_t limit)
{
    line.clear();
    for (int byte; (byte = input.get()) != std::char_traits<char>::eof();) {
        if (byte == '\n') return LineResult::Read;
        if (line.size() == limit) return LineResult::TooLong;
        line.push_back(static_cast<char>(byte));
    }
    return LineResult::End;
}

inline bool readField(std::istream& input, std::string& value)
{
    return static_cast<bool>(input >> value);
}

inline bool readField(std::istream& input, int& value)
{
    std::string token;
    if (!readField(input, token)) return false;
    const auto end = token.data() + token.size();
    const auto parsed = std::from_chars(token.data(), end, value);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}

inline bool readField(std::istream& input, bool& value)
{
    std::string token;
    if (!readField(input, token) || (token != "0" && token != "1")) return false;
    value = token == "1";
    return true;
}

template<class... Fields>
bool readFields(std::istream& input, Fields&... values)
{
    return (readField(input, values) && ...);
}
} // namespace remote
