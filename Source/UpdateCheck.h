#pragma once
// Version numbers for the standalone app's "is there a newer release?" check. JUCE-free, so the tests can cover it.
#include <array>
#include <string>

namespace c8
{
// "v1.2.10" or "1.2.10-beta" -> { 1, 2, 10 }. Returns false for anything that doesn't start with a number (a "dev" build, for example).
inline bool parseVersion (const std::string& text, std::array<int, 3>& out)
{
    out = { 0, 0, 0 };
    size_t i = 0;
    while (i < text.size() && (text[i] == 'v' || text[i] == 'V' || text[i] == ' ')) ++i;
    if (i >= text.size() || text[i] < '0' || text[i] > '9') return false;
    for (int part = 0; part < 3; ++part)
    {
        int v = 0; bool any = false;
        while (i < text.size() && text[i] >= '0' && text[i] <= '9' && v < 100000) { v = v * 10 + (text[i] - '0'); ++i; any = true; }
        if (! any) break;
        out[(size_t) part] = v;
        if (i < text.size() && text[i] == '.') ++i; else break;
    }
    return true;
}

// true when `latest` is a higher version than `current`; false if either one isn't a version number
inline bool isNewerVersion (const std::string& latest, const std::string& current)
{
    std::array<int, 3> a {}, b {};
    if (! parseVersion (latest, a) || ! parseVersion (current, b)) return false;
    return a > b;
}
} // namespace c8
