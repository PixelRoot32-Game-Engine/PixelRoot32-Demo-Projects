#ifdef PLATFORM_ESP32DEV_ST7789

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

// Same mapping as top_down_city: D-pad on 32/27/33/14, A/B on 13/12, and the
// input-only 34/35 keep Start and Select for pause and audio.
const int BTN_PIN_UP = 32;
const int BTN_PIN_DOWN = 27;
const int BTN_PIN_LEFT = 33;
const int BTN_PIN_RIGHT = 14;
const int BTN_PIN_A = 13;
const int BTN_PIN_B = 12;
const int BTN_PIN_START = 34;
const int BTN_PIN_SELECT = 35;

pr32::graphics::DisplayConfig config(
    pr32::graphics::DisplayType::ST7789,
    DISPLAY_ROTATION,
    PHYSICAL_DISPLAY_WIDTH,
    PHYSICAL_DISPLAY_HEIGHT,
    LOGICAL_WIDTH,
    LOGICAL_HEIGHT,
    X_OFF_SET,
    Y_OFF_SET
);

pr32::input::InputConfig inputConfig(BTN_PIN_UP, BTN_PIN_DOWN, BTN_PIN_LEFT,
                                     BTN_PIN_RIGHT, BTN_PIN_A, BTN_PIN_B,
                                     BTN_PIN_START, BTN_PIN_SELECT);

#if PIXELROOT32_ENABLE_AUDIO
// I2S to a MAX98357A-class DAC. None of 26/25/22 is used by the SPI or button
// maps above -- checked against both, not assumed -- and 25/26 doubling as the
// SoC's internal-DAC pins is harmless here: they are driven as ordinary I2S
// digital outputs, never through ESP32_DAC_AudioBackend.
const int I2S_BCLK_PIN = 26;
const int I2S_LRCK_PIN = 25;
const int I2S_DOUT_PIN = 22;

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

#endif // PLATFORM_ESP32DEV_ST7789
