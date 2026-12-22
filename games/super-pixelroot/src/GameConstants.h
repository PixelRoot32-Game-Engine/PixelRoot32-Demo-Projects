#pragma once

#include "platforms/EngineConfig.h"

namespace superpixelroot {

    /** Button slots in the engine's fixed order. Platform files map keys/GPIO to these. */
    constexpr uint8_t BTN_UP = 0;
    constexpr uint8_t BTN_DOWN = 1;
    constexpr uint8_t BTN_LEFT = 2;
    constexpr uint8_t BTN_RIGHT = 3;
    constexpr uint8_t BTN_A = 4;       ///< Jump (NES A)
    constexpr uint8_t BTN_B = 5;       ///< Run / fireball (NES B)
    constexpr uint8_t BTN_START = 6;   ///< Start / pause
    constexpr uint8_t BTN_SELECT = 7;  ///< Select

    /** Canvas the scene draws into, after the engine's rotation. */
    constexpr int QUARTER_TURNS =
        (DISPLAY_ROTATION >= 4 ? DISPLAY_ROTATION / 90 : DISPLAY_ROTATION) % 4;
    constexpr int CANVAS_WIDTH = (QUARTER_TURNS % 2 == 0) ? LOGICAL_WIDTH : LOGICAL_HEIGHT;
    constexpr int CANVAS_HEIGHT = (QUARTER_TURNS % 2 == 0) ? LOGICAL_HEIGHT : LOGICAL_WIDTH;

    /** Panel framebuffer geometry: 15x15 tiles of 16 px (240x240 canvas). */
    constexpr int TILE_SIZE = 16;
    constexpr int SCREEN_TILES_W = CANVAS_WIDTH / TILE_SIZE;   // 15
    constexpr int SCREEN_TILES_H = CANVAS_HEIGHT / TILE_SIZE;  // 15

    static_assert(CANVAS_WIDTH == 240 && CANVAS_HEIGHT == 240,
                  "super-pixelroot renders at the 240x240 panel canvas");

}  // namespace superpixelroot
