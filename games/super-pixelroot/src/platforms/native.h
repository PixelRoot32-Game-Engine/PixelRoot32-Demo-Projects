#ifdef PLATFORM_NATIVE

#include <chrono>
#include <cstdlib>
#include <cstring>

#include <SDL2/SDL.h>

#ifdef _WIN32
#include <core/Log.h>
#endif
#include <drivers/native/SDL2_Drawer.h>
#include <drivers/native/SDL2_AudioBackend.h>
#include <core/Engine.h>
#include <platforms/EngineConfig.h>

#include "scenes/SuperPixelrootScene.h"

namespace pr32 = pixelroot32;

pr32::drivers::native::SDL2_AudioBackend audioBackend(22050, 1024);

pr32::graphics::DisplayConfig config(
    pr32::graphics::DisplayType::NONE,
    DISPLAY_ROTATION,
    PHYSICAL_DISPLAY_WIDTH,
    PHYSICAL_DISPLAY_HEIGHT,
    LOGICAL_WIDTH,
    LOGICAL_HEIGHT,
    X_OFF_SET,
    Y_OFF_SET);

// Engine button order: Up, Down, Left, Right, A, B, Start, Select.
// A = Z jumps, B = X runs/fires, Enter = Start, Right Shift = Select.
pr32::input::InputConfig inputConfig(
    SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT,
    SDL_SCANCODE_Z, SDL_SCANCODE_X,
    SDL_SCANCODE_RETURN, SDL_SCANCODE_RSHIFT);

pr32::audio::AudioConfig audioConfig(&audioBackend, audioBackend.getSampleRate());

// The stock Engine::run loop presents with SDL PRESENTVSYNC and then sleeps
// 1 ms. Under Windows DWM that flip-paced present periodically stalls for a
// full refresh (measured 33 ms bursts every few seconds), which makes the
// fixed-step game hitch. Present without vsync (DWM still composites the
// window tear-free) and pace the loop on a steady 60 Hz high-resolution
// clock instead, so frames arrive on time and the scene runs exactly one
// 60 Hz rules tick per frame.
class NativeEngine : public pr32::core::Engine {
public:
    using pr32::core::Engine::Engine;

    void runPaced() {
        using Clock = std::chrono::steady_clock;
        constexpr auto kFramePeriod = std::chrono::nanoseconds(16666667);
        pr32::graphics::DrawSurface* drawer =
            static_cast<pr32::graphics::DrawSurface*>(&renderer.getDrawSurface());
        bool running = true;
        auto nextFrame = Clock::now();
        while (running) {
            running = drawer->processEvents();
            update();
            const bool redraw = sceneManager.aggregateShouldRedrawFramebuffer();
            if (redraw) {
                draw();
                drawer->present();
            }
            nextFrame += kFramePeriod;
            const auto now = Clock::now();
            if (nextFrame > now) {
                const auto remaining = nextFrame - now;
                if (remaining > std::chrono::milliseconds(1)) {
                    const auto coarseMs =
                        std::chrono::duration_cast<std::chrono::milliseconds>(
                            remaining).count() - 1;
                    if (coarseMs > 0) SDL_Delay(static_cast<Uint32>(coarseMs));
                }
                // SDL_Delay(1) sleeps about 2 ms on Windows: sleep the bulk
                // above, then step to the deadline in 1 ms waits. The scene's
                // rounded microsecond clock absorbs the remaining +-1 ms
                // jitter, so a frame near the 16.67 ms period still runs
                // exactly one 60 Hz tick.
                while (Clock::now() < nextFrame) {
                    SDL_Delay(1);
                }
            } else if (now - nextFrame > kFramePeriod * 4) {
                // Fell far behind (e.g. dragged window): restart the clock
                // instead of bursting to catch up.
                nextFrame = now;
            }
        }
    }
};

NativeEngine engine(config, inputConfig, audioConfig);

superpixelroot::SuperPixelrootScene superPixelrootScene;

