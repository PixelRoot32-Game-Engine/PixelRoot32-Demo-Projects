/**
 * @file TitlePainter.h
 * @brief The title screen, laid out on the original's own nametable.
 *
 * Same arrangement as the HUD: a template over a surface with `rect` and `text`,
 * so the demo forwards to `Renderer`, the preview forwards to a bitmap and the
 * host suite forwards to a recorder.
 *
 * Every number here is a coordinate the ROM itself writes, read back with the
 * evidence rig (`03_tools/rig.py dump --nt 0`) on the settled title screen:
 *
 *     nametable rows 2..6   tile cols 11..21   the "F-1" logotype
 *     nametable rows 3..6   tile cols 0..31    the chequered banner
 *     nametable rows 9..13  tile cols 5..27    the "RACE" logotype
 *     nametable rows 16,18,20  cols 10..22     "SKILL LEVEL 1/2/3"
 *     sprite tile $FF at (64,129)              the selector beside the level
 *     nametable row 23      cols 11..14, 20..  "TOP-" and the score
 *     nametable row 26      cols 9..22         "(c)1984 NINTENDO"
 *
 * The banner is not a rectangle. Its two chequered halves stop at a notch that
 * opens one cell wider on each side per row, and the "F-1" logotype sits in that
 * notch: `notchLeft`/`notchRight` are the taper, which is why the flag reads as
 * cut open rather than as a plain square field.
 *
 * The letterforms of the two logotypes are the ROM's own tiles -- $2E for the
 * fill and $FA-$FF, $A9, $BA for the edges -- traced into `kTileRows` and
 * composed by `kF1` and `kRace`. The words use the engine's 5x7 face instead of
 * a second typeface, which is the one place this screen is not pixel-identical
 * to the original: the ROM spaces its text one character per 8-px cell, and the
 * engine's face is narrower.
 *
 * Colours are the original's own subpalettes, mapped onto the inks
 * `HudPainter.h` already names: the logotypes are $21 blue, the level lines $26
 * vermilion, the selector $38 gold and the licence $30 white. The ROM paints the
 * TOP line in $2A green, which the ink set has no name for; it borrows the cool
 * ink rather than inventing a role the rest of the demo cannot draw.
 */
#pragma once

#include <cstdint>
#include <cstdio>

#include "game/render/HudLayout.h"
#include "game/rules/Levels.h"
#include "game/rules/Session.h"

