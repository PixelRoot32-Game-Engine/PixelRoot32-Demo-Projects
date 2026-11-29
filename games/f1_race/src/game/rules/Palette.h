/**
 * @file Palette.h
 * @brief The demo's colours, taken from the NES source data and quantised to a byte.
 *
 * Two paths write pixels in this demo and they must agree:
 *
 *   - the road, the HUD and the title write spans straight into the driver's
 *     framebuffer;
 *   - sprites use the engine's primitives, which resolve a `Color` through the
 *     PR32 palette and hand an RGB565 value to the same framebuffer.
 *
 * On ESP32 that framebuffer is 8bpp and stores **RGB332**: `Renderer` narrows
 * every colour with the same three-shift packing the driver uses (R5-3, G6-3,
 * B5-2). So the only way for a raw span and a primitive to produce the same byte
 * for the same colour is to pick colours on the RGB332 grid. Every entry below is
 * on it, which makes the narrowing lossless.
 *
 * The values are not chosen by eye. Each one is an **NES colour code** — the byte
 * the original F-1 Race writes to PPU palette RAM — turned into RGB by the 2C02
 * reference table below and then snapped to the nearest RGB332 triple. The code
 * stays in the table, so a reviewer can check the demo against the ROM dump
 * without trusting a screenshot. `tools/nes_palette.py` regenerates the numbers.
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

// ---------------------------------------------------------------------------
// NES reference palette
// ---------------------------------------------------------------------------

/// @brief One 3-bit channel index (0..7) expanded back to 8 bits.
[[nodiscard]] constexpr std::uint8_t expand3(std::uint8_t index) {
    return static_cast<std::uint8_t>((index * 255u + 3u) / 7u);
}

/// @brief One 2-bit channel index (0..3) expanded back to 8 bits.
[[nodiscard]] constexpr std::uint8_t expand2(std::uint8_t index) {
    return static_cast<std::uint8_t>(index * 85u);
}

/**
 * @brief The 2C02 measurement palette: NES colour code -> RGB.
 *
 * Codes 0x0D-0x0F, 0x1D-0x1F, 0x2E-0x2F and 0x3E-0x3F are the blacker-than-black
 * entries; they resolve to the same RGB here because the demo has no intensity
 * variation to spend on them.
 */
inline constexpr Rgb kNesRgb[64] = {
    {0x7C, 0x7C, 0x7C}, {0x00, 0x00, 0xFC}, {0x00, 0x00, 0xBC}, {0x44, 0x28, 0xBC},
    {0x94, 0x00, 0x84}, {0xA8, 0x00, 0x20}, {0xA8, 0x10, 0x00}, {0x88, 0x14, 0x00},
    {0x50, 0x30, 0x00}, {0x00, 0x78, 0x00}, {0x00, 0x68, 0x00}, {0x00, 0x58, 0x00},
    {0x00, 0x40, 0x58}, {0x00, 0x00, 0x00}, {0x00, 0x00, 0x00}, {0x00, 0x00, 0x00},
    {0xBC, 0xBC, 0xBC}, {0x00, 0x78, 0xF8}, {0x00, 0x58, 0xF8}, {0x68, 0x44, 0xFC},
    {0xD8, 0x00, 0xCC}, {0xE4, 0x00, 0x58}, {0xF8, 0x38, 0x00}, {0xE4, 0x5C, 0x10},
    {0xAC, 0x7C, 0x00}, {0x00, 0xB8, 0x00}, {0x00, 0xA8, 0x00}, {0x00, 0xA8, 0x44},
    {0x00, 0x88, 0x88}, {0x00, 0x00, 0x00}, {0x00, 0x00, 0x00}, {0x00, 0x00, 0x00},
    {0xF8, 0xF8, 0xF8}, {0x3C, 0xBC, 0xFC}, {0x68, 0x88, 0xFC}, {0x98, 0x78, 0xF8},
    {0xF8, 0x78, 0xF8}, {0xF8, 0x58, 0x98}, {0xF8, 0x78, 0x58}, {0xFC, 0xA0, 0x44},
    {0xF8, 0xB8, 0x00}, {0xB8, 0xF8, 0x18}, {0x58, 0xD8, 0x54}, {0x58, 0xF8, 0x98},
    {0x00, 0xE8, 0xD8}, {0x78, 0x78, 0x78}, {0x00, 0x00, 0x00}, {0x00, 0x00, 0x00},
    {0xFC, 0xFC, 0xFC}, {0xA4, 0xE4, 0xFC}, {0xB8, 0xB8, 0xF8}, {0xD8, 0xB8, 0xF8},
    {0xF8, 0xB8, 0xF8}, {0xF8, 0xA4, 0xC0}, {0xF0, 0xD0, 0xB0}, {0xFC, 0xE0, 0xA8},
    {0xF8, 0xD8, 0x78}, {0xD8, 0xF8, 0x78}, {0xB8, 0xF8, 0xB8}, {0xB8, 0xF8, 0xD8},
    {0x00, 0xFC, 0xFC}, {0xF8, 0xD8, 0xF8}, {0x00, 0x00, 0x00}, {0x00, 0x00, 0x00},
};

