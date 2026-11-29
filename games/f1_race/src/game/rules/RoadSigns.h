/**
 * @file RoadSigns.h
 * @brief The roadside sign the original draws as a sprite, reconstructed.
 *
 * The original's START sign is not a background tile: it is ten sprites, two
 * columns of five 8x8 tiles from the sprite pattern table, arranged as
 *
 *     x = $1C            x = $24
 *     y = $99  $EF       $39   attr $00
 *     y = $A1  $F0       $F0   attr $40 (flipped)
 *     y = $A9  $E6       $E6   attr $40 (flipped)
 *     y = $B1  $F1       $F2   attr $00
 *     y = $B9  $F0       $F0   attr $40 (flipped)
 *
 * — 16 x 40 pixels, white field with a two-pixel dark border, red lettering in
 * the sprite subpalette the OAM attribute selects (`$0F` dark, `$16` red, `$30`
 * white). Only three of the five right-hand tiles are flipped; the two that are
 * not (`$39`, `$F2`) are what the attribute bytes say, and flipping them
 * shears the right edge of the banner. The rows below are that assembly, one
 * character per pixel, so the art can be diffed against the ROM without decoding
 * hex.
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
    "aaccccccccccccaa",
    "aacccbbbbbbcccaa",
    "aaccbbbccbbbccaa",
    "aaccbbbcccccccaa",
    "aacccbbbbbbcccaa",
    "aacccccccbbbccaa",
    "aaccbbbccbbbccaa",
    "aacccbbbbbbcccaa",
    "aaccccccccccccaa",
    "aaccbbbbbbbbccaa",
    "aaccbbbbbbbbccaa",
    "aacccccbbcccccaa",
    "aacccccbbcccccaa",
    "aacccccbbcccccaa",
    "aacccccbbcccccaa",
    "aacccccbbcccccaa",
    "aaccccccccccccaa",
    "aaccccbbbbccccaa",
    "aacccbbbbbbcccaa",
    "aaccbbbccbbbccaa",
    "aaccbbbccbbbccaa",
    "aaccbbbbbbbbccaa",
    "aaccbbbbbbbbccaa",
    "aaccbbbccbbbccaa",
    "aaccccccccccccaa",
    "aaccbbbbbbbcccaa",
    "aaccbbbccbbbccaa",
    "aaccbbbccbbbccaa",
    "aaccbbbbbbbcccaa",
    "aaccbbbcbbccccaa",
    "aaccbbbccbbcccaa",
    "aaccbbbcccbbccaa",
    "aaccccccccccccaa",
    "aaccbbbbbbbbccaa",
    "aaccbbbbbbbbccaa",
    "aacccccbbcccccaa",
    "aacccccbbcccccaa",
    "aacccccbbcccccaa",
    "aacccccbbcccccaa",
    "aacccccbbcccccaa",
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
 * @brief Paints the sign with its top-left corner at `(x, y)`, `divide` times smaller.
 *
 * `divide` is 1 for the original's 16x40 board, 2 for half and 4 for a quarter.
 * Only whole divisions, and every output pixel is a pixel of the source block it
 * covers (the first opaque one), so the art is never resampled or blended.
 *
 * The division exists because the demo's road is a projection, not the
 * console's raster: a fixed 40-pixel sprite forty segments away would stand as
 * tall as the whole band near the horizon, which the original never had to face
 * because its objects scrolled instead of converging.
 *
 * Returns false when there is no room for it, so the caller can skip the sign
 * entirely instead of drawing a sliver against the frame edge.
 */
template <class Target>
bool paintStartSign(Target& target, int x, int y, int width, int divide = 1) {
    const int scale = divide < 1 ? 1 : divide;
    const int paintedWidth = kSignWidth / scale;
    const int paintedHeight = kSignHeight / scale;
    if (x < 0 || x + paintedWidth > width || y < 0) {
        return false;
    }
    const palette::Rgb ink = palette::rgb(palette::Role::Ink);
    const palette::Rgb lettering = palette::rgb(palette::Role::PlayerCar);
    const palette::Rgb field = palette::rgb(palette::Role::CentreLine);

    for (int row = 0; row < paintedHeight; ++row) {
        int column = 0;
        while (column < paintedWidth) {
            const int index = signIndex(column * scale, row * scale);
            int run = 1;
            while (column + run < paintedWidth &&
                   signIndex((column + run) * scale, row * scale) == index) {
                ++run;
            }
            if (index != 0) {
                target.fill(x + column, y + row, run, 1,
                            index == 1 ? ink : index == 2 ? lettering : field);
            }
            column += run;
        }
    }
    return true;
}

} // namespace f1::roadside
