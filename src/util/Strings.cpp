#include "util/Strings.hpp"

#include <stdx/string.h>

namespace cmk::str {

std::string trim(std::string_view s)
{
    return stdx::str::trim(s);
}

std::vector<std::string> split(std::string_view s, char delim, bool keep_empty)
{
    return stdx::str::split(s, delim, keep_empty);
}

std::string join(const std::vector<std::string>& parts, std::string_view delim)
{
    return stdx::str::join(parts, delim);
}

bool iequals(std::string_view a, std::string_view b)
{
    return stdx::str::iequals(a, b);
}

std::string replace_all(std::string_view s, std::string_view from, std::string_view to)
{
    return stdx::str::replace(s, from, to);
}

std::string normalize_line_endings(std::string_view s)
{
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r') {
            out.push_back('\n');
            if (i + 1 < s.size() && s[i + 1] == '\n') {
                ++i;
            }
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

}   // namespace cmk::str
