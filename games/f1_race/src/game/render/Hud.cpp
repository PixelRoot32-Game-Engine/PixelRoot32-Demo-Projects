#include "game/render/Hud.h"

#include <graphics/Color.h>

#include "game/render/CircuitScreen.h"
#include "game/render/HudPainter.h"
#include "game/render/InkColor.h"

namespace f1 {

namespace gfx = pixelroot32::graphics;

namespace {

/// The band's surface, as the engine provides it: two primitives and the three
/// colours `hud::Ink` names. Everything about *what* to draw is in
/// `HudPainter.h`, which is also what the preview tool and the host suite run.
struct RendererTarget {
    gfx::Renderer& renderer;

    void rect(int x, int y, int w, int h, hud::Ink ink) {
        renderer.drawFilledRectangle(x, y, w, h, render::colorOf(ink));
    }

    void text(const char* text, int x, int y, int scale, hud::Ink ink) {
        renderer.drawText(text, x, y, render::colorOf(ink), scale);
    }

    void line(int x0, int y0, int x1, int y1, hud::Ink ink) {
        renderer.drawLine(x0, y0, x1, y1, render::colorOf(ink));
    }
};

} // namespace

void Hud::drawBand(gfx::Renderer& renderer, int width, const Race& race,
                   const GearBox& gears) {
    RendererTarget target{renderer};
    hud::paintBand(target, width, race, gears);
}

void Hud::drawMinimap(gfx::Renderer& renderer, int width, const minimap::Shape& map,
                      int dot, bool paused) {
    RendererTarget target{renderer};
    hud::paintMinimap(target, width, map, dot, paused);
}

void Hud::drawCircuitScreen(gfx::Renderer& renderer, int width, int height,
                           const minimap::Shape& map, int number) {
    RendererTarget target{renderer};
    screen::paint(target, width, height, map, number);
}

} // namespace f1
