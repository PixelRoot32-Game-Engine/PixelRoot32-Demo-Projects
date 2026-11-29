/**
 * @file Hud.h
 * @brief The black band: tachometer, gear, speed, clock and score.
 *
 * The HUD is drawn with the engine's primitives, which is deliberate: the road
 * writes raw bytes and the HUD writes through `Renderer`, and F1's probe proved
 * those two agree on the same framebuffer. Every number placed here comes from
 * `HudLayout.h`, where the geometry is checked against the narrowest canvas at
 * compile time.
 */
#pragma once

#include <graphics/Renderer.h>

#include "game/rules/Gears.h"
#include "game/rules/Minimap.h"
#include "game/rules/Race.h"

namespace f1 {

class Hud {
public:
    /**
     * @brief Draws the whole band at the top of a frame `width` px wide.
     *
     * `map` is the circuit's outline, built once per circuit by the scene, and
     * `dot` the outline point the car is at -- so the band never walks the
     * curvature table itself.
     */
    void draw(pixelroot32::graphics::Renderer& renderer, int width, const Race& race,
              const GearBox& gears, const minimap::Shape& map, int dot);
};

} // namespace f1
