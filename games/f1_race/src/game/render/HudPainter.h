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
#include "game/rules/Race.h"

namespace f1::hud {

/// The inks a surface-agnostic painter can ask for. Named rather than numbered
/// so each surface maps them: the demo to engine `Color`s, the preview to RGB
/// values, a test to strings. The band uses the first three; the title adds the
/// red of its name and an accent for the selected level.
enum class Ink : std::uint8_t { Black, White, Gray, Red, Accent };

/// Score wider than its column would run under the frame edge, so the display
/// saturates instead: a number that stops climbing is honest, a clipped one is
/// not.
inline constexpr std::uint32_t kMaxScoreShown = 99999;

/// Clock wider than its column (over 99 s) is a data problem, not a display one;
/// the band shows the ceiling rather than overlapping the score.
inline constexpr int kMaxSecondsShown = 99;

/**
 * @brief Draws the whole band at the top of a frame `width` px wide.
 *
 * `Target` must provide:
 *   - `void rect(int x, int y, int w, int h, Ink ink)`
 *   - `void text(int x, int y, const char* text, int scale, Ink ink)`
 *
 * Both draw with the top-left corner at (x, y), the same convention the engine's
 * primitives use.
 */
template <class Target>
void paint(Target& target, int width, const Race& race, const GearBox& gears) {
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
    const int scoreX = width - kMargin - kScoreWidth;
    const int timeX = scoreX - kColumnGap - kTimeWidth;

    const int seconds = race.secondsLeft();
    const int shownSeconds = seconds > kMaxSecondsShown ? kMaxSecondsShown : seconds;
    std::snprintf(buffer, sizeof(buffer), "%02d", shownSeconds);
    target.text("TIME", timeX, kLabelY, 1, Ink::Gray);
    target.text(buffer, timeX, kValueY, kValueScale, Ink::White);

    const std::uint32_t score = race.score();
    std::snprintf(buffer, sizeof(buffer), "%u",
                  static_cast<unsigned>(score > kMaxScoreShown ? kMaxScoreShown : score));
    target.text("SCORE", scoreX, kLabelY, 1, Ink::Gray);
    target.text(buffer, scoreX, kValueY, kValueScale, Ink::White);

    if (race.state != RaceState::Running) {
        const bool finished = race.state == RaceState::Finished;
        const char* text = finished ? "FINISH" : "TIME UP";
        target.text(text, (width - cellWidth(finished ? 6 : 7, 1)) / 2, kStateY, 1, Ink::White);
    }
}

} // namespace f1::hud