int main(int argc, char* argv[]) {
    // Optional `--level <1-1|...|6-4|7-1|7-2|7-3|7-4|8-1|8-2|8-3|8-4|11|...|64|71|...|74|81|...|84|1|2|3|4>`
    // to start a level, `--debug` (alias `--invincible`) to start with debug
    // invincibility (enemy/hazard damage ignored), `--lives <n>` to start
    // each game/level reset with n lives (debug lives override, max 250), and
    // `--viewer` for the frozen level viewer (Left/Right pan, X fast pan,
    // Up/Down room, Enter next level).
    bool viewer = false;
    bool debugInvincible = false;
    int startLives = 0;
    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        if (std::strcmp(a, "--viewer") == 0 ||
            std::strcmp(a, "--inspect") == 0) {
            viewer = true;
        } else if (std::strcmp(a, "--debug") == 0 ||
                   std::strcmp(a, "--invincible") == 0) {
            debugInvincible = true;
        } else if (std::strcmp(a, "--lives") == 0 && i + 1 < argc) {
            startLives = std::atoi(argv[++i]);
        } else if (std::strcmp(a, "--level") == 0 && i + 1 < argc) {
            const char* v = argv[++i];
            if (std::strcmp(v, "8-4") == 0 || std::strcmp(v, "84") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World84);
            } else if (std::strcmp(v, "8-3") == 0 ||
                       std::strcmp(v, "83") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World83);
            } else if (std::strcmp(v, "8-2") == 0 ||
                       std::strcmp(v, "82") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World82);
            } else if (std::strcmp(v, "8-1") == 0 ||
                       std::strcmp(v, "81") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World81);
            } else if (std::strcmp(v, "7-4") == 0 || std::strcmp(v, "74") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World74);
            } else if (std::strcmp(v, "7-3") == 0 ||
                       std::strcmp(v, "73") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World73);
            } else if (std::strcmp(v, "7-2") == 0 ||
                       std::strcmp(v, "72") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World72);
            } else if (std::strcmp(v, "7-1") == 0 ||
                       std::strcmp(v, "71") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World71);
            } else if (std::strcmp(v, "6-4") == 0 || std::strcmp(v, "64") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World64);
            } else if (std::strcmp(v, "6-3") == 0 ||
                       std::strcmp(v, "63") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World63);
            } else if (std::strcmp(v, "6-2") == 0 ||
                       std::strcmp(v, "62") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World62);
            } else if (std::strcmp(v, "6-1") == 0 ||
                       std::strcmp(v, "61") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World61);
            } else if (std::strcmp(v, "5-4") == 0 || std::strcmp(v, "54") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World54);
            } else if (std::strcmp(v, "5-3") == 0 ||
                       std::strcmp(v, "53") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World53);
            } else if (std::strcmp(v, "5-2") == 0 ||
                       std::strcmp(v, "52") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World52);
            } else if (std::strcmp(v, "5-1") == 0 ||
                       std::strcmp(v, "51") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World51);
            } else if (std::strcmp(v, "4-4") == 0 || std::strcmp(v, "44") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World44);
            } else if (std::strcmp(v, "4-3") == 0 ||
                       std::strcmp(v, "43") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World43);
            } else if (std::strcmp(v, "4-2") == 0 ||
                       std::strcmp(v, "42") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World42);
            } else if (std::strcmp(v, "4-1") == 0 ||
                       std::strcmp(v, "41") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World41);
            } else if (std::strcmp(v, "3-4") == 0 || std::strcmp(v, "34") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World34);
            } else if (std::strcmp(v, "3-3") == 0 ||
                       std::strcmp(v, "33") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World33);
            } else if (std::strcmp(v, "3-2") == 0 ||
                       std::strcmp(v, "32") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World32);
            } else if (std::strcmp(v, "3-1") == 0 ||
                       std::strcmp(v, "31") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World31);
            } else if (std::strcmp(v, "2-4") == 0 || std::strcmp(v, "24") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World24);
            } else if (std::strcmp(v, "2-3") == 0 || std::strcmp(v, "23") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World23);
            } else if (std::strcmp(v, "2-2") == 0 || std::strcmp(v, "22") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World22);
            } else if (std::strcmp(v, "2-1") == 0 || std::strcmp(v, "21") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World21);
            } else if (std::strcmp(v, "4") == 0 || std::strcmp(v, "1-4") == 0 ||
                std::strcmp(v, "14") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World14);
            } else if (std::strcmp(v, "3") == 0 || std::strcmp(v, "1-3") == 0 ||
                std::strcmp(v, "13") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World13);
            } else if (std::strcmp(v, "2") == 0 || std::strcmp(v, "1-2") == 0 ||
                       std::strcmp(v, "12") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World12);
            } else if (std::strcmp(v, "1") == 0 || std::strcmp(v, "1-1") == 0 ||
                       std::strcmp(v, "11") == 0) {
                superPixelrootScene.setStartLevel(
                    superpixelroot::rules::LevelId::World11);
            }
        }
    }
    if (viewer) {
        superPixelrootScene.setViewerMode(true);
    }
    if (debugInvincible) {
        superPixelrootScene.setDebugInvincible(true);
    }
    if (startLives > 0) {
        const int clamped = startLives > 250 ? 250 : startLives;
        superPixelrootScene.setDebugLives(static_cast<uint8_t>(clamped));
    }

#ifdef _WIN32
    // SDL picks its legacy Direct3D 9 renderer by default on Windows. Under
    // DWM its windowed PRESENTVSYNC alternates short (~2 ms) and long
    // (~33 ms) presents while the game ticks at 60 Hz, so frames run 0/2
    // simulation ticks and the motion visibly speeds up and brakes. Prefer
    // Direct3D 11 when the build exposes it.
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) == 0) {
        bool haveD3D11 = false;
        const int drivers = SDL_GetNumRenderDrivers();
        for (int i = 0; i < drivers; ++i) {
            SDL_RendererInfo info;
            if (SDL_GetRenderDriverInfo(i, &info) == 0 && info.name != nullptr &&
                std::strcmp(info.name, "direct3d11") == 0) {
                haveD3D11 = true;
                break;
            }
        }
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        if (haveD3D11) {
            SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d11");
            pixelroot32::core::logging::log(
                pixelroot32::core::logging::LogLevel::Info,
                "[native] SDL renderer: direct3d11 (avoids direct3d vsync jitter)");
        }
    }
#endif
    // NativeEngine::runPaced owns the 60 Hz pacing; let present return
    // immediately instead of blocking on the compositor's vsync schedule.
#ifdef SDL_HINT_RENDER_VSYNC
    SDL_SetHint(SDL_HINT_RENDER_VSYNC, "0");
#endif

    engine.init();
    engine.setScene(&superPixelrootScene);
    engine.runPaced();

    return 0;
}

#endif  // PLATFORM_NATIVE
