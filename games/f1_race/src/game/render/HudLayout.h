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
 * F7's polish moved the band to the reference's composition: the tachometer is
 * a staircase of thin bars in the left corner, the speed sits under it, the
 * LOW/HI tower stands between the speed column and the right-hand cluster, and
 * TIME and SCORE keep the columns they proved in F3. The band is still 44 px:
 * the horizon has not moved, so the taller reading is bought with narrower
 * columns rather than with road.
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

/// Top of the small labels (TIME, SCORE).
inline constexpr int kLabelY = 4;

/// Top of the big numbers of the right-hand cluster.
inline constexpr int kValueY = 14;

/// Text size of the numbers: 2 makes the clock readable at arm's length.
inline constexpr int kValueScale = 2;

/// The band no longer carries a state word: the reference does not, and TIME and
/// SCORE stack in one column to give the map its width. The endings are the
/// scene's banners and PAUSE is drawn over the map (see `paintMinimap`).

// --- Tachometer --------------------------------------------------------------
// The reference gauge is a rising staircase of thin bars: cyan where the engine
// is, grey where it is not, and a warmer zone in the last bars of the sweep. The
// staircase is what makes the row read as a gauge rather than a progress bar,
// and thin bars are what let fifteen of them fit in the corner the six wide
// ones used to take.

/// Bars in the tachometer. Fifteen 2-px bars at a 3-px pitch is the reference's
/// density; the count also decides how many distinct rev steps the gauge shows.
inline constexpr int kTachBars = 15;
inline constexpr int kTachBarWidth = 2;
inline constexpr int kTachBarGap = 1;
inline constexpr int kTachBarHeight = 4;

/// The reference's gauge is not one slope: it climbs diagonally for the first
/// bars and then runs flat, which is what makes it read as a gauge face rather
/// than as a ramp. The flat part is the top of the range.
inline constexpr int kTachDiagonalBars = 7;
inline constexpr int kTachRise = 2;
inline constexpr int kTachFlatY = 6;

/// Bars the 0..100% sweep can light. The rest of the row is the over-rev zone
/// the reference leaves dark even at full speed.
inline constexpr int kTachScaleBars = 12;

inline constexpr int kTachX = kMargin;
inline constexpr int kTachWidth =
    kTachBars * kTachBarWidth + (kTachBars - 1) * kTachBarGap;

/// The last bar of the scale lights in the warmer ink: that is the shift point,
/// and one bar is what the reference paints.
inline constexpr int kTachWarmBars = 1;

/// @brief Top of bar `bar`, counted from the left: diagonal, then flat.
[[nodiscard]] constexpr int tachBarY(int bar) {
    if (bar >= kTachDiagonalBars) {
        return kTachFlatY;
    }
    return kTachFlatY + (kTachDiagonalBars - 1 - bar) * kTachRise;
}

// --- Speed -------------------------------------------------------------------

/// The speed is the big number under the tachometer, as in the reference: it
/// shares the left corner with the gauge instead of taking a column of its own.
inline constexpr int kSpeedX = kTachX;
inline constexpr int kSpeedY = 27;
inline constexpr int kSpeedCells = 3;   ///< Up to 300 km/h.
inline constexpr int kSpeedWidth = cellWidth(kSpeedCells, kValueScale);

/**
 * @brief One pixel of drop shadow, drawn behind and below the digits.
 *
 * The band is black, so the shadow cannot be a darker black: it is the offset
 * that gives the number its weight, and the ink named here (`Ink::Black`) is
 * what keeps a light-backed surface honest if one ever draws the band.
 */
inline constexpr int kSpeedShadow = 1;

/// The unit label sits after the number and a little lower, so the two read as
/// one line without the unit competing with the digits.
inline constexpr int kUnitX = kSpeedX + kSpeedWidth + 2;
inline constexpr int kUnitY = kSpeedY + 4;
inline constexpr int kUnitCells = 4;    ///< "KM/H": the font has no lower case.

// --- The LOW/HI tower --------------------------------------------------------
// Two stacked blocks, one per gear, with the label above and below them: the
// reference's two triangles, drawn as rectangular blocks because the band has
// no triangle primitive and a block reads the same at this size. The active
// block is lit; the other is dim, so the current gear is a filled shape and not
// a word to be read.