namespace f1::title {

// --- The original's grid -----------------------------------------------------

/// One background cell. The banner, both logotypes and every line of text are
/// aligned to it in the ROM, so the demo keeps the same 8-px lattice.
inline constexpr int kTile = 8;

// --- The chequered banner ----------------------------------------------------

/// Nametable rows 3..6: four rows of 8-px squares, y 24..55.
inline constexpr int kBannerY = 24;
inline constexpr int kBannerRows = 4;
inline constexpr int kBannerHeight = kBannerRows * kTile;

/// The notch the logotype sits in. At row 3 it is fifteen cells wide (cols
/// 9..23, x 72..191); each row below cuts one more cell off both halves.
inline constexpr int kNotchHalfTop = 60;
inline constexpr int kNotchTaper = kTile;

/// The title's block is centred four pixels right of the frame's centre.
///
/// That is the original's own choice, not a rounding accident: a fifteen-cell
/// notch cannot be centred on a 32-cell screen, so the ROM gives the left half of
/// the flag one cell more than the right and centres the logotypes, the level
/// lines and the TOP row on the notch instead of on the frame. The licence is
/// the one exception -- the ROM centres it on the frame -- and so is the demo.
inline constexpr int kBlockOffset = 4;

// --- The logotypes -----------------------------------------------------------

/// "F-1": nametable rows 2..6, tile cols 11..21. It starts one row above the
/// banner -- the tops of the letters are taller than the flag is.
inline constexpr int kF1Y = 16;
inline constexpr int kF1Cells = 11;
inline constexpr int kF1Rows = 5;

/// "RACE": nametable rows 9..13, tile cols 5..27.
inline constexpr int kRaceY = 72;
inline constexpr int kRaceCells = 23;
inline constexpr int kRaceRows = 5;

/// @brief The logotype tiles, in the order `kTileRows` stores them.
///
/// Codes 0 and 1 are the two solid tiles the ROM composes with ($2D blank and
/// $2E fill); 2..9 are the eight edges, named by their pattern-table id so a
/// reviewer can check each one against the dump without a translation step.
inline constexpr std::uint8_t kTileBlank = 0;
inline constexpr std::uint8_t kTileFill = 1;
inline constexpr std::uint8_t kTileFa = 2;
inline constexpr std::uint8_t kTileFb = 3;
inline constexpr std::uint8_t kTileFc = 4;
inline constexpr std::uint8_t kTileFd = 5;
inline constexpr std::uint8_t kTileFe = 6;
inline constexpr std::uint8_t kTileFf = 7;
inline constexpr std::uint8_t kTileA9 = 8;
inline constexpr std::uint8_t kTileBa = 9;
inline constexpr int kTileCodes = 10;

/// One bit per pixel, bit 7 leftmost: the ROM's 2bpp tiles reduced to "is this
/// logotype ink". Index 1 of each tile -- the black the screen is already
/// painted with -- needs no bit, which is why a half-tile is eight bytes.
inline constexpr std::uint8_t kTileRows[kTileCodes][kTile] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},  // blank $2D
    {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},  // fill  $2E
    {0x00, 0x03, 0x0F, 0x1F, 0x3F, 0x3F, 0x7F, 0x7F},  // $FA: ink below the NE-SW cut
    {0x00, 0xC0, 0xF0, 0xF8, 0xFC, 0xFC, 0xFE, 0xFE},  // $FB: ink below the NW-SE cut
    {0x7F, 0x7F, 0x3F, 0x3F, 0x1F, 0x0F, 0x03, 0x00},  // $FC: ink above the NW-SE cut
    {0xFE, 0xFE, 0xFC, 0xFC, 0xF8, 0xF0, 0xC0, 0x00},  // $FD: ink above the NE-SW cut
    {0xFF, 0xFE, 0xFC, 0xF8, 0xF0, 0xE0, 0xC0, 0x80},  // $FE: ink right of the shallow cut
    {0xFF, 0x7F, 0x3F, 0x1F, 0x0F, 0x07, 0x03, 0x01},  // $FF: ink above the NW-SE cut
    {0x01, 0x03, 0x07, 0x0F, 0x1F, 0x3F, 0x7F, 0xFF},  // $A9: ink below the NE-SW cut
    {0x80, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE, 0xFF},  // $BA: ink below the NW-SE cut
};

/// "F-1", cell for cell from nametable rows 2..6 x cols 11..21. The dash is the
/// pair of fills on the third row; the "1" carries its flag on the top cell.
inline constexpr std::uint8_t kF1[kF1Rows][kF1Cells] = {
    {kTileFill, kTileFill, kTileFill, kTileFill, kTileFe, kTileBlank, kTileBlank,
     kTileBlank, kTileA9, kTileFill, kTileFill},
    {kTileFill, kTileFill, kTileBlank, kTileBlank, kTileBlank, kTileBlank, kTileBlank,
     kTileBlank, kTileFill, kTileFill, kTileFill},
    {kTileFill, kTileFill, kTileFill, kTileFe, kTileBlank, kTileFill, kTileFill,
     kTileBlank, kTileBlank, kTileFill, kTileFill},
    {kTileFill, kTileFill, kTileBlank, kTileBlank, kTileBlank, kTileBlank, kTileBlank,
     kTileBlank, kTileBlank, kTileFill, kTileFill},
    {kTileFill, kTileFill, kTileBlank, kTileBlank, kTileBlank, kTileBlank, kTileBlank,
     kTileBlank, kTileBlank, kTileFill, kTileFill},
};

