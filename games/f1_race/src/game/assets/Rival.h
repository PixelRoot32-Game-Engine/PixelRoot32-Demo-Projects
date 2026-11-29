/**
 * @file Rival.h
 * @brief The rivals' cars: five sizes, three colours.
 *
 * The five sizes come from `tools/art_rivals.py`, which samples down the one car
 * the ROM draws; the three colours are here, because they are descriptors rather
 * than pixels. One frame and three palettes is how the field gets distinct cars
 * out of five pictures: the red, light orange and dark blue slots repaint the
 * same body, which is exactly what the NES does with its four sprite
 * subpalettes.
 *
 * Those three are the original's field colours, not a chosen set: the demo's
 * rivals have to read as the same traffic the reference shows. The names stay
 * positional (palette 0, 1, 2 in `Traffic`) -- a rival's colour is an index the
 * traffic rules own, and the table here only says what each index paints.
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

/// Slots named by the art tool: 0 transparent, 1 dark, 2 livery, 3 light -- the
/// NES sprite subpalette shape. The three rivals are the ROM's other sprite
/// subpalettes: `$12` blue, `$27` peach and `$16` red over the same dark and
/// light slots.
inline constexpr Color kRivalRed[4] = {Color::Black, Color::Black, Color::Red,
                                      Color::White};
/// Light orange: the engine's `Orange` is exactly that shade, not the dark one.
inline constexpr Color kRivalOrange[4] = {Color::Black, Color::Black, Color::Orange,
                                         Color::White};
/// Dark blue. `Navy` would be the literal match, but PR32's `Navy` is #1B1F3B,
/// which narrows to black on the RGB332 frame: the car would lose its body
/// against its own tyres. `Blue` is the darkest blue that survives the narrowing
/// and still reads as blue on the tarmac.
inline constexpr Color kRivalBlue[4] = {Color::Black, Color::Black, Color::Blue,
                                       Color::White};

inline constexpr Sprite4bpp kRivalSprites[Traffic::kPalettes][rival::kTierCount] = {
    {
        {generated::kRival0, kRivalRed, generated::kRivalWidth[0],
         generated::kRivalHeight[0], 4},
        {generated::kRival1, kRivalRed, generated::kRivalWidth[1],
         generated::kRivalHeight[1], 4},
        {generated::kRival2, kRivalRed, generated::kRivalWidth[2],
         generated::kRivalHeight[2], 4},
        {generated::kRival3, kRivalRed, generated::kRivalWidth[3],
         generated::kRivalHeight[3], 4},
        {generated::kRival4, kRivalRed, generated::kRivalWidth[4],
         generated::kRivalHeight[4], 4},
    },
    {
        {generated::kRival0, kRivalOrange, generated::kRivalWidth[0],
         generated::kRivalHeight[0], 4},
        {generated::kRival1, kRivalOrange, generated::kRivalWidth[1],
         generated::kRivalHeight[1], 4},
        {generated::kRival2, kRivalOrange, generated::kRivalWidth[2],
         generated::kRivalHeight[2], 4},
        {generated::kRival3, kRivalOrange, generated::kRivalWidth[3],
         generated::kRivalHeight[3], 4},
        {generated::kRival4, kRivalOrange, generated::kRivalWidth[4],
         generated::kRivalHeight[4], 4},
    },
    {
        {generated::kRival0, kRivalBlue, generated::kRivalWidth[0],
         generated::kRivalHeight[0], 4},
        {generated::kRival1, kRivalBlue, generated::kRivalWidth[1],
         generated::kRivalHeight[1], 4},
        {generated::kRival2, kRivalBlue, generated::kRivalWidth[2],
         generated::kRivalHeight[2], 4},
        {generated::kRival3, kRivalBlue, generated::kRivalWidth[3],
         generated::kRivalHeight[3], 4},
        {generated::kRival4, kRivalBlue, generated::kRivalWidth[4],
         generated::kRivalHeight[4], 4},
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