/// Left edge of the tower, one margin past the speed's unit label.
inline constexpr int kGearX = kUnitX + cellWidth(kUnitCells, 1) + kMargin;

/// Character cells in a gear word: "LOW" is the widest, "HI" is centred in the
/// same column so the tower does not move when the gear changes.
inline constexpr int kGearCells = 3;

/// Width of a gear word, and of a block: the tower is as wide as its label.
inline constexpr int kGearWidth = cellWidth(kGearCells, 1);

/// Top of the "LOW" label.
inline constexpr int kGearY = 3;

/// Height of one trapezoid: four two-pixel rows, so the slope reads at this size.
inline constexpr int kGearBlockHeight = 8;
inline constexpr int kGearTrapezoidRows = 4;

/// Top of the upper block (LOW's) and of the lower one (HI's). The one-pixel
/// gap is the seam the eye reads the two halves by.
inline constexpr int kGearLowBlockY = kGearY + kGlyphHeight + 1;
inline constexpr int kGearHighBlockY = kGearLowBlockY + kGearBlockHeight + 1;

/// Top of the "HI" label, under the lower block.
inline constexpr int kGearHighLabelY = kGearHighBlockY + kGearBlockHeight + 1;

// --- Right cluster: the minimap, then TIME and SCORE -------------------------
// These three are positioned from the frame's right edge at draw time, so a wider
// canvas gives the space to the gap rather than to the numbers. The map takes the
// corner; the clock and the score stand to its left.

/// The minimap's box: a WIDE box, as the reference draws it. The circuit is
/// normalised to a square first (`Minimap.h`), then each axis is scaled to its
/// own radius -- a track drawn to fill a wide box is the reference's own
/// distortion, and a 30-px square map was the first version's apology for it.
inline constexpr int kMapWidth = 78;
inline constexpr int kMapHeight = 28;

/// The widest the map grows on a wide canvas: past this the loop is a ribbon and
/// the band is mostly empty frame.
inline constexpr int kMapMaxWidth = 110;
inline constexpr int kMapY = 8;

/// Pixels from the map's centre to the loop's edge, one per axis: the drawing
/// area, not the box, so the line never touches the frame.
inline constexpr int kMapRadiusY = kMapHeight / 2 - 2;

/// Gap between the info column and the map.
inline constexpr int kMapGap = 4;

inline constexpr int kScoreCells = 5;   ///< Up to 99999 points.
inline constexpr int kScoreWidth = cellWidth(kScoreCells, kValueScale);
inline constexpr int kTimeCells = 2;    ///< Up to 99 s.
inline constexpr int kTimeWidth = cellWidth(kTimeCells, kValueScale);

/// TIME above SCORE in ONE column, as the reference stacks them: that column is
/// as wide as the score's five digits, which is what lets the map be wide.
inline constexpr int kInfoX = 96;
inline constexpr int kTimeLabelY = 1;
inline constexpr int kTimeValueY = 8;
inline constexpr int kScoreLabelY = 22;
inline constexpr int kScoreValueY = 29;

/// @brief The minimap's width on a canvas `width` px wide.
///
/// The map is the one element that grows with the frame: the info column is
/// fixed and the extra pixels become map, up to a cap. That is what keeps a
/// 320-px window from being a 240-px band with a hole in the middle.
[[nodiscard]] constexpr int mapWidth(int width) {
    const int room = width - kMargin - (kInfoX + kScoreWidth) - kMapGap;
    const int capped = room > kMapMaxWidth ? kMapMaxWidth : room;
    return capped < kMapWidth ? kMapWidth : capped;
}

/// @brief Left edge of the minimap's box on a canvas `width` px wide.
[[nodiscard]] constexpr int mapX(int width) {
    return width - kMargin - mapWidth(width);
}

/// @brief Half the drawing area of the map, horizontally, on `width` px.
[[nodiscard]] constexpr int mapRadiusX(int width) {
    return mapWidth(width) / 2 - 2;
}

// --- Contract checks ---------------------------------------------------------
// Every check below runs against the 240-px canvas. A tighter canvas is not
// built, and every wider one only gains room, so one compilation proves both.