/// "RACE", cell for cell from nametable rows 9..13 x cols 5..27.
inline constexpr std::uint8_t kRace[kRaceRows][kRaceCells] = {
    {kTileFill, kTileFill, kTileFill, kTileFill, kTileFb, kTileBlank, kTileFa,
     kTileFill, kTileFill, kTileFill, kTileFb, kTileBlank, kTileFa, kTileFill,
     kTileFill, kTileFill, kTileFb, kTileBlank, kTileFill, kTileFill, kTileFill,
     kTileFill, kTileFe},
    {kTileFill, kTileFill, kTileBlank, kTileFill, kTileFill, kTileBlank, kTileFill,
     kTileFill, kTileBlank, kTileFill, kTileFill, kTileBlank, kTileFill, kTileFill,
     kTileBlank, kTileFill, kTileFill, kTileBlank, kTileFill, kTileFill, kTileBlank,
     kTileBlank, kTileBlank},
    {kTileFill, kTileFill, kTileFill, kTileFill, kTileFd, kTileBlank, kTileFill,
     kTileFill, kTileBlank, kTileFill, kTileFill, kTileBlank, kTileFill, kTileFill,
     kTileBlank, kTileBlank, kTileBlank, kTileBlank, kTileFill, kTileFill, kTileFill,
     kTileFe, kTileBlank},
    {kTileFill, kTileFill, kTileFf, kTileFill, kTileBa, kTileBlank, kTileFill,
     kTileFill, kTileFill, kTileFill, kTileFill, kTileBlank, kTileFill, kTileFill,
     kTileBlank, kTileFill, kTileFill, kTileBlank, kTileFill, kTileFill, kTileBlank,
     kTileBlank, kTileBlank},
    {kTileFill, kTileFill, kTileBlank, kTileFf, kTileFill, kTileBlank, kTileFill,
     kTileFill, kTileBlank, kTileFill, kTileFill, kTileBlank, kTileFc, kTileFill,
     kTileFill, kTileFill, kTileFd, kTileBlank, kTileFill, kTileFill, kTileFill,
     kTileFill, kTileFe},
};

/// The selector: sprite tile $FF from the ROM's sprite pattern table, an
/// eight-point star. It is a sprite in the original, so it keeps its 8x8 size
/// and its one-pixel drop below the text's row.
inline constexpr std::uint8_t kCursorRows[kTile] = {
    0x92, 0x54, 0x38, 0xFE, 0x38, 0x54, 0x92, 0x00,
};

// --- The text rows -----------------------------------------------------------

/// The three level lines: nametable rows 16, 18 and 20, so sixteen pixels apart.
inline constexpr int kLevelY = 128;
inline constexpr int kLevelStep = 2 * kTile;

/// Distance from a level line's left edge to the selector's. The ROM puts the
/// sprite on tile col 8 and the text on col 10.
inline constexpr int kCursorGap = 2 * kTile;
inline constexpr int kCursor = kTile;

/// The selector sits one pixel below the line it marks, as the sprite does.
inline constexpr int kCursorDrop = 1;

/// "TOP-" and the score: nametable row 23. The label is one cell in from the
/// level lines, and the score starts nine cells past the label -- col 20 of the
/// nametable -- where the ROM writes the first digit of the value.
inline constexpr int kTopY = 184;
inline constexpr int kLabelInset = kTile;
inline constexpr int kScoreInset = 10 * kTile;

/// The licence: nametable row 26. The ROM's leading cell is the copyright sign,
/// which the engine's face does not have, so the line starts at the year.
inline constexpr int kCopyrightY = 208;

// --- Widths, as cells ---------------------------------------------------------

inline constexpr int kLevelCells = 13;      ///< "SKILL LEVEL n".
inline constexpr int kCopyrightCells = 13;  ///< "1984 NINTENDO".
inline constexpr int kTopLabelCells = 4;    ///< "TOP-".

/// A 32-bit score never needs more than ten digits, and the field has to hold
/// all of them without leaving the frame.
inline constexpr int kScoreCells = 10;

// --- Position helpers --------------------------------------------------------

/// @brief Left column that centres `cells` characters of the engine's face.
[[nodiscard]] constexpr int centred(int cells, int scale, int width) {
    return (width - hud::fontWidth(cells, scale)) / 2;
}

/// @brief The horizontal centre the title's block is laid out on.
[[nodiscard]] constexpr int blockX(int width) {
    return width / 2 + kBlockOffset;
}

/// @brief Left column that centres `cells` characters on the title's block.
[[nodiscard]] constexpr int centredInBlock(int cells, int scale, int width) {
    return blockX(width) - hud::fontWidth(cells, scale) / 2;
}

