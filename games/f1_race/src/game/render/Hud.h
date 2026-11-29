/**
 * @file Hud.h
 * @brief The black band: tachometer, gear, speed, clock, score and the circuit.
 *
 * Two entry points, not one: the readouts and the map are drawn by separate
 * calls so the native profile can bill the map on its own. `hud::paint` still
 * draws both in that order for the preview and the host suite.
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
    /// @brief Draws the band's readouts, at the top of a frame `width` px wide.
    void drawBand(pixelroot32::graphics::Renderer& renderer, int width, const Race& race,
                  const GearBox& gears);

    /**
     * @brief Draws the circuit's outline and the car's place on it.
     *
     * `map` is built once per circuit by the scene, and `dot` is the outline
     * point the car is at -- so the band never walks the curvature table itself.
     * Separate from `drawBand` because the native profile times it on its own.
     */
    /// @param paused Draws PAUSE over the map instead of the circuit.
    void drawMinimap(pixelroot32::graphics::Renderer& renderer, int width,
                     const minimap::Shape& map, int dot, bool paused);

    /**
     * @brief Draws the "CIRCUIT No.N" field that names the next circuit.
     *
     * The layout is in `CircuitPlaque.h`, measured off the ROM's screen; this is
     * only the renderer adapter, so the preview tool paints the same field.
     *
     * @param number 1-based circuit number, or 0 for nothing at all.
     */
    void drawPlaque(pixelroot32::graphics::Renderer& renderer, int width, int height,
                    int number);
};

} // namespace f1
