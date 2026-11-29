/**
 * @file Palette.h
 * @brief The demo's colours, chosen so a byte and a colour are the same thing.
 *
 * Two paths write pixels in this demo and they must agree:
 *
 *   - the road (F2) writes spans straight into the driver's framebuffer;
 *   - the HUD uses the engine's primitives, which resolve a `Color` through
 *     the PR32 palette and hand an RGB565 value to the same framebuffer.
 *
 * On ESP32 that framebuffer is 8bpp and stores **RGB332**, not palette
 * indices: `Renderer` narrows every colour with the same three-shift packing
 * the driver uses (R5-3, G6-3, B5-2). So the only way for a raw span and a
 * primitive to produce the same byte for the same colour is to pick colours
 * on the RGB332 grid. Every entry below is on it, which makes the narrowing
 * lossless and lets the probe compare a written byte against an expected one
 * with `==` instead of a tolerance.
 *
 * This file has no engine dependency on purpose: it is the half of the colour
 * contract that a bare host can test.
 */
#pragma once

#include <cstdint>

namespace f1::palette {

/// One colour, 8 bits per channel. Never used on the hot path.
struct Rgb {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
};

/**
 * @brief The roles this demo draws. Names, not numbers: a road colour that
 *        changes meaning has to change here first.
 */
enum class Role : std::uint8_t {
    Sky,          ///< Daytime sky above the horizon.
    Grass,        ///< Verge either side of the tarmac.
    Asphalt,      ///< The running surface.
    Kerb,         ///< The striped edge that marks the road boundary.
    CentreLine,   ///< The dashed lane divider.
    Ink,          ///< Text, HUD band and outlines.
    PlayerCar,    ///< The player's car (red, as the era's F1 cars were).
    RivalAmber,   ///< Rival car, first palette.
    RivalBlue,    ///< Rival car, second palette.
    RivalGreen,   ///< Rival car, third palette.
    HillFar,      ///< Distant ridge behind the road, hazier than the grass.
    HillNear,     ///< Nearer ridge, drawn over the foot of the far one.
    Count
};

inline constexpr int kRoleCount = static_cast<int>(Role::Count);

/**
 * @brief Every role, indexable by `Role`.
 *
 * The values sit exactly on the RGB332 grid: R and G on multiples of 255/7,
 * B on multiples of 85. That is a build-time property, asserted below.
 */
inline constexpr Rgb kRoles[kRoleCount] = {
    /* Sky         */ {73, 146, 255},
    /* Grass       */ {73, 182, 0},
    /* Asphalt     */ {109, 109, 85},
    /* Kerb        */ {36, 73, 170},
    /* CentreLine  */ {255, 255, 255},
    /* Ink         */ {0, 0, 0},
    /* PlayerCar   */ {219, 36, 0},
    /* RivalAmber  */ {255, 182, 0},
    /* RivalBlue   */ {36, 36, 170},
    /* RivalGreen  */ {36, 182, 85},
    /* HillFar     */ {36, 73, 85},
    /* HillNear    */ {36, 109, 85},
};

/// @brief The colour of a role.
[[nodiscard]] constexpr Rgb rgb(Role role) {
    return kRoles[static_cast<int>(role)];
}

/// @brief RGB565, the engine's and the native driver's format (R5 G6 B5).
[[nodiscard]] constexpr std::uint16_t toRgb565(Rgb colour) {
    return static_cast<std::uint16_t>(((colour.r & 0xF8u) << 8) |
                                      ((colour.g & 0xFCu) << 3) |
                                      (colour.b >> 3));
}

/**
 * @brief RGB332, the byte an 8bpp ESP32 framebuffer holds.
 *
 * The shift pattern is the engine's own (`packRgb565ToTftSprite8` in
 * Renderer.cpp): top 3 bits of red, top 3 of green, top 2 of blue. Taking the
 * bits straight from the 8-bit channel instead of from RGB565 is equivalent
 * for these colours and is checked by the host suite.
 */
[[nodiscard]] constexpr std::uint8_t toRgb332(Rgb colour) {
    return static_cast<std::uint8_t>((colour.r & 0xE0u) |
                                     ((colour.g & 0xE0u) >> 3) |
                                     (colour.b >> 6));
}

/// @brief One 3-bit channel index (0..7) expanded back to 8 bits.
[[nodiscard]] constexpr std::uint8_t expand3(std::uint8_t index) {
    return static_cast<std::uint8_t>((index * 255u + 3u) / 7u);
}

/// @brief One 2-bit channel index (0..3) expanded back to 8 bits.
[[nodiscard]] constexpr std::uint8_t expand2(std::uint8_t index) {
    return static_cast<std::uint8_t>(index * 85u);
}

/// @brief The colour an RGB332 byte stands for, on the same grid.
[[nodiscard]] constexpr Rgb fromRgb332(std::uint8_t packed) {
    return Rgb{expand3(static_cast<std::uint8_t>((packed >> 5) & 0x07u)),
               expand3(static_cast<std::uint8_t>((packed >> 2) & 0x07u)),
               expand2(static_cast<std::uint8_t>(packed & 0x03u))};
}

/// @brief True when narrowing this colour to RGB332 loses nothing.
[[nodiscard]] constexpr bool isRgb332Exact(Rgb colour) {
    const Rgb back = fromRgb332(toRgb332(colour));
    return back.r == colour.r && back.g == colour.g && back.b == colour.b;
}

// Build-time enforcement, not a convention: an off-grid colour would make a
// raw span and an engine primitive differ by one or two levels, which is the
// exact class of bug the probe exists to catch and which nobody would see on
// a photograph of the panel.
constexpr bool allRolesAreRgb332Exact() {
    for (int i = 0; i < kRoleCount; ++i) {
        if (!isRgb332Exact(kRoles[i])) {
            return false;
        }
    }
    return true;
}
static_assert(allRolesAreRgb332Exact(),
              "every palette role must survive RGB332 unchanged");

} // namespace f1::palette
