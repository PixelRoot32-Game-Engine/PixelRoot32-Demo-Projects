/**
 * @file TitlePainter.h
 * @brief The title screen, with no renderer in it.
 *
 * Same arrangement as the HUD: a template over a surface with `rect` and `text`,
 * so the demo forwards to `Renderer`, the preview forwards to a bitmap and the
 * host suite forwards to a recorder. The screen is a static layout -- two
 * chequered bands, the title, three levels with a cursor and the range the
 * selected level runs -- and every position is a constant here, checked against
 * the narrowest canvas at compile time.
 *
 * The chequer is not an asset: it is white squares on the black the screen is
 * already painted with, which is what a chequered flag is.
 */
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "game/render/HudLayout.h"
#include "game/rules/Levels.h"
#include "game/rules/Session.h"

namespace f1::title {

/// A chequered square. 6 px puts 40 columns across a 240-px frame, which reads
/// as a flag rather than as a stipple.
inline constexpr int kCell = 6;

/// The bands are two rows of squares tall.
inline constexpr int kBandHeight = 2 * kCell;

inline constexpr int kBandTopY = 6;
inline constexpr int kTitleY = 24;
inline constexpr int kTitleScale = 4;
inline constexpr int kSubtitleY = 56;
inline constexpr int kSubtitleScale = 3;
inline constexpr int kBandBottomY = 84;
inline constexpr int kHeadingY = 102;
inline constexpr int kLevelY = 116;
inline constexpr int kLevelStep = 22;
inline constexpr int kLevelScale = 2;
inline constexpr int kRangeY = 178;
inline constexpr int kStartY = 192;
inline constexpr int kSelectY = 204;
inline constexpr int kTopY = 212;
inline constexpr int kFooterY = 220;

/// Width of the cursor square, and the gap between it and the level's name.
inline constexpr int kCursor = 6;
inline constexpr int kCursorGap = 6;

/// Every string the screen prints, with its length. `LEVEL n` is the widest of
/// the scaled ones; these checks are what makes the layout a promise and not a
/// hope, exactly like `HudLayout.h`.
constexpr int cellsOf(const char* text) {
    int cells = 0;
    while (text[cells] != '\0') {
        ++cells;
    }
    return cells;
}

inline constexpr int kLevelCells = 7;         ///< "LEVEL 1".
inline constexpr int kHeadingCells = 11;      ///< "SKILL LEVEL".
inline constexpr int kRangeCells = 12;        ///< "CIRCUITS 1-5".
inline constexpr int kStartCells = 7;         ///< "A START".
inline constexpr int kSelectCells = 14;       ///< "UP/DOWN SELECT".
inline constexpr int kFooterCells = 16;       ///< "UNOFFICIAL CLONE".
inline constexpr int kTopCells = 11;          ///< "TOP 4294967295".
inline constexpr int kTitleCells = 3;         ///< "F-1".
inline constexpr int kSubtitleCells = 4;      ///< "RACE".

static_assert(kFooterY + hud::kGlyphHeight <= 240, "the title has to fit a 240-px frame");
static_assert(kLevelY + 2 * kLevelStep + hud::kGlyphHeight * kLevelScale <= kRangeY,
              "the level lines have to clear the range line");
static_assert(hud::cellWidth(kFooterCells, 1) <= hud::kNarrowestWidth,
              "the licence line has to fit the narrowest frame");
static_assert(hud::cellWidth(kSelectCells, 1) <= hud::kNarrowestWidth,
              "the controls hint has to fit the narrowest frame");
static_assert(kTopY + hud::kGlyphHeight <= kFooterY,
              "the TOP line must not run into the licence line");
static_assert(hud::cellWidth(kLevelCells, kLevelScale) + 2 * (kCursor + kCursorGap) <=
                  hud::kNarrowestWidth,
              "a level line and its cursor have to fit the narrowest frame");

/// @brief Left column that centres `cells` characters of `scale` in `width`.
constexpr int centred(int cells, int scale, int width) {
    return (width - hud::cellWidth(cells, scale)) / 2;
}

/// @brief Two rows of white squares on whatever is behind them.
template <class Target>
void band(Target& target, int width, int y) {
    for (int row = 0; row < kBandHeight / kCell; ++row) {
        for (int x = 0; x < width; x += kCell) {
            const int column = x / kCell;
            if (((column + row) & 1) == 0) {
                target.rect(x, y + row * kCell, kCell, kCell, hud::Ink::White);
            }
        }
    }
}

/**
 * @brief Paints the whole title screen.
 *
 * `Target` must provide, as the HUD's does:
 *   - `void rect(int x, int y, int w, int h, hud::Ink ink)`
 *   - `void text(int x, int y, const char* text, int scale, hud::Ink ink)`
 *
 * `firstCircuit` and `lastCircuit` are 0-based and printed 1-based, because the
 * original numbered its circuits from one.
 */
template <class Target>
void paint(Target& target, int width, int height, int selected, int firstCircuit, int lastCircuit) {
    using hud::Ink;

    target.rect(0, 0, width, height, Ink::Black);

    band(target, width, kBandTopY);

    target.text("F-1", centred(kTitleCells, kTitleScale, width), kTitleY, kTitleScale, Ink::Red);
    target.text("RACE", centred(kSubtitleCells, kSubtitleScale, width), kSubtitleY,
                kSubtitleScale, Ink::White);

    band(target, width, kBandBottomY);

    target.text("SKILL LEVEL", centred(kHeadingCells, 1, width), kHeadingY, 1, Ink::Gray);

    for (int i = 0; i < levels::kLevelCount; ++i) {
        const int y = kLevelY + i * kLevelStep;
        // Room for "LEVEL " and any int the compiler could format, so the
        // buffer is a bound the tools can prove rather than a hope.
        char label[16];
        std::snprintf(label, sizeof(label), "LEVEL %d", i + 1);
        const int x = centred(kLevelCells, kLevelScale, width);
        const bool chosen = i == selected;

        // The cursor is a square, not a glyph: no font has to own a `*`, and at
        // this size a block reads better than an asterisk does.
        if (chosen) {
            target.rect(x - kCursor - kCursorGap,
                        y + (hud::kGlyphHeight * kLevelScale - kCursor) / 2, kCursor, kCursor,
                        Ink::Accent);
        }
        target.text(label, x, y, kLevelScale, chosen ? Ink::Accent : Ink::Gray);
    }

    char range[24];
    std::snprintf(range, sizeof(range), "CIRCUITS %d-%d", firstCircuit + 1, lastCircuit + 1);
    target.text(range, centred(kRangeCells, 1, width), kRangeY, 1, Ink::White);

    target.text("A START", centred(kStartCells, 1, width), kStartY, 1, Ink::White);
    target.text("UP/DOWN SELECT", centred(kSelectCells, 1, width), kSelectY, 1, Ink::Gray);

    // The TOP is this session's, not a save: the demo still persists nothing.
    char top[20];
    std::snprintf(top, sizeof(top), "TOP %u", static_cast<unsigned>(session::topScore));
    const int topCells = static_cast<int>(std::strlen(top));
    target.text(top, centred(topCells, 1, width), kTopY, 1, Ink::Accent);
    target.text("UNOFFICIAL CLONE", centred(kFooterCells, 1, width), kFooterY, 1, Ink::Gray);
}

} // namespace f1::title
