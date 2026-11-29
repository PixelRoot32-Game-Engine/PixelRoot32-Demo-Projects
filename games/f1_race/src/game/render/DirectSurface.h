/**
 * @file DirectSurface.h
 * @brief Raw writes into whichever framebuffer the driver exposes.
 *
 * The engine's primitives are the abstract surface; a pseudo-3D road needs the
 * concrete one, because a scanline of tarmac is a `memset`, not a rectangle
 * per pixel. This is the only class in the demo that touches pixels, and the
 * probe of F1 is its first user: the road renderer of F2 adds `span()` calls,
 * not a new way to write memory.
 *
 * Two backends, decided once at bind():
 *
 *   - ESP32 `TFT_eSPI_Drawer::getSpriteBuffer()`: one byte per pixel, RGB332,
 *     stride = logical width.
 *   - native `SDL2_Drawer::getPixelBuffer()`: one `uint16_t` per pixel,
 *     RGB565. `getSpriteBuffer()` returns `nullptr` there (verified against
 *     engine 1.15.0), so the choice has to be made per driver and not per
 *     platform in a compile-time branch.
 *
 * Neither path installs a palette LUT. `DrawSurface::setPalette8()` exists,
 * but it replaces the expansion of every byte in the frame -- including the
 * bytes the engine's own primitives wrote -- so it cannot coexist with a
 * HUD drawn through `Renderer`. Keeping raw writes in RGB332 is what makes
 * the two agree without a LUT.
 */
#pragma once

#include <cstdint>

#include <graphics/DrawSurface.h>

#include "game/rules/Palette.h"

namespace f1 {

class DirectSurface {
public:
    /**
     * @brief Bind to a driver's framebuffer.
     * @param surface The draw surface behind the renderer.
     * @param width   Logical width in pixels.
     * @param height  Logical height in pixels.
     */
    void bind(pixelroot32::graphics::DrawSurface& surface, int width, int height);

    /// @brief True when a framebuffer was found and has a sane size.
    [[nodiscard]] bool ready() const {
        return width_ > 0 && height_ > 0 && (indexed_ != nullptr || direct_ != nullptr);
    }

    /// @brief True when the bound framebuffer is the 8bpp RGB332 one (ESP32).
    [[nodiscard]] bool isIndexed() const { return indexed_ != nullptr; }

    /// @brief The value this surface stores for a colour, for read-back checks.
    [[nodiscard]] std::uint16_t encode(palette::Rgb colour) const {
        return indexed_ != nullptr ? static_cast<std::uint16_t>(palette::toRgb332(colour))
                                   : palette::toRgb565(colour);
    }

    /// @brief One horizontal run of pixels. Clipped to the framebuffer.
    void span(int x, int y, int width, palette::Rgb colour);

    /// @brief A filled rectangle built from spans.
    void fill(int x, int y, int width, int height, palette::Rgb colour);

    /**
     * @brief The raw value at a pixel, or 0 when out of bounds.
     *
     * Indexed surfaces return the RGB332 byte widened to 16 bits, so a caller
     * can compare it against `encode()` without knowing which backend ran.
     */
    [[nodiscard]] std::uint16_t read(int x, int y) const;

private:
    std::uint8_t* indexed_ = nullptr;   ///< 8bpp RGB332 framebuffer, if any.
    std::uint16_t* direct_ = nullptr;   ///< RGB565 framebuffer, if any.
    int width_ = 0;
    int height_ = 0;
};

} // namespace f1