/// @brief Left column that centres a `cells`-wide logotype block on the block.
[[nodiscard]] constexpr int artX(int cells, int width) {
    return blockX(width) - cells * kTile / 2;
}

/// @brief Left edge of the banner at `row`, snapped out to the tile lattice.
///
/// The ROM cuts whole tiles out of the flag, so the notch's edges fall on cell
/// boundaries; snapping outward keeps the logotype off the chequer on a canvas
/// whose centre is not a multiple of the cell.
[[nodiscard]] constexpr int notchLeft(int width, int row) {
    const int edge = blockX(width) - kNotchHalfTop - row * kNotchTaper;
    return edge < 0 ? 0 : (edge / kTile) * kTile;
}

/// @brief Right edge of the banner at `row`, snapped out to the tile lattice.
[[nodiscard]] constexpr int notchRight(int width, int row) {
    const int edge = blockX(width) + kNotchHalfTop + row * kNotchTaper;
    return ((edge + kTile - 1) / kTile) * kTile;
}

// --- Build-time proof --------------------------------------------------------

static_assert(kCopyrightY + hud::kGlyphHeight <= hud::kNarrowestHeight,
              "the title has to fit a 240-px frame");
static_assert(kBannerY + kBannerHeight <= kRaceY,
              "the banner has to clear the RACE logotype");
static_assert(kRaceY + kRaceRows * kTile <= kLevelY,
              "the RACE logotype has to clear the level lines");
static_assert(kLevelY + 2 * kLevelStep + hud::kGlyphHeight < kTopY,
              "the level lines have to clear the TOP row");
static_assert(kTopY + hud::kGlyphHeight < kCopyrightY,
              "the TOP row must not run into the licence line");
static_assert(hud::fontWidth(kLevelCells, 1) <= hud::kNarrowestWidth,
              "a level line has to fit the narrowest frame");
static_assert(hud::fontWidth(kCopyrightCells, 1) <= hud::kNarrowestWidth,
              "the licence line has to fit the narrowest frame");
static_assert(kRaceCells * kTile <= hud::kNarrowestWidth,
              "the RACE block has to fit the narrowest frame");
static_assert(artX(kRaceCells, hud::kNarrowestWidth) >= 0 &&
                  artX(kRaceCells, hud::kNarrowestWidth) + kRaceCells * kTile <=
                      hud::kNarrowestWidth,
              "the RACE block has to stay inside the narrowest frame");
static_assert(kF1Cells * kTile <= kRaceCells * kTile,
              "the F-1 block is the narrower of the two logotypes");
static_assert(kLabelInset + hud::fontWidth(kTopLabelCells, 1) <= kScoreInset,
              "the TOP label must not run into the score's column");
static_assert(centredInBlock(kLevelCells, 1, hud::kNarrowestWidth) - kCursorGap >= 0,
              "the selector must not fall off the left edge");
static_assert(centredInBlock(kLevelCells, 1, hud::kNarrowestWidth) + kScoreInset +
                      hud::fontWidth(kScoreCells, 1) <= hud::kNarrowestWidth,
              "a ten-digit score has to fit beside its label");
static_assert(notchLeft(hud::kNarrowestWidth, 0) >= kTile,
              "the banner needs at least one cell beside the notch at the top");
static_assert(notchLeft(hud::kNarrowestWidth, kBannerRows - 1) >= kTile,
              "the banner needs at least one cell beside the notch at the bottom");

// --- The painters ------------------------------------------------------------

/**
 * @brief Draws a cell grid of logotype tiles with one run of `rect`s per row.
 *
 * Runs are merged across cell boundaries, so a solid bar costs one command per
 * row instead of one per cell: the logotypes are 40 rows tall and the panel pays
 * for every rectangle it receives.
 */
