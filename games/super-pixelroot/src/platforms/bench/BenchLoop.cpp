#ifdef PLATFORM_BENCH

#include "BenchLoop.h"

#include <SDL2/SDL.h>
#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

#include <chrono>
#include <cstdint>

#include <core/Engine.h>
#include <graphics/Renderer.h>

#include "BenchReport.h"
#include "scenes/SuperPixelrootScene.h"

namespace superpixelroot::platform::bench {

namespace {

int64_t nowUs() {
    return std::chrono::duration_cast<std::chrono::microseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

}  // namespace

BenchRun runBenchLoop(pixelroot32::core::Engine& engine,
                      superpixelroot::SuperPixelrootScene& scene,
                      superpixelroot::rules::InputState& input,
                      ScenarioId scenario,
                      const BenchLoopOptions& options,
                      std::FILE* csv,
                      const std::vector<std::pair<int, std::string>>& shots,
                      const BenchLoopHooks& hooks) {
    BenchRun run;
    const int frames = options.frames;
    run.updateUs.reserve(static_cast<size_t>(frames));
    run.drawUs.reserve(static_cast<size_t>(frames));
    run.totalUs.reserve(static_cast<size_t>(frames));
    run.intervalUs.reserve(static_cast<size_t>(frames));

    auto& renderer = engine.getRenderer();
    auto& surface = renderer.getDrawSurface();
    int autoJumpFrames = 0;
    const int fbW = renderer.getLogicalWidth();
    const int fbH = renderer.getLogicalHeight();

    if (options.realtime) {
        // Replicates the native Engine::run loop: update, draw, present
        // (SDL_RenderPresent, vsync), SDL_Delay(1); wall-clock intervals.
        uint32_t prevTicks = SDL_GetTicks();
        int64_t prevStart = nowUs();
        for (int frame = 0; frame < frames; ++frame) {
            if (hooks.feedInput != nullptr) {
                hooks.feedInput(scenario, frame, scene, autoJumpFrames, input);
            }
            if (hooks.afterInput != nullptr) {
                hooks.afterInput(scenario, frame, scene);
            }
            surface.processEvents();
#ifdef _WIN32
            if (options.focus && (frame % 30) == 0) {
                if (HWND hwnd = FindWindowA(nullptr, "PixelRoot32 Engine")) {
                    SetForegroundWindow(hwnd);
                    BringWindowToTop(hwnd);
                }
            }
#endif
            const int64_t t0 = nowUs();
            const uint32_t curTicks = SDL_GetTicks();
            const uint32_t dt = curTicks - prevTicks;
            prevTicks = curTicks;

            scene.update(dt);
            const int64_t t1 = nowUs();
            renderer.beginFrame();
            scene.draw(renderer);
            const int64_t t2 = nowUs();
            surface.present();
            const int64_t t3 = nowUs();
            SDL_Delay(1);
            const int64_t t4 = nowUs();
            const int64_t interval = t4 - prevStart;
            prevStart = t4;

            const double upd = static_cast<double>(t1 - t0);
            const double drw = static_cast<double>(t2 - t1);
            const double prs = static_cast<double>(t3 - t2);
            const double dly = static_cast<double>(t4 - t3);
            run.updateUs.push_back(upd);
            run.drawUs.push_back(drw);
            run.intervalUs.push_back(static_cast<double>(interval));
            if (interval > 16700) ++run.over16;
            if (interval > 33300) ++run.over33;

            const auto& w = scene.worldState();
            writeCsvRow(csv, true, frame, upd, drw, 0.0, interval, prs, dly,
                        static_cast<int>(w.level), w.player.x, w.player.y,
                        static_cast<unsigned>(w.score),
                        static_cast<unsigned>(w.coinsCollected));
            for (const auto& shot : shots) {
                if (shot.first == frame) {
                    writePpm(shot.second, surface.getPixelBuffer(), fbW, fbH);
                }
            }
        }
    } else {
        for (int frame = 0; frame < frames; ++frame) {
            if (hooks.feedInput != nullptr) {
                hooks.feedInput(scenario, frame, scene, autoJumpFrames, input);
            }
            if (hooks.afterInput != nullptr) {
                hooks.afterInput(scenario, frame, scene);
            }
            // 17 ms: one 60 Hz tick every frame (an extra tick every ~50).
            const uint32_t dt = 17u;
#ifdef SUPER_PIXELROOT_PROFILE
            scene.resetProfile();
#endif
            const int64_t t0 = nowUs();
            scene.update(dt);
            const int64_t t1 = nowUs();
            renderer.beginFrame();
            scene.draw(renderer);
            const int64_t t2 = nowUs();
            if (options.present) {
                surface.present();
            }
            const int64_t t3 = nowUs();

            const double upd = static_cast<double>(t1 - t0);
            const double drw = static_cast<double>(t2 - t1);
            const double total = options.present ? static_cast<double>(t3 - t0)
                                                 : static_cast<double>(t2 - t0);
#ifdef SUPER_PIXELROOT_PROFILE
            {
                const auto& pr = scene.profile;
                run.profileTickUs += pr.tickUs;
                run.profilePhysicsUs += pr.physicsUs;
                run.profileDrawUs += pr.drawUs;
                run.profileSkyUs += pr.skyUs;
                run.profileTilemapUs += pr.tilemapUs;
                run.profileBlocksUs += pr.blocksUs;
                run.profileEnemiesUs += pr.enemiesUs;
                run.profileItemsUs += pr.itemsUs;
                run.profilePopupsUs += pr.popupsUs;
                run.profilePlayerUs += pr.playerUs;
                run.profileHudUs += pr.hudUs;
            }
#endif
            run.updateUs.push_back(upd);
            run.drawUs.push_back(drw);
            run.totalUs.push_back(total);
            if (total > 16667.0) ++run.over16;
            if (total > 33333.0) ++run.over33;

            const auto& w = scene.worldState();
            writeCsvRow(csv, false, frame, upd, drw, total, 0, 0.0, 0.0,
                        static_cast<int>(w.level), w.player.x, w.player.y,
                        static_cast<unsigned>(w.score),
                        static_cast<unsigned>(w.coinsCollected));
            for (const auto& shot : shots) {
                if (shot.first == frame) {
                    writePpm(shot.second, surface.getPixelBuffer(), fbW, fbH);
                }
            }
        }
    }
    return run;
}

}  // namespace superpixelroot::platform::bench

#endif  // PLATFORM_BENCH
