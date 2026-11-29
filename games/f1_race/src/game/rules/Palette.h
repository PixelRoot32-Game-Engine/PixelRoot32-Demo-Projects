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
 * @brief A circuit's sky: the four landscape roles, resolved together.
 *
 * F6's landscape is not a second picture and not a second table of 256 entries
 * (§12.2.1 of the plan has why): it is the same walk with these four roles
 * painted from a different column. Keeping them one struct rather than four
 * loose colours is what makes "the sunset circuit" a value instead of four
 * places that can disagree.
 *
 * Day is the table F2 shipped, so the default tone cannot change an old frame.
 */
enum class Tone : std::uint8_t { Day, Sunset, Night, Forest, Count };

inline constexpr int kToneCount = static_cast<int>(Tone::Count);

/// The four roles a tone owns. Everything else is the road's and never changes.
struct Landscape {
    Rgb sky;      ///< Above the horizon.
    Rgb grass;    ///< The verge either side of the tarmac.
    Rgb hillFar;  ///< Distant ridge, hazier than the grass.
    Rgb hillNear; ///< Nearer ridge, drawn over the foot of the far one.
};

inline constexpr Landscape kTones[kToneCount] = {
    /* Day     */ {{73, 146, 255}, {73, 182, 0}, {36, 73, 85}, {36, 109, 85}},
    /* Sunset  */ {{255, 146, 85}, {73, 109, 0}, {109, 36, 85}, {146, 73, 85}},
    /* Night   */ {{0, 36, 85}, {0, 73, 0}, {0, 36, 0}, {0, 73, 85}},
    /* Forest  */ {{146, 182, 255}, {36, 146, 0}, {0, 109, 85}, {0, 146, 85}},
};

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

/// @brief The colour of a role inside a circuit's tone.
///
/// The landscape roles come from the tone; the road, the kerbs, the cars and the
/// ink stay in the base table, because a night circuit is a night sky and the
/// same tarmac.
[[nodiscard]] constexpr Rgb rgb(Tone tone, Role role) {
    const Landscape& landscape = kTones[static_cast<int>(tone)];
    switch (role) {
        case Role::Sky:      return landscape.sky;
        case Role::Grass:    return landscape.grass;
        case Role::HillFar:  return landscape.hillFar;
        case Role::HillNear: return landscape.hillNear;
        default:             return rgb(role);
    }
}

/// @brief Lower-case name, as `tools/preview_road.cpp --tone` takes it.
[[nodiscard]] constexpr const char* toneName(Tone tone) {
    switch (tone) {
        case Tone::Day:     return "day";
        case Tone::Sunset:  return "sunset";
        case Tone::Night:   return "night";
        case Tone::Forest:  return "forest";
        default:            return "day";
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

/// Every landscape colour of every tone is on the same grid as the base table.
constexpr bool allTonesAreRgb332Exact() {
    for (int tone = 0; tone < kToneCount; ++tone) {
        const Landscape& landscape = kTones[tone];
        const Rgb colours[4] = {landscape.sky, landscape.grass, landscape.hillFar,
                                landscape.hillNear};
        for (const Rgb& colour : colours) {
            if (!isRgb332Exact(colour)) {
                return false;
            }
        }
    }
    return true;
}
static_assert(allTonesAreRgb332Exact(),
              "every landscape tone must survive RGB332 unchanged");

/// Day is the table F2 shipped: a default-tone circuit paints the old frame.
constexpr bool dayIsTheBaseTable() {
    return rgb(Tone::Day, Role::Sky).r == rgb(Role::Sky).r &&
           rgb(Tone::Day, Role::Sky).g == rgb(Role::Sky).g &&
           rgb(Tone::Day, Role::Sky).b == rgb(Role::Sky).b &&
           rgb(Tone::Day, Role::Grass).r == rgb(Role::Grass).r &&
           rgb(Tone::Day, Role::Grass).g == rgb(Role::Grass).g &&
           rgb(Tone::Day, Role::Grass).b == rgb(Role::Grass).b &&
           rgb(Tone::Day, Role::HillFar).r == rgb(Role::HillFar).r &&
           rgb(Tone::Day, Role::HillFar).g == rgb(Role::HillFar).g &&
           rgb(Tone::Day, Role::HillFar).b == rgb(Role::HillFar).b &&
           rgb(Tone::Day, Role::HillNear).r == rgb(Role::HillNear).r &&
           rgb(Tone::Day, Role::HillNear).g == rgb(Role::HillNear).g &&
           rgb(Tone::Day, Role::HillNear).b == rgb(Role::HillNear).b;
}
static_assert(dayIsTheBaseTable(), "the day tone must be the base table");

} // namespace f1::palette
