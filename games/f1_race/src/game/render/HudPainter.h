/**
 * @file HudPainter.h
 * @brief The band's drawing, with no renderer in it.
 *
 * The HUD used to be a `.cpp` that only the demo could call, which meant nobody
 * had ever seen the band outside the panel and nothing could check what it drew.
 * Here it is a template over a surface, the same way `road::paint` is: the demo
 * forwards to `Renderer`, `tools/preview_road.cpp` forwards to a bitmap, and a
 * host test forwards to a recorder that asserts the commands.
 *
 * Every position comes from `HudLayout.h`, so the compile-time checks and the
 * drawing cannot disagree about where a column is.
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
/// values, a test to strings. The band uses white for text and the start marker,
/// cyan for the gauge's sweep and the car's dot, orange for the top of the rev
/// range, red for the lit gear, the map and the speed, and grey for what is dim.
/// The title keeps the red of its name and the accent that marks the chosen
/// level.
enum class Ink : std::uint8_t { Black, White, Gray, Cyan, Red, Orange, Accent };

/// Score wider than its column would run under the frame edge, so the display
/// saturates instead: a number that stops climbing is honest, a clipped one is
/// not.
inline constexpr std::uint32_t kMaxScoreShown = 99999;

/// Clock wider than its column (over 99 s) is a data problem, not a display one;
/// the band shows the ceiling rather than overlapping the score.
inline constexpr int kMaxSecondsShown = 99;

/**
 * @brief Draws the band's readouts, without the circuit map.
 *
 * Split from `paintMinimap` for one reason: the native profile bills the map
 * alone, and a figure taken by subtracting two whole-band timings is a figure
 * with two errors in it. Every caller other than the profiler wants `paint`.
 */
