/**
 * @file Car.h
 * @brief The player's car: three 4bpp frames and the palette they index.
 *
 * The frames come from `tools/art_car.py`, which owns the ASCII art; this file
 * is the engine-facing half -- the descriptors and the colours -- so the
 * generated header stays free of engine types and can sit in `generated/` with
 * the circuits.
 *
 * The drawing follows the reference screenshot: a white rear wing over black
 * endplates, the black air intake and cockpit beneath it, a red engine cover
 * with a white stripe down the middle, and two black tyres with grey rims. The
 * palette below is the six inks that drawing spends, unchanged since the F5
 * asset pass because the six are what make the car readable at 32x22: `DarkRed`
 * separates the flanks from the tyres where black alone would not.
 *
 * Palette index 0 is the transparent one: the blitter skips it, which is what
 * lets the road show through the gap under the wing. Every other slot is an
 * engine `Color`, so the car goes through the same RGB332 narrowing as the rest
 * of the frame and needs no palette of its own beyond these five entries.
 */
#pragma once

#include <graphics/Renderer.h>

#include "generated/car.h"

namespace f1::assets {

using pixelroot32::graphics::Color;
using pixelroot32::graphics::Sprite4bpp;

/// Slots named by the art tool: 0 transparent, 1 dark, 2 livery, 3 light. That is
/// the NES sprite subpalette shape -- one dark slot, one body slot, one highlight
/// -- which is why the player and the rivals share the frames and differ only
/// here. The player's livery is the ROM's subpalette 4 body, `$16`.
inline constexpr Color kCarPalette[4] = {
    Color::Black,  // 0: never drawn, the blitter treats 0 as transparent
    Color::Black,  // 1: tyres, endplates, outlines ($0F)
    Color::Red,    // 2: livery ($16)
    Color::White,  // 3: wing, cockpit highlight ($30)
};

inline constexpr Sprite4bpp kCarCentre{generated::kCarCentre, kCarPalette,
                                       generated::kCarWidth, generated::kCarHeight, 5};
inline constexpr Sprite4bpp kCarLeft{generated::kCarLeft, kCarPalette,
                                     generated::kCarWidth, generated::kCarHeight, 5};
inline constexpr Sprite4bpp kCarRight{generated::kCarRight, kCarPalette,
                                      generated::kCarWidth, generated::kCarHeight, 5};

} // namespace f1::assets
