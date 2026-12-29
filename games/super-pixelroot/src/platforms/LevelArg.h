#pragma once

#include "rules/Levels.h"

namespace superpixelroot::platform {

/// Parses a --level argument: "W-L" or "WL" (world 1..8, level 1..4), plus
/// the legacy single digit "1".."4" for 1-1..1-4.
inline bool parseLevelId(const char* text, rules::LevelId& out) {
    if (text == nullptr || text[0] == '\0') return false;
    auto digit = [](char c) { return (c >= '0' && c <= '9') ? c - '0' : -1; };
    int world = -1;
    int level = -1;
    if (text[1] == '-' && text[2] != '\0' && text[3] == '\0') {
        world = digit(text[0]);
        level = digit(text[2]);
    } else if (text[1] != '\0' && text[2] == '\0') {
        world = digit(text[0]);
        level = digit(text[1]);
    } else if (text[1] == '\0' && text[0] >= '1' && text[0] <= '4') {
        out = static_cast<rules::LevelId>(text[0] - '1');
        return true;
    } else {
        return false;
    }
    if (world < 1 || world > 8 || level < 1 || level > 4) return false;
    out = static_cast<rules::LevelId>((world - 1) * 4 + (level - 1));
    return true;
}

}  // namespace superpixelroot::platform
