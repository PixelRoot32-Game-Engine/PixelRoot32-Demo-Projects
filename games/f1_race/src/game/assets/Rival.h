/**
 * @file Rival.h
 * @brief The rivals' cars: five sizes, three colours.
 *
 * The five sizes come from `tools/art_rivals.py`; the three colours are here,
 * because they are descriptors rather than pixels. One frame and three palettes
 * is how the field gets six distinct cars out of five pictures: the amber, blue
 * and green slots repaint the same body.
 *
 * Index 0 is transparency, so every palette spends its first slot on `Black` and
 * its body on slot 1 -- the same scheme `Car.h` uses, which is what lets the
 * blitter treat both kinds of car identically.
 */
#pragma once

#include <graphics/Renderer.h>

#include "game/rules/RivalTiers.h"
#include "game/rules/Traffic.h"
#include "generated/rivals.h"

namespace f1::assets {

using pixelroot32::graphics::Color;
using pixelroot32::graphics::Sprite4bpp;

/// Slots named by the art tool: 0 transparent, 1 body, 2 wing, 3 tyres, 4 cockpit.
inline constexpr Color kRivalAmber[5] = {Color::Black, Color::Orange, Color::White,
                                         Color::Black, Color::Gray};
inline constexpr Color kRivalBlue[5] = {Color::Black, Color::Blue, Color::White,
                                        Color::Black, Color::Gray};
inline constexpr Color kRivalGreen[5] = {Color::Black, Color::Green, Color::White,
                                         Color::Black, Color::Gray};

inline constexpr Sprite4bpp kRivalSprites[Traffic::kPalettes][rival::kTierCount] = {
    {
        {generated::kRival0, kRivalAmber, generated::kRivalWidth[0],
         generated::kRivalHeight[0], 5},
        {generated::kRival1, kRivalAmber, generated::kRivalWidth[1],
         generated::kRivalHeight[1], 5},
        {generated::kRival2, kRivalAmber, generated::kRivalWidth[2],
         generated::kRivalHeight[2], 5},
        {generated::kRival3, kRivalAmber, generated::kRivalWidth[3],
         generated::kRivalHeight[3], 5},
        {generated::kRival4, kRivalAmber, generated::kRivalWidth[4],
         generated::kRivalHeight[4], 5},
    },
    {
        {generated::kRival0, kRivalBlue, generated::kRivalWidth[0], generated::kRivalHeight[0],
         5},
        {generated::kRival1, kRivalBlue, generated::kRivalWidth[1], generated::kRivalHeight[1],
         5},
        {generated::kRival2, kRivalBlue, generated::kRivalWidth[2], generated::kRivalHeight[2],
         5},
        {generated::kRival3, kRivalBlue, generated::kRivalWidth[3], generated::kRivalHeight[3],
         5},
        {generated::kRival4, kRivalBlue, generated::kRivalWidth[4], generated::kRivalHeight[4],
         5},
    },
    {
        {generated::kRival0, kRivalGreen, generated::kRivalWidth[0],
         generated::kRivalHeight[0], 5},
        {generated::kRival1, kRivalGreen, generated::kRivalWidth[1],
         generated::kRivalHeight[1], 5},
        {generated::kRival2, kRivalGreen, generated::kRivalWidth[2],
         generated::kRivalHeight[2], 5},
        {generated::kRival3, kRivalGreen, generated::kRivalWidth[3],
         generated::kRivalHeight[3], 5},
        {generated::kRival4, kRivalGreen, generated::kRivalWidth[4],
         generated::kRivalHeight[4], 5},
    },
};

/// @brief The sprite for a rival's colour and the row it was placed on.
///
/// Clamped rather than asserted: a palette or tier out of range is a bug in the
/// caller, but the frame is already being drawn by the time anyone could see an
/// assert on a panel, and the wrong colour is better than no car.
[[nodiscard]] constexpr const Sprite4bpp& rivalSprite(int palette, int tier) {
    const int p = palette < 0 ? 0 : (palette >= Traffic::kPalettes ? Traffic::kPalettes - 1 : palette);
    const int t = tier < 0 ? 0 : (tier >= rival::kTierCount ? rival::kTierCount - 1 : tier);
    return kRivalSprites[p][t];
}

} // namespace f1::assets
