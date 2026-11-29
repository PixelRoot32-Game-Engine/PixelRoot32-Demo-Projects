/**
 * @file HudLayout.h
 * @brief The HUD's geometry, taken from the original's own tile band.
 *
 * The original F-1 Race draws its HUD as four rows of background tiles at
 * nametable rows 2..5 — a 32-pixel band that starts at y = 16, with sky above
 * it — and the demo keeps those numbers instead of inventing a band of its own.
 * The element columns come from the same dump, in tiles:
 *
 *     tach     cols  3..10   (x  24.. 87), three rows tall
 *     speed    cols  6.. 8   (x  48.. 71), two tiles tall, right aligned
 *     km/h     cols  9..10   (x  72.. 87), two lines
 *     LOW      col  12..13   (x  96..111), label above its trapezoid
 *     HI       col  12..13   (x  96..111), label below its trapezoid
 *     TIME     cols 16..19   (x 128..159), value under the label
 *     SCORE    cols 15..19   (x 120..159), value under the label
 *     map      cols 21..29   (x 168..239), four rows tall
 *
 * The font of the band is the original's too: one character per 8-pixel cell,
 * seven pixels tall. The engine's face is five wide, so the painter advances a
 * cell at a time instead of letting the face's own spacing decide the column.
 *
 * Every number is checked at compile time against the narrowest canvas the demo
 * builds for (240 px), so a column that stops fitting fails the build with a
 * sentence instead of drawing over its neighbour on the square panel.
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

/// One character of the band occupies a whole tile cell, exactly as the original
/// spaces its text: `TIME` is four cells wide, not four advances of a 5-px face.
inline constexpr int kCellAdvance = 8;

/// @brief Drawn width of `cells` characters on the band.
[[nodiscard]] constexpr int cellWidth(int cells) {
    return cells * kCellAdvance;
}

/// @brief Drawn width of `cells` characters of the engine's own face.
///
/// The band advances on its own cell grid, but the title screen and the menus use
/// the engine's 5-px face, so they measure with this one.
[[nodiscard]] constexpr int fontWidth(int cells, int scale) {
    return cells * (kGlyphWidth + kGlyphSpacing) * scale - kGlyphSpacing * scale;
}

// --- The band ----------------------------------------------------------------

/// Top of the black band. The original leaves two tile rows of sky above it.
inline constexpr int kBandTop = 16;

/// Height of the band: four tile rows, the original's HUD block.
inline constexpr int kBandHeight = 32;
inline constexpr int kBandBottom = kBandTop + kBandHeight;

/// The band does not touch the frame: the original's black field runs from x=16
/// to x=239 on a 256-px screen, so it is inset by 16/256 of the width on each
/// side. That proportion is kept instead of a fixed number, so the band reads the
/// same on the square panel and on the wide window.
inline constexpr int kBandInsetNumerator = 16;
inline constexpr int kBandInsetDenominator = 256;

/// @brief Left/right edge of the band's black field on a canvas `width` px wide.
[[nodiscard]] constexpr int bandLeft(int width) {
    return width * kBandInsetNumerator / kBandInsetDenominator;
}

[[nodiscard]] constexpr int bandRight(int width) {
    return width - bandLeft(width);
}

/// @brief Width of the band's black field.
[[nodiscard]] constexpr int bandWidth(int width) {
    return bandRight(width) - bandLeft(width);
}

/// @brief Absolute column of a band-relative one.
[[nodiscard]] constexpr int column(int width, int relative) {
    return bandLeft(width) + relative;
}

// --- The tachometer ----------------------------------------------------------

/// Columns are measured from the band's LEFT EDGE, not from the frame: the
/// original's field starts at x=16 of 256 and every element sits at a fixed
/// offset inside it, so shifting the band shifts the whole cluster with it.
inline constexpr int kBandGap = 8;   ///< From the field's edge to the first bar.

/// Left edge of the first bar, relative to the band.
inline constexpr int kTachX = 24 - 16;

/// Bars the row holds: sixteen, at four-pixel pitch.
inline constexpr int kTachBars = 16;
inline constexpr int kTachPitch = 4;
inline constexpr int kTachBarWidth = 3;
inline constexpr int kTachBarHeight = 6;

/// Bar tops: four bars climb, the rest run flat. The originals's gauge is a ramp
/// into a straight top, not one even slope.
inline constexpr int kTachDiagonalBars = 4;
inline constexpr int kTachRise = 4;
inline constexpr int kTachFlatY = kBandTop + 8;

/// The lit scale. The last bars of it light in the warm ink; the range past the
/// scale stays dark even at full speed, as the original shows.
inline constexpr int kTachScaleBars = 15;
inline constexpr int kTachWarmBars = 4;

/// @brief Top of bar `bar`, counted from the left: diagonal, then flat.
[[nodiscard]] constexpr int tachBarY(int bar) {
    if (bar >= kTachDiagonalBars) {
        return kTachFlatY;
    }
    return kTachFlatY + (kTachDiagonalBars - 1 - bar) * kTachRise;
}

// --- The speed readout -------------------------------------------------------

/// Right edge of the number: the original right-aligns it against `km/h`.
inline constexpr int kSpeedRight = 72 - 16;

/// Digits are two tiles tall, so a three-digit reading is 24 px wide.
inline constexpr int kSpeedDigitWidth = 8;
inline constexpr int kSpeedDigitHeight = 16;
inline constexpr int kSpeedDigits = 3;
inline constexpr int kSpeedY = kBandTop + 16;

/// `km/h`, in the original's two lines: the unit above the stroke.
inline constexpr int kUnitX = 72 - 16;
inline constexpr int kUnitY = kBandTop + 16;

// --- The LOW/HI tower --------------------------------------------------------

inline constexpr int kGearX = 96 - 16;
inline constexpr int kGearWidth = 16;
inline constexpr int kLowLabelY = kBandTop;
inline constexpr int kLowTrapezoidY = kBandTop + 9;
inline constexpr int kHighTrapezoidY = kBandTop + 18;
inline constexpr int kHighLabelY = kBandTop + 24;

/// One trapezoid: four one-pixel rows, narrowing by one pixel each row -- the
/// shape the original's two tiles draw.
inline constexpr int kTrapezoidRows = 4;
inline constexpr int kTrapezoidWidest = 13;

// --- TIME and SCORE ----------------------------------------------------------

inline constexpr int kTimeLabelX = 128 - 16;
inline constexpr int kTimeLabelY = kBandTop;
inline constexpr int kScoreLabelX = 120 - 16;
inline constexpr int kScoreLabelY = kBandTop + 16;

/// Both readings are centred on the same column, under their labels.
inline constexpr int kValueCentreX = 144 - 16;
inline constexpr int kTimeValueY = kBandTop + 8;
inline constexpr int kScoreValueY = kBandTop + 24;

// --- The circuit map ---------------------------------------------------------

/// The original's map is nine by four tiles inside a 224-px band. It is the one
/// element that gives way when the canvas is narrower than the console's 256, and
/// the one that grows when it is wider: everything else keeps its own columns.
inline constexpr int kMapMinWidth = 48;
inline constexpr int kMapWidth = 72;
inline constexpr int kMapHeight = 32;

/// The widest the map grows on a wide canvas. Three times its height is as far as
/// the original's nine-by-four box can stretch before the loop reads as a ribbon;
/// past that the extra pixels are better spent as black inside the band.
inline constexpr int kMapMaxWidth = 96;
inline constexpr int kMapY = kBandTop;

/// The right margin the original keeps outside its map.
inline constexpr int kMargin = 1;

/// @brief The minimap's width on a canvas `width` px wide.
///
/// The map ends at the band's right edge, as the original's does, and takes
/// whatever the readouts leave: the readouts keep their columns and the rest is
/// map, up to a cap. That is what keeps a 320-px window from being a 240-px band
/// with a hole in it.
[[nodiscard]] constexpr int mapWidth(int width) {
    const int room =
        bandRight(width) - kMargin - column(width, kValueCentreX + kCellAdvance * 2) - 4;
    const int capped = room > kMapMaxWidth ? kMapMaxWidth : room;
    return capped < kMapMinWidth ? kMapMinWidth : capped;
}

/// @brief Left edge of the minimap's box on a canvas `width` px wide.
[[nodiscard]] constexpr int mapX(int width) {
    return bandRight(width) - kMargin - mapWidth(width);
}

/// @brief Half the drawing area of the map, horizontally, on `width` px.
[[nodiscard]] constexpr int mapRadiusX(int width) {
    return mapWidth(width) / 2 - 3;
}

/// @brief Half the drawing area of the map, vertically.
inline constexpr int kMapRadiusY = kMapHeight / 2 - 3;

// --- Build-time proof --------------------------------------------------------

static_assert(kBandTop >= 0, "HudLayout: the band cannot start above the frame");
static_assert(kBandBottom <= kNarrowestHeight / 2,
              "HudLayout: the band must leave the road most of the frame");
static_assert(kTachBarWidth + 1 == kTachPitch,
              "HudLayout: the bars need one pixel of black between them");
static_assert(kTachX + kTachDiagonalBars * kTachPitch <= kSpeedRight - kSpeedDigits * kSpeedDigitWidth,
              "HudLayout: the diagonal bars must end before the speed's own columns");
static_assert(kTachX + kTachBars * kTachPitch <= kGearX,
              "HudLayout: the tachometer must end before the gear tower");
static_assert(kTachScaleBars <= kTachBars,
              "HudLayout: the lit scale cannot be longer than the row");
static_assert(kSpeedRight + kCellAdvance * 2 <= kGearX,
              "HudLayout: the speed and its unit must clear the gear tower");
static_assert(kGearX + kGearWidth <= kTimeLabelX,
              "HudLayout: the gear tower must clear the TIME column");
static_assert(kTimeLabelX + cellWidth(4) <= mapX(kNarrowestWidth),
              "HudLayout: TIME must clear the map on the narrowest canvas");
static_assert(kScoreLabelX + cellWidth(5) <= mapX(kNarrowestWidth),
              "HudLayout: SCORE must clear the map on the narrowest canvas");
static_assert(kScoreValueY + kGlyphHeight <= kBandBottom,
              "HudLayout: the score must stay inside the band");
static_assert(kUnitY + 2 * kGlyphHeight <= kBandBottom,
              "HudLayout: the two-line unit must stay inside the band");
static_assert(kMapY + kMapHeight <= kBandBottom,
              "HudLayout: the minimap must stay inside the band");
static_assert(bandLeft(kNarrowestWidth) > 0,
              "HudLayout: the band must be inset from the frame edge");
static_assert(mapX(kNarrowestWidth) + mapWidth(kNarrowestWidth) ==
                  bandRight(kNarrowestWidth) - kMargin,
              "HudLayout: the minimap must end at the band's own margin");
static_assert(mapX(kNarrowestWidth) > column(kNarrowestWidth, kValueCentreX) + kCellAdvance,
              "HudLayout: the minimap must clear the readouts");
static_assert(mapWidth(kNarrowestWidth) >= kMapMinWidth,
              "HudLayout: the narrowest canvas still gets a legible map");
static_assert(mapWidth(320) <= kMapMaxWidth,
              "HudLayout: the map stops growing at its cap");
static_assert(mapRadiusX(kNarrowestWidth) >= 3 && kMapRadiusY >= 3,
              "HudLayout: the minimap needs room to be a shape");

} // namespace f1::hud
