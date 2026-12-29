#pragma once

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "BenchScenario.h"

namespace pixelroot32::core {
class Engine;
}

namespace superpixelroot {
class SuperPixelrootScene;
}

namespace superpixelroot::rules {
struct InputState;
}

namespace superpixelroot::platform::bench {

/**
 * @struct BenchLoopHooks
 * @brief Per-frame callbacks that drive the scene during the bench loop.
 */
struct BenchLoopHooks {
    /// Feeds the scripted/bot input for one frame; null disables input.
    void (*feedInput)(ScenarioId scenario, int frame,
                      superpixelroot::SuperPixelrootScene& scene,
                      int& autoJumpFrames,
                      superpixelroot::rules::InputState& input) = nullptr;
    /// Applies the mid-run scenario hooks after the input is fed.
    void (*afterInput)(ScenarioId scenario, int frame,
                       superpixelroot::SuperPixelrootScene& scene) = nullptr;
};

/**
 * @struct BenchLoopOptions
 * @brief Pacing and presentation options of the bench loop.
 */
struct BenchLoopOptions {
    int frames = 0;
    bool realtime = false;
    bool present = false;
    bool focus = false;
};

/**
 * @struct BenchRun
 * @brief Timing samples and profile sums collected by one bench loop.
 */
struct BenchRun {
    std::vector<double> updateUs;
    std::vector<double> drawUs;
    std::vector<double> totalUs;
    std::vector<double> intervalUs;
    int over16 = 0;
    int over33 = 0;
    double profileTickUs = 0.0;
    double profilePhysicsUs = 0.0;
    double profileDrawUs = 0.0;
    double profileSkyUs = 0.0;
    double profileTilemapUs = 0.0;
    double profileBlocksUs = 0.0;
    double profileEnemiesUs = 0.0;
    double profileItemsUs = 0.0;
    double profilePopupsUs = 0.0;
    double profilePlayerUs = 0.0;
    double profileHudUs = 0.0;
};

/**
 * @brief Runs the scripted frame loop and collects per-frame timings.
 *
 * In fixed mode every frame uses a 17 ms delta; in realtime mode the loop
 * mirrors the native Engine pacing (present + SDL_Delay(1)) and measures
 * wall-clock intervals. Per-frame CSV rows and PPM shots are written when
 * requested.
 *
 * @param engine Initialized engine owning the renderer.
 * @param scene Scene driven by the loop.
 * @param input Input state bound through setInputOverride().
 * @param scenario Scenario id passed to the hooks.
 * @param options Frame count, pacing and presentation flags.
 * @param csv Open CSV file for per-frame rows, or null.
 * @param shots Frame/path pairs for PPM captures.
 * @param hooks Input and mid-run callbacks.
 * @return Collected timing samples and profile sums.
 */
BenchRun runBenchLoop(pixelroot32::core::Engine& engine,
                      superpixelroot::SuperPixelrootScene& scene,
                      superpixelroot::rules::InputState& input,
                      ScenarioId scenario,
                      const BenchLoopOptions& options,
                      std::FILE* csv,
                      const std::vector<std::pair<int, std::string>>& shots,
                      const BenchLoopHooks& hooks);

}  // namespace superpixelroot::platform::bench
