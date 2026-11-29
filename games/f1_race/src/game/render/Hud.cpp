#include "game/render/Hud.h"

#include <cstdio>

#include <graphics/Color.h>

#include "game/render/HudLayout.h"

namespace f1 {

namespace gfx = pixelroot32::graphics;
using gfx::Color;

namespace {

/// Score wider than its column would run under the frame edge, so the display
/// saturates instead: a number that stops climbing is honest, a clipped one is
/// not.
constexpr std::uint32_t kMaxScoreShown = 99999;

/// Clock wider than its column (over 99 s) is a data problem, not a display one;
/// the band shows the ceiling rather than overlapping the score.
constexpr int kMaxSecondsShown = 99;

} // namespace

void Hud::draw(gfx::Renderer& renderer, int width, const Race& race, const GearBox& gears) {
    renderer.drawFilledRectangle(0, 0, width, hud::kBandHeight, Color::Black);

    // Tachometer: filled from the left as a share of HI's top, so the bar means
    // "how fast" rather than "how far into this gear".
    const int filled = gears.percentOfTop() * hud::kTachBars / 100;
    for (int bar = 0; bar < hud::kTachBars; ++bar) {
        const int x = hud::kTachX + bar * (hud::kTachBarWidth + hud::kTachBarGap);
        renderer.drawFilledRectangle(x, hud::kTachY, hud::kTachBarWidth, hud::kTachBarHeight,
                                     bar < filled ? Color::White : Color::Gray);
    }

    renderer.drawText(gears.gear() == Gear::High ? "HI" : "LOW", hud::kGearX, hud::kGearY,
                      Color::White, 1);

    // Wide enough for a 10-digit score plus its terminator: the truncation the
    // compiler can otherwise prove (and warn about) never happens.
    char buffer[12];
    std::snprintf(buffer, sizeof(buffer), "%d", gears.kmh());
    renderer.drawText(buffer, hud::kSpeedX, hud::kSpeedY, Color::White, hud::kValueScale);
    renderer.drawText("KMH", hud::kUnitX, hud::kUnitY, Color::Gray, 1);

    // The right cluster is placed from the frame's right edge: on the 320 canvas
    // the extra width becomes room, not a stretched number.
    const int scoreX = width - hud::kMargin - hud::kScoreWidth;
    const int timeX = scoreX - hud::kColumnGap - hud::kTimeWidth;

    const int seconds = race.secondsLeft();
    const int shownSeconds = seconds > kMaxSecondsShown ? kMaxSecondsShown : seconds;
    std::snprintf(buffer, sizeof(buffer), "%02d", shownSeconds);
    renderer.drawText("TIME", timeX, hud::kLabelY, Color::Gray, 1);
    renderer.drawText(buffer, timeX, hud::kValueY, Color::White, hud::kValueScale);

    const std::uint32_t score = race.score();
    std::snprintf(buffer, sizeof(buffer), "%u",
                  static_cast<unsigned>(score > kMaxScoreShown ? kMaxScoreShown : score));
    renderer.drawText("SCORE", scoreX, hud::kLabelY, Color::Gray, 1);
    renderer.drawText(buffer, scoreX, hud::kValueY, Color::White, hud::kValueScale);

    if (race.state != RaceState::Running) {
        const bool finished = race.state == RaceState::Finished;
        const char* text = finished ? "FINISH" : "TIME UP";
        const int cells = finished ? 6 : 7;
        renderer.drawText(text, (width - hud::cellWidth(cells, 1)) / 2, hud::kStateY, Color::White,
                          1);
    }
}

} // namespace f1
