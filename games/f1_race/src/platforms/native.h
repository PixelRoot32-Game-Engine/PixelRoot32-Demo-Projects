#ifdef PLATFORM_NATIVE

#include <SDL2/SDL.h>

#include <drivers/native/SDL2_Drawer.h>
#include <core/Engine.h>
#include <platforms/EngineConfig.h>

#if PIXELROOT32_ENABLE_AUDIO
#include <drivers/native/SDL2_AudioBackend.h>
#endif

#include <core/Log.h>

#include "game/audio/AudioDirector.h"
#include "game/rules/Launch.h"
#include "game/scenes/RaceScene.h"
#include "game/scenes/TitleScene.h"

namespace pr32 = pixelroot32;

pr32::graphics::DisplayConfig config(
    pr32::graphics::DisplayType::NONE,
    DISPLAY_ROTATION,
    PHYSICAL_DISPLAY_WIDTH,
    PHYSICAL_DISPLAY_HEIGHT,
    LOGICAL_WIDTH,
    LOGICAL_HEIGHT,
    X_OFF_SET,
    Y_OFF_SET
);

// Index order is the engine's pad: 0 up, 1 down, 2 left, 3 right, 4 A, 5 B,
// 6 Start, 7 Select. F-1 Race's map lands exactly here -- left/right steer,
// up/down shift, A accelerates, B brakes -- and 6 pads the audio setting.
pr32::input::InputConfig inputConfig(SDL_SCANCODE_UP, SDL_SCANCODE_DOWN,
                                     SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT,
                                     SDL_SCANCODE_SPACE, SDL_SCANCODE_S,
                                     SDL_SCANCODE_ESCAPE);

#if PIXELROOT32_ENABLE_AUDIO
pr32::drivers::native::SDL2_AudioBackend audioBackend(22050, 1024);
pr32::audio::AudioConfig audioConfig(&audioBackend, audioBackend.getSampleRate());
pr32::core::Engine engine(config, inputConfig, audioConfig);
#else
pr32::core::Engine engine(config, inputConfig);
#endif

f1::RaceScene raceScene;
f1::TitleScene titleScene;

int main(int argc, char* argv[]) {
    const f1::launch::Request request =
        f1::launch::parse(argc, const_cast<const char* const*>(argv));

    engine.init();

#if PIXELROOT32_ENABLE_AUDIO
    // The director is the demo's only holder of the two engine handles, and it
    // has to be bound after init() (the devices exist) and before any scene can
    // play: the title is the first thing on screen.
    f1::AudioDirector::instance().bind(&engine.getAudioEngine(),
                                       &engine.getMusicPlayer());
#endif

    // The demo opens on the title: three levels, and the race starts on the
    // first circuit of the one that gets picked. `--race` / `--level N` skip
    // that step, which is the only way a script can get the profile window to
    // run: the title is a menu and a menu needs a press.
    titleScene.setRaceScene(&raceScene);
    raceScene.setTitleScene(&titleScene);
    if (request.race) {
        pr32::core::logging::log("f1: starting level %d directly from the command line",
                                 request.level + 1);
        raceScene.beginLevel(request.level);
        engine.setScene(&raceScene);
    } else {
        engine.setScene(&titleScene);
        f1::AudioDirector::instance().playTitle();
    }

    engine.run();

    return 0;
}

#endif // PLATFORM_NATIVE
