/**
 * @file RivalTiers.h
 * @brief How many pixels of car a rival is worth at each distance.
 *
 * `Sprite4bpp` cannot scale, so the road keeps five sizes of rival and picks one
 * per row instead of resampling anything. This table is the contract: the art in
 * `tools/art_rivals.py` has to be exactly this tall and wide, and the host suite
 * checks the generated header against it, so a tier cannot shrink without its
 * picture.
 *
 * The thresholds are shares of the road's half width at the nearest row -- the
 * same measure the sprite is placed with -- so a rival is a tier smaller exactly
 * when the road under it is that much narrower.
 */
#pragma once

#include <cstdint>

namespace f1::rival {

inline constexpr int kTierCount = 5;

/// Pixel size of a rival at each tier, nearest first.
struct Size {
    std::int16_t width;
    std::int16_t height;
};

inline constexpr Size kSizes[kTierCount] = {
    {40, 32},  // level with the car: the whole car, exactly the player's size
    {28, 22},
    {20, 16},
    {14, 11},  // far enough that it is a body with a wing
    {10, 8},   // a coloured mark at the horizon
};

/**
 * @brief Smallest share of the nearest half width at which each tier is used.
 *
 * Ordered near to far, ending at 0 so every row has a tier; `tierFor` walks it
 * from the front and takes the first one that fits.
 */
inline constexpr int kTierFromPercent[kTierCount] = {70, 50, 35, 22, 0};

/// @brief The tier a row `percent` of the nearest half width wide gets.
[[nodiscard]] constexpr int tierFor(int percent) {
    for (int tier = 0; tier < kTierCount; ++tier) {
        if (percent >= kTierFromPercent[tier]) {
            return tier;
        }
    }
    return kTierCount - 1;
}

} // namespace f1::rival