/// @brief Snap one channel to the nearest grid step, `steps` levels wide.
[[nodiscard]] constexpr std::uint8_t snapStep(std::uint8_t value, int steps, int stepWidth) {
    const int index = (value + stepWidth / 2) / stepWidth;
    return static_cast<std::uint8_t>(index >= steps ? steps - 1 : index);
}

/// @brief The RGB332 grid point nearest `colour`.
[[nodiscard]] constexpr Rgb quantise332(Rgb colour) {
    return Rgb{expand3(snapStep(colour.r, 8, 255 / 7)),
               expand3(snapStep(colour.g, 8, 255 / 7)),
               expand2(snapStep(colour.b, 4, 85))};
}

/// @brief An NES colour code as an RGB332 triple.
[[nodiscard]] constexpr Rgb nes(std::uint8_t code) {
    return quantise332(kNesRgb[code & 0x3Fu]);
}

// ---------------------------------------------------------------------------
// The six race palettes
// ---------------------------------------------------------------------------

/**
 * @brief The landscape a race runs in: one of the ROM's six palette variants.
 *
 * The original builds a 32-byte PPU palette from an 8-byte prefix picked out of a
 * table at `$C93A` plus a 24-byte tail at `$C922` that never changes. The prefix
 * is what gives a race its sky, ground, kerb and hills; the tail carries the HUD,
 * which therefore looks the same on every circuit. Only the six prefixes are
 * reproduced here, and they are named after the landscape they paint.
 *
 * The ROM rolls the variant pseudo-randomly per race (the fold at `$ECE1` feeds
 * the selector in zero page `$2E`). The demo gives each circuit a fixed variant
 * instead, so a circuit always looks like itself; the ROM's own order is kept.
 */
enum class Tone : std::uint8_t { Green, Orange, Meadow, Crimson, Night, Desert, Count };

inline constexpr int kToneCount = static_cast<int>(Tone::Count);

/**
 * @brief The five landscape slots and the cloud, as NES colour codes.
 *
 * Slots follow the ROM's own: background subpalette 0 is `[universal, ground,
 * kerb, dash]` and subpalette 1 is `[universal, sky, cloud, hill]`.
 */
struct Landscape {
    std::uint8_t sky;    ///< Subpalette 1, index 1.
    std::uint8_t grass;  ///< Subpalette 0, index 1.
    std::uint8_t kerb;   ///< Subpalette 0, index 2: the striped edge.
    std::uint8_t dash;   ///< Subpalette 0, index 3: the centre line.
    std::uint8_t hill;   ///< Subpalette 1, index 3: the mountain silhouette.
    std::uint8_t cloud;  ///< Subpalette 1, index 2.
};

/// @brief The ROM's six prefixes, in table order, with their NES codes.
inline constexpr Landscape kLandscapes[kToneCount] = {
    /* Green   v0: 00 2A 01 30 | 00 21 30 1C */ {0x21, 0x2A, 0x01, 0x30, 0x1C, 0x30},
    /* Orange  v1: 00 17 29 30 | 00 22 30 1B */ {0x22, 0x17, 0x29, 0x30, 0x1B, 0x30},
    /* Meadow  v2: 00 19 17 30 | 00 21 30 08 */ {0x21, 0x19, 0x17, 0x30, 0x08, 0x30},
    /* Crimson v3: 00 16 07 35 | 00 25 36 06 */ {0x25, 0x16, 0x07, 0x35, 0x06, 0x36},
    /* Night   v4: 00 22 0C 31 | 00 01 11 0F */ {0x01, 0x22, 0x0C, 0x31, 0x0F, 0x11},
    /* Desert  v5: 00 28 08 30 | 00 37 30 07 */ {0x37, 0x28, 0x08, 0x30, 0x07, 0x30},
};

/**
 * @brief The roles this demo draws. Names, not numbers: a colour that changes
 *        meaning has to change here first.
 *
 * `Asphalt`, `Ink` and the car colours are the ROM's *shared* values — the road
 * is the universal background `$00`, outlines are `$0F`, and the cars are drawn
 * with the sprite subpalettes from the tail — so they do not move with the tone.
 */
enum class Role : std::uint8_t {
    Sky,          ///< Above the horizon: subpalette 1, index 1.
    Grass,        ///< The verge either side of the tarmac: subpalette 0, index 1.
    Asphalt,      ///< The running surface: the universal background `$00`.
    Kerb,         ///< The striped edge that marks the road boundary.
    CentreLine,   ///< The dashed lane divider, and the kerb's light stripe.
    Ink,          ///< Text, HUD band and outlines: `$0F`.
    Cloud,        ///< The cloud banks: subpalette 1, index 2.
    PlayerCar,    ///< The player's livery: sprite subpalette 4, index 2.
    RivalBlue,    ///< Rival livery: sprite subpalette 5, index 2.
    RivalAmber,   ///< Rival livery: sprite subpalette 6, index 2.
    RivalTrim,    ///< Sprite subpalette 5/7, index 3: the yellow trim.
    Hill,         ///< The mountain silhouette: subpalette 1, index 3.
    Count
};

