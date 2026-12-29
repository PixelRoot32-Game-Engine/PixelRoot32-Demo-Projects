#pragma once

#include <cmath>
#include <cstdint>

#include <graphics/Color.h>
#include <math/Scalar.h>

#include "rules/Levels.h"

namespace superpixelroot::palette {

using pixelroot32::graphics::Color;
using pixelroot32::math::Scalar;

// Palette-relative colours. kSpritePalette orders its entries by sorted RGB,
// so these indices resolve to the style palette (see _ref/tools/STYLE_SPEC.md).
constexpr Color kColBlack = static_cast<Color>(0);      // #000000
constexpr Color kColGreenDark = static_cast<Color>(2);   // #2C6335
constexpr Color kColCharcoal = static_cast<Color>(3);   // #3A3634
constexpr Color kColGreen = static_cast<Color>(6);       // #4ECA64
constexpr Color kColGray = static_cast<Color>(7);       // #868686 (gray mid)
constexpr Color kColBrown = static_cast<Color>(8);       // #8A6947
constexpr Color kColMaroon = static_cast<Color>(9);      // #8C2543
constexpr Color kColCrimson = static_cast<Color>(10);    // #BE2856
constexpr Color kColRed = static_cast<Color>(11);       // #CD2F50
constexpr Color kColOrange = static_cast<Color>(12);    // #E76F48
constexpr Color kColSkin = static_cast<Color>(13);      // #F6D7AA
constexpr Color kColYellow = static_cast<Color>(14);    // #FBCD1E
constexpr Color kColWhite = static_cast<Color>(15);     // #FFFFFF

// Overworld sky: raw RGB565 fill behind the tilemap (blank cells are
// transparent).  Deep sky blue #3568D8, darker than the NES #5C94FC so the
// white clouds keep contrast.  Not part of the 15-colour sprite palette, so it
// is drawn with drawFilledRectangleW instead of a Color index.
constexpr uint16_t kColSkyBlue = 0x335B;               // RGB(53, 104, 216)

/// Converts a math Scalar to float (Scalar is float or Fixed16).
inline float sc(Scalar v) {
    return static_cast<float>(v);
}

/// Rounds to the nearest integer for render-time pixel coordinates.
inline int rnd(float v) {
    return static_cast<int>(std::floor(v + 0.5f));
}

/// Tests one bit of a packed per-cell mask.
inline bool maskBit(const uint8_t* mask, int index) {
    return (mask[index >> 3] & static_cast<uint8_t>(1u << (index & 7))) != 0;
}

/// Sets one bit of a packed per-cell mask.
inline void setMaskBit(uint8_t* mask, int index) {
    mask[index >> 3] |= static_cast<uint8_t>(1u << (index & 7));
}

// Overworld, athletic and underwater rooms show the sky/water blue backdrop
// (SMB1 water palette background); underground and castle rooms keep the
// black backdrop.
inline bool isSkyTheme(rules::RoomTheme theme) {
    return theme == rules::RoomTheme::Overworld ||
           theme == rules::RoomTheme::Athletic ||
           theme == rules::RoomTheme::Underwater;
}

}  // namespace superpixelroot::palette
