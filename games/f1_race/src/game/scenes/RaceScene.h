/**
 * @file RaceScene.h
 * @brief F1's colour probe: the whole of phase F1, before the road exists.
 *
 * It draws the same nine colours twice -- once as raw spans in the driver's
 * framebuffer and once through the engine's primitives -- and reads the raw
 * ones back. When those agree, the colour contract the road renderer of F2
 * depends on is proven on the actual backend, not assumed.
 */
#pragma once

#include <core/Scene.h>
#include <graphics/Renderer.h>

#include "game/render/DirectSurface.h"

namespace f1 {

class RaceScene : public pixelroot32::core::Scene {
public:
    void init() override;
    void update(unsigned long deltaTime) override;
    void draw(pixelroot32::graphics::Renderer& renderer) override;

private:
    /// Draws one swatch per palette role and reads each one back.
    void drawProbe(pixelroot32::graphics::Renderer& renderer, int originX, int originY);

    DirectSurface surface_;
    bool reversed_ = false;   ///< A swaps the swatch order; proves a full repaint.
    bool aHeld_ = false;
    int passed_ = 0;
    int checked_ = 0;
};

} // namespace f1