template <class Target>
void paintBand(Target& target, int width, const Race& race, const GearBox& gears) {
    target.rect(0, 0, width, kBandHeight, Ink::Black);

    // Tachometer: a share of HI's top, so the sweep means "how fast" rather than
    // "how far into this gear". Only the scale lights; the bars past it are the
    // over-rev zone the reference keeps dark. The last lit bar is the shift point.
    const int filled = gears.percentOfTop() * kTachScaleBars / 100;
    for (int bar = 0; bar < kTachBars; ++bar) {
        Ink ink = Ink::Gray;
        if (bar < filled) {
            ink = bar >= kTachScaleBars - kTachWarmBars ? Ink::Accent : Ink::Cyan;
        }
        target.rect(kTachX + bar * (kTachBarWidth + kTachBarGap), tachBarY(bar),
                    kTachBarWidth, kTachBarHeight, ink);
    }

    // The tower: two triangles, as the reference draws them -- the LOW one points
    // down, the HI one points up, and the gear in use is the lit one. Three
    // stacked rows are a triangle at this size and need no primitive the band
    // does not already have.
    const bool high = gears.gear() == Gear::High;
    target.text("LOW", kGearX, kGearY, 1, Ink::Cyan);
    for (int row = 0; row < kGearTrapezoidRows; ++row) {
        const int inset = row * (kGearWidth / 8);
        target.rect(kGearX + inset, kGearLowBlockY + row * 2, kGearWidth - 2 * inset, 2,
                    high ? Ink::Gray : Ink::Red);
    }
    for (int row = 0; row < kGearTrapezoidRows; ++row) {
        const int inset = (kGearTrapezoidRows - 1 - row) * (kGearWidth / 8);
        target.rect(kGearX + inset, kGearHighBlockY + row * 2, kGearWidth - 2 * inset, 2,
                    high ? Ink::Red : Ink::Gray);
    }
    target.text("HI", kGearX, kGearHighLabelY, 1, Ink::Cyan);

    // Wide enough for a 10-digit score plus its terminator.
    char buffer[12];
    std::snprintf(buffer, sizeof(buffer), "%d", gears.kmh());
    // The shadow first, so the digits cover it: a black copy one pixel down and
    // to the right is what gives the number its weight on a lit surface.
    target.text(buffer, kSpeedX + kSpeedShadow, kSpeedY + kSpeedShadow, kValueScale, Ink::Black);
    target.text(buffer, kSpeedX, kSpeedY, kValueScale, Ink::Red);
    // The engine font is upper case only: "KM/H" is the closest the band
    // can get to the reference's "km/h" without inventing a second face.
    target.text("KM/H", kUnitX, kUnitY, 1, Ink::Cyan);

    // TIME above SCORE in one column, as the reference stacks them. That column
    // is as wide as the score, which is what pays for the wide map beside it.
    const int seconds = race.secondsLeft();
    const int shownSeconds = seconds > kMaxSecondsShown ? kMaxSecondsShown : seconds;
    std::snprintf(buffer, sizeof(buffer), "%02d", shownSeconds);
    target.text("TIME", kInfoX, kTimeLabelY, 1, Ink::White);
    target.text(buffer, kInfoX, kTimeValueY, kValueScale, Ink::Accent);

    const std::uint32_t score = race.score();
    std::snprintf(buffer, sizeof(buffer), "%u",
                  static_cast<unsigned>(score > kMaxScoreShown ? kMaxScoreShown : score));
    target.text("SCORE", kInfoX, kScoreLabelY, 1, Ink::White);
    target.text(buffer, kInfoX, kScoreValueY, kValueScale, Ink::Accent);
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
 * direction -- a finish line, not another dot; the car's own cyan dot already
 * occupies the "something is here" job.
 *
 * The loop is orange rather than the reference's salmon: on the 8bpp frame the
 * palette's red narrows to a dark crimson that a thirty-pixel loop loses against
 * the black band, and a map nobody can trace is not a map.
 */
/// The scaling a shape gets on the band: one factor per axis, taken from the
/// shape's own extent, so the loop FILLS its box the way the reference's does.
/// `Minimap.h` already keeps the aspect; this is the deliberate stretch into a
/// wide window, and doing it per axis is what makes an oval look like an oval
/// instead of a lens.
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

    // The finish line: the walk's origin and the direction the lap leaves it in.
    // The bar is perpendicular to that direction, which is what makes it read as
    // a line across the track at any orientation of the map.
    const minimap::StartMarker start = minimap::startMarker(map);
    const int lineX = mapColumn(frame, start.x, width);
    const int lineY = mapRow(frame, start.y);
    const int alongX = start.dx == 0 ? 0 : (start.dx > 0 ? 1 : -1);
    const int alongY = start.dy == 0 ? 0 : (start.dy > 0 ? 1 : -1);
    for (int step = -2; step <= 2; ++step) {
        target.rect(lineX - alongY * step, lineY + alongX * step, 1, 1, Ink::White);
    }

    // The car last, so it stays visible on the frame it is sitting on the line.
    const int car = dot < 0 ? 0 : (dot >= minimap::kPoints ? minimap::kPoints - 1 : dot);
    target.rect(mapColumn(frame, map.x[car], width) - 1, mapRow(frame, map.y[car]) - 1, 3, 3,
                Ink::Cyan);

    if (paused) {
        // PAUSE is drawn over the map, not over the readouts: the map is the one
        // thing the reference keeps silent, and covering it says "frozen" without
        // hiding a number the driver might be watching.
        target.rect(mapX(width), kMapY, mapWidth(width), kMapHeight, Ink::Black);
        target.text("PAUSE", mapX(width) + (mapWidth(width) - cellWidth(5, 1)) / 2,
                    kMapY + kMapHeight / 2 - kGlyphHeight / 2, 1, Ink::White);
    }
}

/**
 * @brief Draws the whole band at the top of a frame `width` px wide.
 *
 * The order is band then map, and nothing between them can overlap: the
 * compile-time checks in `HudLayout.h` keep the map off the readouts and off
 * the `TIME UP` line at the narrowest canvas.
 */
template <class Target>
void paint(Target& target, int width, const Race& race, const GearBox& gears,
           const minimap::Shape& map, int dot) {
    paintBand(target, width, race, gears);
    paintMinimap(target, width, map, dot);
}

} // namespace f1::hud
