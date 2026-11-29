#include "game/render/Hud.h"

#include <graphics/Color.h>

#include "game/render/HudPainter.h"

namespace f1 {

namespace gfx = pixelroot32::graphics;

namespace {

/// The band's surface, as the engine provides it: two primitives and the three
/// colours `hud::Ink` names. Everything about *what* to draw is in
/// `HudPainter.h`, which is also what the preview tool and the host suite run.
struct RendererTarget {
    gfx::Renderer& renderer;

    static gfx::Color colorOf(hud::Ink ink) {
        switch (ink) {
            case hud::Ink::White:
                return gfx::Color::White;
            case hud::Ink::Gray:
                return gfx::Color::Gray;
            case hud::Ink::Black:
            default:
                return gfx::Color::Black;
        }
    }

    void rect(int x, int y, int w, int h, hud::Ink ink) {
        renderer.drawFilledRectangle(x, y, w, h, colorOf(ink));
    }

    void text(const char* text, int x, int y, int scale, hud::Ink ink) {
        renderer.drawText(text, x, y, colorOf(ink), scale);
    }
};

} // namespace

void Hud::draw(gfx::Renderer& renderer, int width, const Race& race, const GearBox& gears) {
    RendererTarget target{renderer};
    hud::paint(target, width, race, gears);
}

} // namespace f1
