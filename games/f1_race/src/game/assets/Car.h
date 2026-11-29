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

/// Slots named by the art tool: 0 transparent, 1 body, 2 wing, 3 tyres,
/// 4 body shadow, 5 rims and the wing's stripe.
inline constexpr Color kCarPalette[6] = {
    Color::Black,    // 0: never drawn, the blitter treats 0 as transparent
    Color::Red,      // 1: body
    Color::White,    // 2: rear wing and endplates
    Color::Black,    // 3: tyres, intake and cockpit
    Color::DarkRed,  // 4: the shadow under the wing and along the flanks
    Color::Gray,     // 5: wheel rims and the wing's stripe
};

inline constexpr Sprite4bpp kCarCentre{generated::kCarCentre, kCarPalette,
                                       generated::kCarWidth, generated::kCarHeight, 5};
inline constexpr Sprite4bpp kCarLeft{generated::kCarLeft, kCarPalette,
                                     generated::kCarWidth, generated::kCarHeight, 5};
inline constexpr Sprite4bpp kCarRight{generated::kCarRight, kCarPalette,
                                      generated::kCarWidth, generated::kCarHeight, 5};

} // namespace f1::assets