template <class Target, int Rows, int Cells>
void paintGrid(Target& target, int x, int y, const std::uint8_t (&grid)[Rows][Cells],
               hud::Ink ink) {
    const int width = Cells * kTile;
    for (int row = 0; row < Rows * kTile; ++row) {
        int runStart = -1;
        for (int col = 0; col <= width; ++col) {
            bool on = false;
            if (col < width) {
                const std::uint8_t* cell = kTileRows[grid[row / kTile][col / kTile]];
                on = (cell[row % kTile] & (0x80u >> (col % kTile))) != 0;
            }
            if (on && runStart < 0) {
                runStart = col;
            } else if (!on && runStart >= 0) {
                target.rect(x + runStart, y + row, col - runStart, 1, ink);
                runStart = -1;
            }
        }
    }
}

/**
 * @brief The banner: white squares on the black the screen is already painted
 *        with, one 8-px square per cell, cut open by the notch.
 *
 * A chequered flag is white squares on black, so nothing is drawn where a square
 * is black. The pattern is the ROM's: the cell at (col, row) is white when
 * `col + row` is even, counted from the banner's own top-left cell.
 */
template <class Target>
void paintBanner(Target& target, int width, hud::Ink ink) {
    for (int row = 0; row < kBannerRows; ++row) {
        const int left = notchLeft(width, row);
        const int right = notchRight(width, row);
        for (int col = 0; col * kTile < width; ++col) {
            if (((col + row) & 1) != 0) {
                continue;
            }
            const int x = col * kTile;
            const int w = x + kTile <= width ? kTile : width - x;
            if (x + w <= left || x >= right) {
                target.rect(x, kBannerY + row * kTile, w, kTile, ink);
            }
        }
    }
}

/// @brief The selector, drawn as the ROM's star rather than as a solid block.
template <class Target>
void paintCursor(Target& target, int x, int y, hud::Ink ink) {
    for (int row = 0; row < kTile; ++row) {
        const std::uint8_t bits = kCursorRows[row];
        if (bits == 0) {
            continue;
        }
        int runStart = -1;
        for (int col = 0; col <= kTile; ++col) {
            const bool on = col < kTile && (bits & (0x80u >> col)) != 0;
            if (on && runStart < 0) {
                runStart = col;
            } else if (!on && runStart >= 0) {
                target.rect(x + runStart, y + row, col - runStart, 1, ink);
                runStart = -1;
            }
        }
    }
}

/**
 * @brief Paints the whole title screen.
 *
 * `Target` must provide, as the HUD's does:
 *   - `void rect(int x, int y, int w, int h, hud::Ink ink)`
 *   - `void text(const char* text, int x, int y, int scale, hud::Ink ink)`
 *
 * `selected` is the level the cursor is on, 0-based; the ROM prints the level's
 * own number, which is why the line reads one higher than the index.
 *
 * The screen carries no circuit range and no key legend, because the original
 * carries none: the title is a name, three levels and the best score.
 */
template <class Target>
void paint(Target& target, int width, int height, int selected) {
    using hud::Ink;

    target.rect(0, 0, width, height, Ink::Black);

    paintBanner(target, width, Ink::White);
    paintGrid(target, artX(kF1Cells, width), kF1Y, kF1, Ink::Cyan);
    paintGrid(target, artX(kRaceCells, width), kRaceY, kRace, Ink::Cyan);

    const int textX = centredInBlock(kLevelCells, 1, width);
    for (int i = 0; i < levels::kLevelCount; ++i) {
        const int y = kLevelY + i * kLevelStep;
        // Room for "SKILL LEVEL " and any int the compiler could format, so the
        // buffer is a bound the tools can prove rather than a hope.
        char label[20];
        std::snprintf(label, sizeof(label), "SKILL LEVEL %d", i + 1);
        target.text(label, textX, y, 1, Ink::Red);
        if (i == selected) {
            paintCursor(target, textX - kCursorGap, y + kCursorDrop, Ink::Accent);
        }
    }

    // The TOP is this session's, not a save: the demo still persists nothing.
    target.text("TOP-", textX + kLabelInset, kTopY, 1, Ink::Cyan);
    char top[12];
    std::snprintf(top, sizeof(top), "%u", static_cast<unsigned>(session::topScore));
    target.text(top, textX + kScoreInset, kTopY, 1, Ink::Cyan);

    target.text("1984 NINTENDO", centred(kCopyrightCells, 1, width), kCopyrightY, 1,
                Ink::White);
}

} // namespace f1::title
