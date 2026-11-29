/**
 * @file RaceScene.h
 * @brief Phase F3: the car on the road, with gears, a clock and a HUD.
 *
 * F2 proved the projection. F3 puts a car in the middle of it and gives the
 * player something to do: two gears to work, a clock to beat, and a score that
 * is simply how far the clock let them get.
 *
 * The scene no longer keeps the rules: `Drive` owns the gearbox, the clock and
 * the car's place on the lap, and this class only reads the pad, hands the
 * levels over and draws what came back. That split is what lets the host suite
 * run the driving loop without a window -- see `rules/Drive.h`.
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
#include "game/rules/Drive.h"
#include "game/rules/Minimap.h"
#include "game/rules/Outro.h"
#include "game/rules/RoadMath.h"

namespace f1 {

class TitleScene;

class RaceScene : public pixelroot32::core::Scene {
public:
    void init() override;
    void update(unsigned long deltaTime) override;
    void draw(pixelroot32::graphics::Renderer& renderer) override;

    /**
     * @brief Which skill level the next race runs, 0-based.
     *
     * It only records the choice: the level decides the circuit range in
     * `init()`, which is what the engine calls right after a scene swap. So the
     * title can pick a level and hand over in one step, without the race scene
     * starting a race nobody asked for.
     */
    void beginLevel(int level);

    /// @brief Where to go when a level's last circuit is done.
    void setTitleScene(TitleScene* title) { title_ = title; }

private:
    /// Reads the pad, works the gearbox and moves the car along the lap.
    void drive(std::int32_t deltaTime);

    ///
    /// Starts the next circuit of the level, or returns to the title when the
    /// level's fifth circuit is behind the car.
    void nextCircuit();

    /// Walks the circuit's table into the band's map, once per circuit.
    void buildMap();

    /// True when a circuit is the fifth of its level: the endless one.
    [[nodiscard]] bool isLastOfLevel(int circuitIndex) const;

    /**
     * @brief The 1-based number of the circuit that follows this one.
     *
     * The plaque prints it and the scene asks the same question to decide
     * whether there is a plaque at all: the last circuit of a level has none,
     * because the race leaves for the title instead. 0 is "no next circuit".
     *
     * @return The next circuit's number as the original printed it, or 0.
     */
    [[nodiscard]] int nextCircuitNumber() const;

    /// Leaves the race for the title, and starts the menu's music.
    void returnToTitle();

    /// The start lights: three lamps and the digit the beep follows.
    void drawStartLights(pixelroot32::graphics::Renderer& renderer);

    /// The GO flash, for the moment after the lights go out.
    void drawGo(pixelroot32::graphics::Renderer& renderer);

    /// A black bar with a title and a hint: GAME OVER.
    void drawBanner(pixelroot32::graphics::Renderer& renderer, const char* text,
                    const char* hint);

    /// The plaque between two circuits: "CIRCUIT" over "No.N".
    void drawPlaque(pixelroot32::graphics::Renderer& renderer);

    /// Draws the car at its place across the road, leaning into the steering.
    void drawCar(pixelroot32::graphics::Renderer& renderer);

    /// Draws the three frames of the explosion where the car was.
    void drawBlast(pixelroot32::graphics::Renderer& renderer, int carX, int carY);

    /// F1's colour probe, kept on Select: it re-checks the contract on a board.
    void drawProbe(pixelroot32::graphics::Renderer& renderer);

    RoadRenderer road_;
    const Circuit* circuit_ = nullptr;
    int circuitIndex_ = 0;

    /// Skill level the race is running, 0-based; see `rules/Levels.h`.
    int level_ = 0;

    /// The screen a finished level goes back to. Owned by the platform file.
    TitleScene* title_ = nullptr;

    /// The gearbox, the clock and the car's place on the lap and across it.
    Drive drive_;

    /// @brief The sequence between two circuits: car away, then the plaque.
    ///
    /// The scene holds it and not `Drive`, because the camera has to freeze the
    /// moment the line is crossed: the drive's own step is what advances it, and
    /// during the sequence that step does not run.
    Outro outro_;
    Hud hud_;

    /// The circuit as the band draws it: built once per circuit, not per frame.
    minimap::Shape map_{};

    bool probe_ = false;
    bool selectHeld_ = false;
    bool startHeld_ = false;

    /// The second the start lights were last heard on; -1 before the first.
    int lastBeepSecond_ = -1;

    /// Remaining GO flash, in ms.
    std::int32_t goMs_ = 0;

#if defined(PLATFORM_NATIVE)
    /// @brief Native-only instrumentation: what this demo's draw actually costs.
    ///
    /// Compiled out everywhere else. The engine's `PIXELROOT32_PROFILE_*` macros
    /// are no-ops in 1.16.0 unless the physics system is built, and on the panel
    /// the figure that matters is the bus time rather than a stopwatch -- so
    /// this measures the one environment where draw and frame are both visible.
    /// The band and the map are billed apart because the map is the one thing
    /// drawn into the band that is not a readout.
    using ProfileClock = std::chrono::steady_clock;
    ProfileClock::time_point lastFrame_{};
    double drawMsAccum_ = 0.0;
    double hudUsAccum_ = 0.0;
    double mapUsAccum_ = 0.0;
    double frameMsAccum_ = 0.0;
    int profileFrames_ = 0;
#endif
};

} // namespace f1
