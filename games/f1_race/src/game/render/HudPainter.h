/**
 * @file HudPainter.h
 * @brief The band's drawing, with no renderer in it.
 *
 * A template over a surface, the same way `road::paint` is: the demo forwards to
 * `Renderer`, `tools/preview_road.cpp` forwards to a bitmap, and a host test
 * forwards to a recorder that asserts the commands.
 *
 * Every position comes from `HudLayout.h`, so the compile-time checks and the
 * drawing cannot disagree about where a column is, and the composition is the
 * original's — see that file for the tile dump the numbers come from.
 */
#pragma once

#include <cstdint>
#include <cstdio>

#include "game/render/HudLayout.h"
#include "game/rules/Gears.h"
#include "game/rules/Minimap.h"
#include "game/rules/Race.h"

namespace f1::hud {

/// The inks a surface-agnostic painter can ask for. Named rather than numbered
/// so each surface maps them: the demo to engine `Color`s, the preview to RGB
/// values, a test to strings. The band's own colours are the ROM's: cyan for the
/// lit gauge and the unit, salmon for the lit gear and the map, white for text,
/// grey for what is dim, and the accent for a reading the driver acts on.
enum class Ink : std::uint8_t { Black, White, Gray, Cyan, Red, Orange, Accent, Green };

/// Score wider than its column would run under the frame edge, so the display
/// saturates instead: a number that stops climbing is honest, a clipped one is
/// not.
inline constexpr std::uint32_t kMaxScoreShown = 99999;

/// Clock wider than its column is a data problem, not a display one; the band
/// shows the ceiling rather than overlapping the score.
inline constexpr int kMaxSecondsShown = 99;

/**
 * @brief Draws `text` one character per tile cell.
 *
 * The original's band spaces its text on an 8-pixel grid; the engine's face
 * advances five plus one, which would fit four characters where the dump has
 * four tiles and eight where it has eight. Drawing a character at a time keeps
 * the columns the layout proves.
 */
template <class Target>
void paintCells(Target& target, const char* text, int x, int y, Ink ink) {
    char glyph[2] = {'\0', '\0'};
    int cell = 0;
    for (const char* cursor = text; *cursor != '\0'; ++cursor, ++cell) {
        glyph[0] = *cursor;
        target.text(glyph, x + cell * kCellAdvance, y, 1, ink);
    }
}

/**
 * @brief The unit block, traced from the original's four tiles.
 *
 * 16 x 16, one bit per pixel, bit 15 leftmost: the ROM's tiles `$3D $3E` over
 * `$3F $40` at the HUD's unit column, which spell `km` over `/h` in a face the
 * engine's upper-case font does not have. Keeping it as art rather than text is
 * what lets the band print the original's lower case without a second typeface.
 */
inline constexpr int kUnitWidth = 16;
inline constexpr int kUnitHeight = 16;
inline constexpr std::uint16_t kUnitRows[kUnitHeight] = {
    0x0000, 0xC000, 0xD000, 0xD000, 0xE6C2, 0xF7C4, 0xD548, 0xD550,
    0x0020, 0x0058, 0x0098, 0x011E, 0x021A, 0x041A, 0x081A, 0x0000,
};

/// @brief Draws the unit block with `ink`, one run per row.
template <class Target>
void paintUnit(Target& target, int x, int y, Ink ink) {
    for (int row = 0; row < kUnitHeight; ++row) {
        const std::uint16_t bits = kUnitRows[row];
        if (bits == 0) {
            continue;
        }
        int runStart = -1;
        for (int col = 0; col <= kUnitWidth; ++col) {
            const bool on = col < kUnitWidth && (bits & (0x8000u >> col)) != 0;
            if (on && runStart < 0) {
                runStart = col;
            } else if (!on && runStart >= 0) {
                target.rect(x + runStart, y + row, col - runStart, 1, ink);
                runStart = -1;
            }
        }
    }
}

/// @brief Drawn width of a number of `digits` in the band's cell grid.
[[nodiscard]] constexpr int numberWidth(int digits) {
    return digits * kCellAdvance;
}

/**
 * @brief Draws one 8x16 readout digit out of seven two-pixel segments.
 *
 * The original's speed is two tiles tall and one tile wide per digit; a scaled
 * copy of the 5x7 face would be sixteen wide and would not fit between the gear
 * tower and the gauge. Segments are also what the ROM's own tiles look like.
 */
template <class Target>
void paintDigit(Target& target, int x, int y, int digit, Ink ink) {
    // Segment bits, MSB first: top, upper-right, lower-right, bottom,
    // lower-left, upper-left, middle.
    constexpr std::uint8_t kMasks[10] = {0x7Eu, 0x30u, 0x6Du, 0x79u, 0x33u,
                                         0x5Bu, 0x5Fu, 0x70u, 0x7Fu, 0x7Bu};
    const std::uint8_t mask = kMasks[digit % 10];
    const auto on = [&](int bit) { return (mask & (0x40u >> bit)) != 0; };

    // A seven-segment "1" is the right-hand stroke alone, which reads as the
    // neighbour's left edge at this size; the original centres it, so this does
    // too.
    if (digit % 10 == 1) {
        target.rect(x + 3, y, 2, kSpeedDigitHeight, ink);
        return;
    }

    // One-pixel strokes: at eight pixels wide and sixteen tall a two-pixel
    // stroke closes the counters and the digit reads as a block. This is the
    // weight the original's own readout tiles use.
    if (on(0)) {
        target.rect(x + 1, y, 6, 1, ink);
    }
    if (on(1)) {
        target.rect(x + 7, y + 1, 1, 6, ink);
    }
    if (on(2)) {
        target.rect(x + 7, y + 9, 1, 6, ink);
    }
    if (on(3)) {
        target.rect(x + 1, y + 15, 6, 1, ink);
    }
    if (on(4)) {
        target.rect(x, y + 9, 1, 6, ink);
    }
    if (on(5)) {
        target.rect(x, y + 1, 1, 6, ink);
    }
    if (on(6)) {
        target.rect(x + 1, y + 7, 6, 1, ink);
    }
}

/**
 * @brief Draws `value` right-aligned against `right`, in the big readout digits.
 *
 * Saturated rather than clipped: a number that stops climbing is honest.
 */
template <class Target>
void paintNumber(Target& target, int value, int right, int y, int digits, Ink ink) {
    int limit = 1;
    for (int i = 0; i < digits; ++i) {
        limit *= 10;
    }
    const int shown = value > limit - 1 ? limit - 1 : (value < 0 ? 0 : value);
    int divisor = 1;
    for (int i = 1; i < digits; ++i) {
        divisor *= 10;
    }
    for (int i = 0; i < digits; ++i) {
        const int x = right - (digits - i) * kSpeedDigitWidth;
        // A leading zero would read as a digit the driver is using; the original
        // leaves the higher cells blank instead.
        const bool blank = i == 0 && shown < divisor && digits > 1;
        if (!blank) {
            paintDigit(target, x, y, (shown / divisor) % 10, ink);
        }
        divisor /= 10;
        if (divisor == 0) {
            divisor = 1;
        }
    }
}

/**
 * @brief Draws the band's readouts, without the circuit map.
 *
 * Split from `paintMinimap` for one reason: the native profile bills the map
 * alone, and a figure taken by subtracting two whole-band timings is a figure
 * with two errors in it. Every caller other than the profiler wants `paint`.
 */
template <class Target>
void paintBand(Target& target, int width, const Race& race, const GearBox& gears) {
    // The black field is inset: the original's runs from x=16 to x=239 of 256.
    target.rect(bandLeft(width), kBandTop, bandWidth(width), kBandHeight, Ink::Black);

    // Tachometer: a share of HI's top, so the sweep means "how fast" rather than
    // "how far into this gear". Only the scale lights; the bar past it is the
    // over-rev zone the original keeps dark. The warm bars are the shift point.
    const int filled = gears.percentOfTop() * kTachScaleBars / 100;
    for (int bar = 0; bar < kTachBars; ++bar) {
        Ink ink = Ink::Gray;
        if (bar < filled) {
            ink = bar >= kTachScaleBars - kTachWarmBars ? Ink::Accent : Ink::Cyan;
        }
        target.rect(column(width, kTachX) + bar * kTachPitch, tachBarY(bar), kTachBarWidth,
                    kTachBarHeight, ink);
    }

    // Speed, right-aligned against the unit, in the two-tile readout digits.
    // The original paints the speed in the same salmon as the map and the lit
    // gear, which is what makes the band read as one instrument.
    paintNumber(target, gears.kmh(), column(width, kSpeedRight), kSpeedY, kSpeedDigits,
                Ink::Orange);
    // The unit is the original's own four-tile block: "km" over "/h".
    paintUnit(target, column(width, kUnitX), kUnitY, Ink::Cyan);

    // The tower: the LOW label over a trapezoid that points down, the HI label
    // under one that points up, and the gear in use lit.
    const bool high = gears.gear() == Gear::High;
    paintCells(target, "LOW", column(width, kGearX), kLowLabelY, Ink::Cyan);
    for (int row = 0; row < kTrapezoidRows; ++row) {
        const int inset = row;
        target.rect(column(width, kGearX) + inset, kLowTrapezoidY + row,
                    kTrapezoidWidest - 2 * inset, 1, high ? Ink::Gray : Ink::Orange);
    }
    for (int row = 0; row < kTrapezoidRows; ++row) {
        const int inset = kTrapezoidRows - 1 - row;
        target.rect(column(width, kGearX) + inset, kHighTrapezoidY + row,
                    kTrapezoidWidest - 2 * inset, 1, high ? Ink::Orange : Ink::Gray);
    }
    paintCells(target, "HI", column(width, kGearX), kHighLabelY, Ink::Cyan);

    // Wide enough for a 10-digit score plus its terminator.
    char buffer[12];

    // TIME above SCORE, both values centred under their labels.
    const int seconds = race.secondsLeft();
    const int shownSeconds = seconds > kMaxSecondsShown ? kMaxSecondsShown : seconds;
    std::snprintf(buffer, sizeof(buffer), "%02d", shownSeconds);
    paintCells(target, "TIME", column(width, kTimeLabelX), kTimeLabelY, Ink::White);
    paintCells(target, buffer, column(width, kValueCentreX) - numberWidth(2) / 2,
               kTimeValueY,
               Ink::Accent);

    const std::uint32_t score = race.score();
    std::snprintf(buffer, sizeof(buffer), "%u",
                  static_cast<unsigned>(score > kMaxScoreShown ? kMaxScoreShown : score));
    paintCells(target, "SCORE", column(width, kScoreLabelX), kScoreLabelY, Ink::White);
    const int scoreDigits = static_cast<int>(std::snprintf(nullptr, 0, "%u",
        static_cast<unsigned>(score > kMaxScoreShown ? kMaxScoreShown : score)));
    paintCells(target, buffer, column(width, kValueCentreX) - numberWidth(scoreDigits) / 2,
               kScoreValueY, Ink::Accent);
}

/**
 * @brief The circuit, seen from above: the road's own table walked flat, with
 *        the car's place on it and the start/finish line marked.
 *
 * The loop closes because the table does, and the dot is one of the loop's own
 * points, so it cannot drift off the line.
 *
 * The line is point 0 of the walk: `Minimap.h` samples before stepping, so index
 * 0 is where the lap starts and where it comes back to. `startMarker` also hands
 * the lap's direction there, and the band draws a five-pixel bar ACROSS that
 * direction -- a finish line, not another dot.
 *
 * The inks are the original's: the loop in the salmon the ROM paints its own
 * course line, the finish in cyan (the ROM's second marker colour) and the car
 * in white, so the two markers cannot be confused at a glance.
 */
struct MapFrame {
    int left;   ///< Column of the shape's origin.
    int top;    ///< Row of the shape's origin.
    int halfX;  ///< Largest |x| in the shape, at least 1.
    int halfY;  ///< Largest |y| in the shape, at least 1.
};

inline MapFrame mapFrame(int width, const minimap::Shape& map) {
    int halfX = 1;
    int halfY = 1;
    for (int i = 0; i < minimap::kPoints; ++i) {
        const int ax = map.x[i] < 0 ? -map.x[i] : map.x[i];
        const int ay = map.y[i] < 0 ? -map.y[i] : map.y[i];
        halfX = ax > halfX ? ax : halfX;
        halfY = ay > halfY ? ay : halfY;
    }
    return MapFrame{mapX(width) + mapWidth(width) / 2, kMapY + kMapHeight / 2, halfX,
                    halfY};
}

inline int mapColumn(const MapFrame& frame, int value, int width) {
    return frame.left + value * mapRadiusX(width) / frame.halfX;
}

inline int mapRow(const MapFrame& frame, int value) {
    return frame.top + value * kMapRadiusY / frame.halfY;
}

template <class Target>
void paintMinimap(Target& target, int width, const minimap::Shape& map, int dot,
                  bool paused = false) {
    const MapFrame frame = mapFrame(width, map);
    int previousX = 0;
    int previousY = 0;
    for (int i = 0; i <= minimap::kPoints; ++i) {
        const int point = i % minimap::kPoints;
        const int x = mapColumn(frame, map.x[point], width);
        const int y = mapRow(frame, map.y[point]);
        if (i > 0) {
            target.line(previousX, previousY, x, y, Ink::Orange);
        }
        previousX = x;
        previousY = y;
    }

    // The finish: the walk's origin and the direction the lap leaves it in, drawn
    // as a bar across that direction so it reads as a line across the track at
    // any orientation of the map.
    const minimap::StartMarker start = minimap::startMarker(map);
    const int lineX = mapColumn(frame, start.x, width);
    const int lineY = mapRow(frame, start.y);
    const int alongX = start.dx == 0 ? 0 : (start.dx > 0 ? 1 : -1);
    const int alongY = start.dy == 0 ? 0 : (start.dy > 0 ? 1 : -1);
    for (int step = -2; step <= 2; ++step) {
        target.rect(lineX - alongY * step, lineY + alongX * step, 1, 1, Ink::Cyan);
    }

    // The car last, so it stays visible on the frame it is sitting on the line.
    const int car = dot < 0 ? 0 : (dot >= minimap::kPoints ? minimap::kPoints - 1 : dot);
    target.rect(mapColumn(frame, map.x[car], width) - 1, mapRow(frame, map.y[car]) - 1, 3, 3,
                Ink::White);

    if (paused) {
        // PAUSE is drawn over the map, not over the readouts: the map is the one
        // thing the original keeps silent, and covering it says "frozen" without
        // hiding a number the driver might be watching.
        target.rect(mapX(width), kMapY, mapWidth(width), kMapHeight, Ink::Black);
        const int pauseWidth = cellWidth(5);
        target.text("PAUSE", mapX(width) + (mapWidth(width) - pauseWidth) / 2,
                    kMapY + kMapHeight / 2 - kGlyphHeight / 2, 1, Ink::White);
    }
}

/**
 * @brief Draws the whole band at the top of a frame `width` px wide.
 *
 * The order is band then map, and nothing between them can overlap: the
 * compile-time checks in `HudLayout.h` keep the map off the readouts at the
 * narrowest canvas.
 */
template <class Target>
void paint(Target& target, int width, const Race& race, const GearBox& gears,
           const minimap::Shape& map, int dot) {
    paintBand(target, width, race, gears);
    paintMinimap(target, width, map, dot);
}

} // namespace f1::hud
