#ifdef PLATFORM_ESP32DEV_ST7789

#include <Arduino.h>
#include <drivers/esp32/TFT_eSPI_Drawer.h>
#include <core/Engine.h>
#include <platforms/EngineConfig.h>

#if PIXELROOT32_ENABLE_AUDIO
#include <drivers/esp32/ESP32_I2S_AudioBackend.h>
#endif

#include "scenes/SuperPixelrootScene.h"

namespace pr32 = pixelroot32;

// Wiring copied from games/top_down_city (the board this demo is tested on):
// ST7789 240x240 on SPI, 4-way pad + A (jump) / B (run / fireball), and
// Start / Select on the input-only pins 34/35 (need external pull-ups).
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
    Y_OFF_SET);

pr32::input::InputConfig inputConfig(BTN_PIN_UP, BTN_PIN_DOWN, BTN_PIN_LEFT,
                                     BTN_PIN_RIGHT, BTN_PIN_A, BTN_PIN_B,
                                     BTN_PIN_START, BTN_PIN_SELECT);

#if PIXELROOT32_ENABLE_AUDIO
// I2S out to a MAX98357A-class DAC. None of these pins overlap the TFT map
// (23/18/2/4) or the button pins above.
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

superpixelroot::SuperPixelrootScene superPixelrootScene;

void setup() {
    engine.init();
    engine.setScene(&superPixelrootScene);
}

void loop() {
    engine.run();
}

#endif  // PLATFORM_ESP32DEV_ST7789
