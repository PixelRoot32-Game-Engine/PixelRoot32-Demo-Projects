/**
 * @file RoadSigns.h
 * @brief The roadside sign the original draws as a sprite, reconstructed.
 *
 * The original's START sign is not a background tile: it is ten sprites, two
 * columns of five 8x8 tiles from the sprite pattern table, arranged as
 *
 *     x = $1C            x = $24
 *     y = $99  $EF       $39
 *     y = $A1  $F0       $F0  (flipped)
 *     y = $A9  $E6       $E6  (flipped)
 *     y = $B1  $F1       $F2
 *     y = $B9  $F0       $F0  (flipped)
 *
 * — 16 x 40 pixels, white field, red lettering in the sprite subpalette the OAM
 * attribute selects (`$0F` dark, `$16` red, `$30` white). The rows below are that
 * assembly, one character per pixel, so the art can be diffed against the ROM
 * without decoding hex; `tools/nes_sign.py` regenerates it.
 *
 * The demo draws it at 1:1, because that is what the console did: the sign is a
 * sprite, and sprites did not scale. A `Target` that only knows how to fill
 * rectangles is enough, and every run of the same index on a row becomes one
 * fill, so a sign costs tens of fills rather than 640 pixels.
 */
#pragma once

#include "game/rules/Palette.h"

namespace f1::roadside {

/// One row of the sign, as the palette indices the ROM's tiles hold.
inline constexpr int kSignWidth = 16;
inline constexpr int kSignHeight = 40;

/// `.` transparent (outside the sprite), `a` dark, `b` red lettering, `c` white.
inline constexpr const char* kStartSign[kSignHeight] = {
    "aa      aacccccc",
    "aa   bbbaacccbbb",
    "aa  bbb aaccbbbc",
    "aa  bbb aacccccc",
    "aa   bbbaacccbbb",
    "aa      aaccbbbc",
    "aa  bbb aaccbbbc",
    "aa   bbbaacccbbb",
    "aa      ccccccaa",
    "aa  bbbbbbbbccaa",
    "aa  bbbbbbbbccaa",
    "aa     bbcccccaa",
    "aa     bbcccccaa",
    "aa     bbcccccaa",
    "aa     bbcccccaa",
    "aa     bbcccccaa",
    "aa      ccccccaa",
    "aa    bbbbccccaa",
    "aa   bbbbbbcccaa",
    "aa  bbb cbbbccaa",
    "aa  bbb cbbbccaa",
    "aa  bbbbbbbbccaa",
    "aa  bbbbbbbbccaa",
    "aa  bbb cbbbccaa",
    "aa      aacccccc",
    "aa  bbbbaacccbbb",
    "aa  bbb aaccbbbc",
    "aa  bbb aaccbbbc",
    "aa  bbbbaacccbbb",
    "aa  bbb aaccccbb",
    "aa  bbb aacccbbc",
    "aa  bbb aaccbbcc",
    "aa      ccccccaa",
    "aa  bbbbbbbbccaa",
    "aa  bbbbbbbbccaa",
    "aa     bbcccccaa",
    "aa     bbcccccaa",
    "aa     bbcccccaa",
    "aa     bbcccccaa",
    "aa     bbcccccaa",
};

/// @brief A pixel of the sign, as a palette index (0 = transparent).
[[nodiscard]] constexpr int signIndex(int x, int y) {
    const char cell = kStartSign[y][x];
    switch (cell) {
        case 'a': return 1;
        case 'b': return 2;
        case 'c': return 3;
        default:  return 0;
    }
}

/**
 * @brief Paints the sign with its top-left corner at `(x, y)`, clipped to `width`.
 *
 * Returns false when there is no room for it, so the caller can skip the sign
 * entirely instead of drawing a sliver against the frame edge.
 */
template <class Target>
bool paintStartSign(Target& target, int x, int y, int width) {
    if (x < 0 || x + kSignWidth > width || y < 0) {
        return false;
    }
    for (int row = 0; row < kSignHeight; ++row) {
        int column = 0;
        while (column < kSignWidth) {
            const int index = signIndex(column, row);
            int run = 1;
            while (column + run < kSignWidth && signIndex(column + run, row) == index) {
                ++run;
            }
            if (index != 0) {
                const palette::Rgb colour = index == 1 ? palette::rgb(palette::Role::Ink)
                                            : index == 2
                                                ? palette::rgb(palette::Role::PlayerCar)
                                                : palette::rgb(palette::Role::CentreLine);
                target.fill(x + column, y + row, run, 1, colour);
            }
            column += run;
        }
    }
    return true;
}

} // namespace f1::roadside