static_assert(kTachX == kMargin,
              "HudLayout: the tachometer must start at the frame margin");

// The staircase must climb without leaving the band, and its lowest bar must
// clear the speed's shadow.
static_assert(tachBarY(0) >= kTachFlatY,
              "HudLayout: the diagonal bars must climb towards the flat top");
static_assert(tachBarY(0) + kTachBarHeight <= kSpeedY,
              "HudLayout: the tachometer must clear the speed's shadow");
static_assert(kTachScaleBars <= kTachBars,
              "HudLayout: the lit scale cannot be longer than the row");

// Speed, shadow and unit must all end before the tower starts.
static_assert(kSpeedX + kSpeedWidth + kSpeedShadow <= kGearX,
              "HudLayout: the speed's shadow must not reach the gear tower");
static_assert(kUnitX == kSpeedX + kSpeedWidth + 2,
              "HudLayout: the unit label must follow the speed after a two-pixel gap");
static_assert(kTachX + kTachWidth + kMargin <= kGearX,
              "HudLayout: the tachometer must not reach the gear tower");
static_assert(kUnitX + cellWidth(kUnitCells, 1) < kGearX,
              "HudLayout: the unit label must not reach the gear tower");
static_assert(kSpeedY + kGlyphHeight * kValueScale <= kBandHeight,
              "HudLayout: the speed must stay inside the band");

// The tower: label, block, block, label, inside the band and inside its column.
static_assert(kGearY + kGlyphHeight <= kGearLowBlockY,
              "HudLayout: the LOW label must clear the upper block");
static_assert(kGearLowBlockY + kGearBlockHeight < kGearHighBlockY,
              "HudLayout: the two blocks need a seam between them");
static_assert(kGearHighBlockY + kGearBlockHeight <= kGearHighLabelY,
              "HudLayout: the lower block must clear the HI label");
static_assert(kGearHighLabelY + kGlyphHeight <= kBandHeight,
              "HudLayout: the HI label must stay inside the band");
static_assert(kGearX + kGearWidth < kInfoX,
              "HudLayout: the gear tower must not reach the info column");

// The info column fits between the tower and the map, and the map ends at the
// frame margin.
static_assert(kInfoX + kScoreWidth <= mapX(kNarrowestWidth) - 1,
              "HudLayout: the info column must end before the minimap starts");
static_assert(kInfoX + kTimeWidth <= mapX(kNarrowestWidth) - 1,
              "HudLayout: the clock must fit the info column");
static_assert(mapX(kNarrowestWidth) + mapWidth(kNarrowestWidth) ==
                  kNarrowestWidth - kMargin,
              "HudLayout: the minimap must end at the frame margin");
static_assert(mapWidth(kNarrowestWidth) >= kMapWidth,
              "HudLayout: the narrowest canvas still gets the full map");
static_assert(mapWidth(320) <= kMapMaxWidth,
              "HudLayout: the map stops growing at its cap");

// Vertical: the two label/value pairs stack inside the band, and the map inside
// it too without touching the frame's top edge.
static_assert(kTimeLabelY + kGlyphHeight <= kTimeValueY,
              "HudLayout: the TIME label must clear its number");
static_assert(kTimeValueY + kGlyphHeight * kValueScale <= kScoreLabelY,
              "HudLayout: the clock must clear the SCORE label");
static_assert(kScoreLabelY + kGlyphHeight <= kScoreValueY,
              "HudLayout: the SCORE label must clear its number");
static_assert(kScoreValueY + kGlyphHeight * kValueScale <= kBandHeight,
              "HudLayout: the score must stay inside the band");
static_assert(kMapY >= 1 && kMapY + kMapHeight <= kBandHeight,
              "HudLayout: the minimap must stay inside the band");
static_assert(mapRadiusX(kNarrowestWidth) >= 3 && kMapRadiusY >= 3,
              "HudLayout: the minimap needs room to be a shape");

// The band against the road: it may not reach the horizon. The share comes from
// the projection itself rather than a copy of its number, so a road that moves
// its horizon cannot leave the band hanging over the tarmac.
static_assert(kBandHeight * 100 < kNarrowestHeight * road::kHorizonPercent,
              "HudLayout: the band must stay above the road's horizon");

}  // namespace f1::hud
