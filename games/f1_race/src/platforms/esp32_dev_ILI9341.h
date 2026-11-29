#ifdef PLATFORM_ESP32DEV_ILI9341

#include <Arduino.h>
#include <drivers/esp32/TFT_eSPI_Drawer.h>
#include <core/Engine.h>
#include <platforms/EngineConfig.h>

#if PIXELROOT32_ENABLE_AUDIO
#include <drivers/esp32/ESP32_I2S_AudioBackend.h>
#endif

#include "game/audio/AudioDirector.h"
#include "game/scenes/RaceScene.h"
#include "game/scenes/TitleScene.h"

namespace pr32 = pixelroot32;

// ESP32-2432S028 "Cheap Yellow Display": same six-button map as top_down_city.
const int BTN_PIN_UP = 32;
const int BTN_PIN_DOWN = 33;
const int BTN_PIN_LEFT = 25;
const int BTN_PIN_RIGHT = 26;
const int BTN_PIN_A = 27;
const int BTN_PIN_B = 13;
const int BTN_PIN_START = 34;
const int BTN_PIN_SELECT = 35;

pr32::graphics::DisplayConfig config(
    pr32::graphics::DisplayType::ILI9341_2,
    DISPLAY_ROTATION, PHYSICAL_DISPLAY_WIDTH, PHYSICAL_DISPLAY_HEIGHT,
    LOGICAL_WIDTH, LOGICAL_HEIGHT, X_OFF_SET, Y_OFF_SET);

pr32::input::InputConfig inputConfig(BTN_PIN_UP, BTN_PIN_DOWN, BTN_PIN_LEFT,
                                     BTN_PIN_RIGHT, BTN_PIN_A, BTN_PIN_B,
                                     BTN_PIN_START, BTN_PIN_SELECT);

#if PIXELROOT32_ENABLE_AUDIO
// I2S output to a MAX98357A-class DAC on 5 (BCLK), 21 (LRCK) and 19 (DOUT).
// None of the three is a TFT/SPI pin or a button pin above. 25 and 26 are the
// SoC's internal-DAC pins and are left to the D-pad on this board; audio is
// digital over I2S and never goes through ESP32_DAC_AudioBackend.
//
// 5 follows `top_down_city`'s CYD file, which is the wiring that ran on a bench.
// Its own comment above those constants says 17; the constants are the claim
// that was tested, so this demo takes them and leaves the comment where it is.
const int I2S_BCLK_PIN = 5;
const int I2S_LRCK_PIN = 21;
const int I2S_DOUT_PIN = 19;

pr32::drivers::esp32::ESP32_I2S_AudioBackend audioBackend(
    I2S_BCLK_PIN, I2S_LRCK_PIN, I2S_DOUT_PIN, 22050);
pr32::audio::AudioConfig audioConfig(&audioBackend, audioBackend.getSampleRate());
pr32::core::Engine engine(config, inputConfig, audioConfig);
#else
pr32::core::Engine engine(config, inputConfig);
#endif

f1::RaceScene raceScene;
f1::TitleScene titleScene;

void setup() {
    engine.init();

#if PIXELROOT32_ENABLE_AUDIO
    f1::AudioDirector::instance().bind(&engine.getAudioEngine(),
                                       &engine.getMusicPlayer());
#endif

    // The demo opens on the title: three levels, and the race starts on the
    // first circuit of the one that gets picked.
    titleScene.setRaceScene(&raceScene);
    raceScene.setTitleScene(&titleScene);
    engine.setScene(&titleScene);
    f1::AudioDirector::instance().playTitle();
}

void loop() {
    engine.run();
}

#endif // PLATFORM_ESP32DEV_ILI9341
