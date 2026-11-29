#include "game/render/RoadRenderer.h"

#include "game/rules/RoadView.h"

namespace f1 {

void RoadRenderer::bind(pixelroot32::graphics::DrawSurface& surface, int width, int height) {
    surface_.bind(surface, width, height);
    projection_.build(width, height);
    width_ = width;
    height_ = height;
}

road::WalkResult RoadRenderer::draw(const Circuit& circuit, const road::Camera& camera) {
    return road::paint(surface_, projection_, circuit, camera, width_, height_);
}

} // namespace f1
