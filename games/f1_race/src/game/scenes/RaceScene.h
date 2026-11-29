/**
 * @file RaceScene.h
 * @brief Phase F3: the car on the road, with gears, a clock and a HUD.
 *
 * F2 proved the projection. F3 puts a car in the middle of it and gives the
 * player something to do: two gears to work, a clock to beat, and a score that
 * is simply how far the clock let them get. The scene is the only place the
 * three rule sets meet -- it asks `GearBox` how fast the car goes, tells `Race`
 * how far it went, and lets `Hud` draw the answers.
 */
#pragma once

#include <cstdint>

#if defined(PLATFORM_NATIVE)
#include <chrono>
#endif

#include <core/Scene.h>
#include <graphics/Renderer.h>

#include "game/render/Hud.h"
#include "game/render/RoadRenderer.h"
#include "game/rules/Circuit.h"
#include "game/rules/Gears.h"
#include "game/rules/Race.h"
#include "game/rules/RoadMath.h"

namespace f1 {

class RaceScene : public pixelroot32::core::Scene {
public:
    void init() override;
    void update(unsigned long deltaTime) override;
    void draw(pixelroot32::graphics::Renderer& renderer) override;

private:
    /// Reads the pad, works the gearbox and moves the car along the lap.
    void drive(std::int32_t deltaTime);

    /// Cycles the generated circuits and starts a fresh race on the new one.
    void nextCircuit();

    /// Draws the car at its place across the road, leaning into the steering.
    void drawCar(pixelroot32::graphics::Renderer& renderer);

    /// F1's colour probe, kept on Select: it re-checks the contract on a board.
    void drawProbe(pixelroot32::graphics::Renderer& renderer);

    RoadRenderer road_;
    road::Camera camera_;
    const Circuit* circuit_ = nullptr;
    int circuitIndex_ = 0;

    GearBox gears_;
    Race race_;
    Hud hud_;

    /// Where the car sits across the road: -256 left edge, 0 centre, 256 right.
    std::int32_t carXQ8_ = 0;
    /// Steering held this frame, for the car's frame: -1, 0 or 1.
    int steer_ = 0;

    bool probe_ = false;
    bool selectHeld_ = false;
    bool startHeld_ = false;

#if defined(PLATFORM_NATIVE)
    /// @brief Native-only instrumentation: what this demo's draw actually costs.
    ///
    /// Compiled out everywhere else. The engine's `PIXELROOT32_PROFILE_*` macros
    /// are no-ops in 1.16.0 unless the physics system is built, and on the panel
    /// the figure that matters is the bus time rather than a stopwatch -- so
    /// this measures the one environment where draw and frame are both visible.
    using ProfileClock = std::chrono::steady_clock;
    ProfileClock::time_point lastFrame_{};
    double drawMsAccum_ = 0.0;
    double frameMsAccum_ = 0.0;
    int profileFrames_ = 0;
#endif
};

} // namespace f1
