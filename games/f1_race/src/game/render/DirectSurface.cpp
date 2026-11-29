#include "game/render/DirectSurface.h"

#include <cstring>

namespace f1 {

void DirectSurface::bind(pixelroot32::graphics::DrawSurface& surface, int width, int height) {
    indexed_ = surface.getSpriteBuffer();
    direct_ = indexed_ != nullptr ? nullptr : surface.getPixelBuffer();
    width_ = (indexed_ != nullptr || direct_ != nullptr) ? width : 0;
    height_ = width_ > 0 ? height : 0;
}

void DirectSurface::span(int x, int y, int width, palette::Rgb colour) {
    if (!ready() || y < 0 || y >= height_) {
        return;
    }
    if (x < 0) {
        width += x;
        x = 0;
    }
    if (x + width > width_) {
        width = width_ - x;
    }
    if (width <= 0) {
        return;
    }

    if (indexed_ != nullptr) {
        std::memset(indexed_ + static_cast<std::size_t>(y) * width_ + x,
                    palette::toRgb332(colour), static_cast<std::size_t>(width));
        return;
    }

    const std::uint16_t value = palette::toRgb565(colour);
    std::uint16_t* row = direct_ + static_cast<std::size_t>(y) * width_ + x;
    for (int i = 0; i < width; ++i) {
        row[i] = value;
    }
}

void DirectSurface::fill(int x, int y, int width, int height, palette::Rgb colour) {
    if (!ready()) {
        return;
    }
    if (y < 0) {
        height += y;
        y = 0;
    }
    if (y + height > height_) {
        height = height_ - y;
    }
    for (int row = 0; row < height; ++row) {
        span(x, y + row, width, colour);
    }
}

std::uint16_t DirectSurface::read(int x, int y) const {
    if (!ready() || x < 0 || x >= width_ || y < 0 || y >= height_) {
        return 0;
    }
    if (indexed_ != nullptr) {
        return indexed_[static_cast<std::size_t>(y) * width_ + x];
    }
    return direct_[static_cast<std::size_t>(y) * width_ + x];
}

} // namespace f1
