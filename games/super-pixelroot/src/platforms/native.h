#ifdef PLATFORM_NATIVE

#include <cstring>

#include <SDL2/SDL.h>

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

pr32::core::Engine engine(config, inputConfig, audioConfig);

superpixelroot::SuperPixelrootScene superPixelrootScene;

int main(int argc, char* argv[]) {
    // Optional `--level <1-1|1-2|11|12|1|2>` to start a specific level.
    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        if (std::strcmp(a, "--level") == 0 && i + 1 < argc) {
            const char* v = argv[++i];
            if (std::strcmp(v, "2") == 0 || std::strcmp(v, "1-2") == 0 ||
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

    engine.init();
    engine.setScene(&superPixelrootScene);
    engine.run();

    return 0;
}

#endif  // PLATFORM_NATIVE
