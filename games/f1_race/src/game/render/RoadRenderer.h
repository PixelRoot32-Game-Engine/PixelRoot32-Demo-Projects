/**
 * @file RoadRenderer.h
 * @brief Installs the road's projection for the current screen and paints it.
 *
 * This class exists to own two things the scene should not: the projection
 * table (built once per resolution) and the bound `DirectSurface`. The drawing
 * itself is `road::paint`, which knows nothing about drivers.
 */
#pragma once

#include <graphics/DrawSurface.h>

#include "game/render/DirectSurface.h"
#include "game/rules/Circuit.h"
#include "game/rules/RoadMath.h"

namespace f1 {

class RoadRenderer {
public:
    /// @brief Bind the driver's framebuffer and build the row tables.
    void bind(pixelroot32::graphics::DrawSurface& surface, int width, int height);

    /// @brief Paint a whole frame: sky, ridges, grass, tarmac, kerbs, dashes.
    road::WalkResult draw(const Circuit& circuit, const road::Camera& camera);

    /// @brief The raw-pixel surface, for the colour probe and for tests.
    DirectSurface& surface() { return surface_; }

    [[nodiscard]] const road::Projection& projection() const { return projection_; }

private:
    DirectSurface surface_;
    road::Projection projection_;
    int width_ = 0;
    int height_ = 0;
};

} // namespace f1
