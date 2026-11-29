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
/// values, a test to strings. The band uses white and grey; the title adds the
/// red of its name, and the accent marks what is chosen -- the selected level
/// there, the car's place on the circuit here.
enum class Ink : std::uint8_t { Black, White, Gray, Red, Accent };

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
void paintBand(Target& target, int width, const Race& race, const GearBox& gears,
               bool paused = false) {
    target.rect(0, 0, width, kBandHeight, Ink::Black);

    // Tachometer: filled from the left as a share of HI's top, so the bar means
    // "how fast" rather than "how far into this gear".
    const int filled = gears.percentOfTop() * kTachBars / 100;
    for (int bar = 0; bar < kTachBars; ++bar) {
        const int x = kTachX + bar * (kTachBarWidth + kTachBarGap);
        target.rect(x, kTachY, kTachBarWidth, kTachBarHeight,
                    bar < filled ? Ink::White : Ink::Gray);
    }

    target.text(gears.gear() == Gear::High ? "HI" : "LOW", kGearX, kGearY, 1, Ink::White);

    // Wide enough for a 10-digit score plus its terminator.
    char buffer[12];
    std::snprintf(buffer, sizeof(buffer), "%d", gears.kmh());
    target.text(buffer, kSpeedX, kSpeedY, kValueScale, Ink::White);
    target.text("KMH", kUnitX, kUnitY, 1, Ink::Gray);

    // The right cluster is placed from the frame's right edge: on the 320 canvas
    // the extra width becomes room, not a stretched number.
    const int scoreLeft = scoreX(width);
    const int timeLeft = timeX(width);

    const int seconds = race.secondsLeft();
    const int shownSeconds = seconds > kMaxSecondsShown ? kMaxSecondsShown : seconds;
    std::snprintf(buffer, sizeof(buffer), "%02d", shownSeconds);
    target.text("TIME", timeLeft, kLabelY, 1, Ink::Gray);
    target.text(buffer, timeLeft, kValueY, kValueScale, Ink::White);

    const std::uint32_t score = race.score();
    std::snprintf(buffer, sizeof(buffer), "%u",
                  static_cast<unsigned>(score > kMaxScoreShown ? kMaxScoreShown : score));
    target.text("SCORE", scoreLeft, kLabelY, 1, Ink::Gray);
    target.text(buffer, scoreLeft, kValueY, kValueScale, Ink::White);

    if (paused) {
        // The pause speaks in the slot the endings use: one word, one place.
        target.text("PAUSE", (width - cellWidth(5, 1)) / 2, kStateY, 1, Ink::White);
    } else if (race.state != RaceState::Running) {
        const bool finished = race.state == RaceState::Finished;
        const char* text = finished ? "FINISH" : "TIME UP";
        target.text(text, (width - cellWidth(finished ? 6 : 7, 1)) / 2, kStateY, 1, Ink::White);
    }
}

/**
 * @brief The circuit, seen from above: the road's own table walked flat, with
 *        the car's place on it.
 *
 * The loop closes because the table does, and the dot is one of the loop's own
 * points, so it cannot drift off the line.
 */
template <class Target>
void paintMinimap(Target& target, int width, const minimap::Shape& map, int dot) {
    const int mapLeft = mapX(width) + kMapWidth / 2;
    const int mapTop = kMapY + kMapHeight / 2;
    int previousX = 0;
    int previousY = 0;
    for (int i = 0; i <= minimap::kPoints; ++i) {
        const int point = i % minimap::kPoints;
        const int x = mapLeft + map.x[point] * kMapRadius / minimap::kScale;
        const int y = mapTop + map.y[point] * kMapRadius / minimap::kScale;
        if (i > 0) {
            target.line(previousX, previousY, x, y, Ink::Gray);
        }
        previousX = x;
        previousY = y;
    }
    const int car = dot < 0 ? 0 : (dot >= minimap::kPoints ? minimap::kPoints - 1 : dot);
    target.rect(mapLeft + map.x[car] * kMapRadius / minimap::kScale - 1,
                mapTop + map.y[car] * kMapRadius / minimap::kScale - 1, 3, 3, Ink::Accent);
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
