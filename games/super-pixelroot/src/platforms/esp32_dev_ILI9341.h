#ifdef PLATFORM_ESP32DEV_ILI9341

#include <Arduino.h>
#include <drivers/esp32/TFT_eSPI_Drawer.h>
#include <core/Engine.h>
#include <platforms/EngineConfig.h>

#if PIXELROOT32_ENABLE_AUDIO
#include <drivers/esp32/ESP32_I2S_AudioBackend.h>
#endif

#include "scenes/SuperPixelrootScene.h"

namespace pr32 = pixelroot32;

// Wiring copied from games/top_down_city for the ESP32-2432S028 "Cheap Yellow
// Display" (ILI9341 240x320 on SPI): its button map and I2S pins differ from
// the ST7789 board. Start / Select sit on the input-only pins 34/35 (need
// external pull-ups).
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
// I2S out to a MAX98357A-class DAC. None of these pins overlap the CYD TFT
// map (14/23/22/15/2/4/16) or the button pins above.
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

superpixelroot::SuperPixelrootScene superPixelrootScene;

void setup() {
    engine.init();
    engine.setScene(&superPixelrootScene);
}

void loop() {
    engine.run();
}

#endif  // PLATFORM_ESP32DEV_ILI9341