inline constexpr int kRoleCount = static_cast<int>(Role::Count);

/// @brief The colour of a role that does not follow the circuit's tone.
[[nodiscard]] constexpr Rgb baseRole(Role role) {
    switch (role) {
        case Role::Asphalt:    return nes(0x00);  ///< Universal background: mid grey.
        case Role::Ink:        return nes(0x0F);  ///< Black.
        case Role::PlayerCar:  return nes(0x16);  ///< Sprite subpalette 4 body.
        case Role::RivalBlue:  return nes(0x12);  ///< Sprite subpalette 5 body.
        case Role::RivalAmber: return nes(0x27);  ///< Sprite subpalette 6 body.
        case Role::RivalTrim:  return nes(0x38);  ///< Sprite subpalettes 5 and 7 light.
        default:               return nes(0x30);  ///< White: never tone-dependent.
    }
}

/// @brief The colour of a role, on a circuit running in `tone`.
[[nodiscard]] constexpr Rgb rgb(Tone tone, Role role) {
    const Landscape& landscape = kLandscapes[static_cast<int>(tone)];
    switch (role) {
        case Role::Sky:      return nes(landscape.sky);
        case Role::Grass:    return nes(landscape.grass);
        case Role::Kerb:     return nes(landscape.kerb);
        case Role::CentreLine: return nes(landscape.dash);
        case Role::Cloud:    return nes(landscape.cloud);
        case Role::Hill:     return nes(landscape.hill);
        default:             return baseRole(role);
    }
}

/// @brief The colour of a role under the first tone, for callers that have none.
[[nodiscard]] constexpr Rgb rgb(Role role) {
    return rgb(Tone::Green, role);
}

/// @brief Lower-case name, as `tools/preview_road.cpp --tone` takes it.
[[nodiscard]] constexpr const char* toneName(Tone tone) {
    switch (tone) {
        case Tone::Green:   return "green";
        case Tone::Orange:  return "orange";
        case Tone::Meadow:  return "meadow";
        case Tone::Crimson: return "crimson";
        case Tone::Night:   return "night";
        case Tone::Desert:  return "desert";
        default:            return "green";
    }
}

/// @brief The tone a name stands for, or false when the name is not a tone.
[[nodiscard]] constexpr bool toneFromName(const char* name, Tone& out) {
    if (name == nullptr) {
        return false;
    }
    for (int i = 0; i < kToneCount; ++i) {
        const char* candidate = toneName(static_cast<Tone>(i));
        const char* a = name;
        const char* b = candidate;
        while (*a != '\0' && *a == *b) {
            ++a;
            ++b;
        }
        if (*a == '\0' && *b == '\0') {
            out = static_cast<Tone>(i);
            return true;
        }
    }
    return false;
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
 * Renderer.cpp): top 3 bits of red, top 3 of green, top 2 of blue.
 */
[[nodiscard]] constexpr std::uint8_t toRgb332(Rgb colour) {
    return static_cast<std::uint8_t>((colour.r & 0xE0u) |
                                     ((colour.g & 0xE0u) >> 3) |
                                     (colour.b >> 6));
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
    for (int tone = 0; tone < kToneCount; ++tone) {
        for (int i = 0; i < kRoleCount; ++i) {
            if (!isRgb332Exact(rgb(static_cast<Tone>(tone), static_cast<Role>(i)))) {
                return false;
            }
        }
    }
    return true;
}
static_assert(allRolesAreRgb332Exact(),
              "every palette role, under every tone, must survive RGB332 unchanged");

/// The quantiser never moves a colour by more than half a grid step per channel,
/// which is what lets the table above claim the ROM's codes.
constexpr bool quantiserIsClose() {
    for (int code = 0; code < 64; ++code) {
        const Rgb source = kNesRgb[code];
        const Rgb snapped = nes(static_cast<std::uint8_t>(code));
        const int dr = source.r > snapped.r ? source.r - snapped.r : snapped.r - source.r;
        const int dg = source.g > snapped.g ? source.g - snapped.g : snapped.g - source.g;
        const int db = source.b > snapped.b ? source.b - snapped.b : snapped.b - source.b;
        if (dr > 255 / 14 + 1 || dg > 255 / 14 + 1 || db > 85 / 2 + 1) {
            return false;
        }
    }
    return true;
}
static_assert(quantiserIsClose(), "the RGB332 snap must stay within half a step");

} // namespace f1::palette
