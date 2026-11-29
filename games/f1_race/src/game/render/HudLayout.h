/**
 * @file HudLayout.h
 * @brief The HUD's geometry, proven at compile time instead of eyeballed.
 *
 * Every number the band uses is here, and every one of them is checked against
 * the narrowest canvas the demo builds for (240 px). A column that no longer
 * fits fails the build with a sentence that says which column, instead of
 * drawing under another one on the square panel and looking fine on the wide
 * one.
 *
 * The font metrics are constants rather than a call to `FontManager::textWidth`
 * because that function is evaluated at run time and these checks are not. They
 * are the metrics of the engine's default face (5x7, 1 px of spacing), and the
 * only way they can drift is a font swap, which would show in every string at
 * once.
 *
 * The layout is engine-free on purpose: the host suite checks the same
 * arithmetic, and nothing here needs a renderer to be provable.
 */
#pragma once

#include "game/rules/RoadMath.h"

namespace f1::hud {

// --- Canvas the layout is proved against -------------------------------------

/// Narrowest canvas any build produces: the square panel, mirrored by the native
/// window's 240-px-tall canvas.
inline constexpr int kNarrowestWidth = 240;
inline constexpr int kNarrowestHeight = 240;

// --- Font metrics ------------------------------------------------------------

inline constexpr int kGlyphWidth = 5;
inline constexpr int kGlyphHeight = 7;
inline constexpr int kGlyphSpacing = 1;
inline constexpr int kAdvance = kGlyphWidth + kGlyphSpacing;

/**
 * @brief Drawn width of a string of `cells` characters at a text scale.
 *
 * The same measurement `FontManager::textWidth` reports: the trailing glyph's
 * spacing is not a pixel anyone can see.
 */
[[nodiscard]] constexpr int cellWidth(int cells, int scale) {
    return cells * kAdvance * scale - kGlyphSpacing * scale;
}

// --- The band ----------------------------------------------------------------

/// Height of the black band across the top. It has to stay below the horizon, or
/// it would eat the road's sky.
inline constexpr int kBandHeight = 44;

/// Frame margin, used on both ends of the band.
inline constexpr int kMargin = 4;

/// Top of the small labels (TIME, SCORE, KMH).
inline constexpr int kLabelY = 4;

/// Top of the big numbers.
inline constexpr int kValueY = 14;

/// Text size of the numbers: 2 makes the clock readable at arm's length.
inline constexpr int kValueScale = 2;

/// Top of the state word drawn when the race is over (TIME UP / FINISH).
inline constexpr int kStateY = 34;

// --- Tachometer --------------------------------------------------------------

/// Bars in the tachometer. Six, because the minimap wants thirty pixels and the
/// band has to hold both at 240; eight bars and a map do not fit.
inline constexpr int kTachBars = 6;
inline constexpr int kTachBarWidth = 5;
inline constexpr int kTachBarGap = 2;
inline constexpr int kTachBarHeight = 8;
inline constexpr int kTachX = kMargin;
inline constexpr int kTachY = 6;
inline constexpr int kTachWidth =
    kTachBars * kTachBarWidth + (kTachBars - 1) * kTachBarGap;

// --- Gear and speed ----------------------------------------------------------

/// Left edge of the second column, one margin right of the tachometer.
inline constexpr int kGearX = kTachX + kTachWidth + kMargin;

/// Top of the gear word. Above the speed, so the column reads down: LOW, 135.
inline constexpr int kGearY = 3;

/// Character cells in the gear word: "LOW" is the widest, "HI" fits the same
/// column so the speed below does not jump sideways when the gear changes.
inline constexpr int kGearCells = 3;

inline constexpr int kSpeedX = kGearX;
inline constexpr int kSpeedY = kValueY;
inline constexpr int kSpeedCells = 3;   ///< Up to 300 km/h.
inline constexpr int kSpeedWidth = cellWidth(kSpeedCells, kValueScale);

/// The unit label sits after the number and a little lower, so the two read as
/// one line without the unit competing with the digits.
inline constexpr int kUnitX = kSpeedX + kSpeedWidth + 4;
inline constexpr int kUnitY = kValueY + 4;
inline constexpr int kUnitCells = 3;    ///< "KMH".

// --- Right cluster: the minimap, then TIME and SCORE -------------------------
// These three are positioned from the frame's right edge at draw time, so a wider
// canvas gives the space to the gap rather than to the numbers. The map takes the
// corner; the clock and the score stand to its left.

/// The minimap's box. Square, because a circuit drawn to fill a rectangle is a
/// different circuit: `Minimap.h` normalises the loop to a square and the band
/// scales both axes by the same share.
inline constexpr int kMapWidth = 30;
inline constexpr int kMapHeight = 30;
inline constexpr int kMapX = kNarrowestWidth - kMargin - kMapWidth;
inline constexpr int kMapY = 6;

/// Pixels from the map's centre to the loop's edge: the drawing area, not the
/// box, so a one-pixel line never runs into the frame.
inline constexpr int kMapRadius = kMapHeight / 2 - 2;

/// Gap between the score column and the map.
inline constexpr int kMapGap = 4;

inline constexpr int kScoreCells = 5;   ///< Up to 99999 points.
inline constexpr int kScoreWidth = cellWidth(kScoreCells, kValueScale);
inline constexpr int kTimeCells = 2;    ///< Up to 99 s.
inline constexpr int kTimeWidth = cellWidth(kTimeCells, kValueScale);

/// Gap between the clock column and the score column.
inline constexpr int kColumnGap = 10;

/// @brief Left edge of the minimap's box on a canvas `width` px wide.
[[nodiscard]] constexpr int mapX(int width) {
    return width - kMargin - kMapWidth;
}

/// @brief Left edge of the score column on a canvas `width` px wide.
[[nodiscard]] constexpr int scoreX(int width) {
    return mapX(width) - kMapGap - kScoreWidth;
}

/// @brief Left edge of the clock column on a canvas `width` px wide.
[[nodiscard]] constexpr int timeX(int width) {
    return scoreX(width) - kColumnGap - kTimeWidth;
}

// --- Contract checks ---------------------------------------------------------
// Every check below runs against the 240-px canvas. A tighter canvas is not
// built, and every wider one only gains room, so one compilation proves both.

// Horizontal: the two columns on the left (tach, then gear over speed) must
// finish before the clock column starts; the clock before the score; the score
// before the map; and the map must end at the frame margin.
static_assert(kTachX + kTachWidth + kMargin == kGearX,
              "HudLayout: the gear column must start one margin after the tachometer");
static_assert(kGearX + cellWidth(kGearCells, 1) < timeX(kNarrowestWidth),
              "HudLayout: the gear word must not reach the clock column");
static_assert(kUnitX + cellWidth(kUnitCells, 1) < timeX(kNarrowestWidth),
              "HudLayout: the speed and its unit must not reach the clock column");
static_assert(timeX(kNarrowestWidth) + kTimeWidth <= scoreX(kNarrowestWidth) - 1,
              "HudLayout: the clock column must end before the score column starts");
static_assert(scoreX(kNarrowestWidth) + kScoreWidth <= mapX(kNarrowestWidth) - 1,
              "HudLayout: the score column must end before the minimap starts");
static_assert(mapX(kNarrowestWidth) + kMapWidth == kNarrowestWidth - kMargin,
              "HudLayout: the minimap must end at the frame margin");

// Vertical: labels, then numbers, then the state word, all inside the band, and
// the map inside it too without touching the frame's top edge.
static_assert(kLabelY + kGlyphHeight <= kValueY,
              "HudLayout: the labels must clear the numbers");
static_assert(kGearY + kGlyphHeight <= kValueY,
              "HudLayout: the gear word must clear the speed digits");
static_assert(kValueY + kGlyphHeight * kValueScale <= kStateY,
              "HudLayout: the numbers must clear the state word");
static_assert(kStateY + kGlyphHeight <= kBandHeight,
              "HudLayout: the state word must stay inside the band");
static_assert(kTachY + kTachBarHeight <= kBandHeight,
              "HudLayout: the tachometer must stay inside the band");
static_assert(kMapY >= 1 && kMapY + kMapHeight <= kBandHeight,
              "HudLayout: the minimap must stay inside the band");
static_assert(kMapRadius >= 3, "HudLayout: the minimap needs room to be a shape");

// The state word is centred across the whole frame, so it has to finish before
// the map starts; otherwise "TIME UP" would be painted under the circuit.
static_assert((kNarrowestWidth + cellWidth(7, 1)) / 2 < mapX(kNarrowestWidth),
              "HudLayout: the state word must not reach the minimap");

// The band against the road: it may not reach the horizon. The share comes from
// the projection itself rather than a copy of its number, so a road that moves
// its horizon cannot leave the band hanging over the tarmac.
static_assert(kBandHeight * 100 < kNarrowestHeight * road::kHorizonPercent,
              "HudLayout: the band must stay above the road's horizon");

}  // namespace f1::hud
