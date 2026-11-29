#include "game/scenes/RaceScene.h"

#include <cstdio>
#include <cstring>

#include <core/Engine.h>
#include <graphics/Color.h>

#include "game/rules/Palette.h"

namespace pr32 = pixelroot32;

extern pr32::core::Engine engine;

namespace f1 {

namespace gfx = pr32::graphics;
using gfx::Color;

namespace {

constexpr int kHudHeight = 46;
constexpr int kSwatchSize = 22;
constexpr int kSwatchGap = 4;
constexpr int kSwatchColumns = 3;

/// The names printed beside the swatches, in `Role` order.
constexpr const char* kRoleNames[palette::kRoleCount] = {
    "SKY", "GRASS", "ASPHALT", "KERB", "CENTRE", "INK", "CAR", "AMBER", "BLUE",
};

} // namespace

void RaceScene::init() {
    auto& renderer = engine.getRenderer();
    surface_.bind(renderer.getDrawSurface(), renderer.getLogicalWidth(),
                  renderer.getLogicalHeight());
}

void RaceScene::update(unsigned long deltaTime) {
    Scene::update(deltaTime);

    const bool held = engine.getInputManager().isButtonPressed(4);
    if (held && !aHeld_) {
        reversed_ = !reversed_;
    }
    aHeld_ = held;
}

void RaceScene::draw(gfx::Renderer& renderer) {
    const int width = renderer.getLogicalWidth();
    const int height = renderer.getLogicalHeight();

    // Background first, and straight into the framebuffer: this is the write
    // path the road will use, exercised across the whole screen rather than in
    // a corner where a stride bug would not show.
    const int horizon = kHudHeight + (height - kHudHeight) * 55 / 100;
    surface_.fill(0, 0, width, kHudHeight, palette::rgb(palette::Role::Ink));
    surface_.fill(0, kHudHeight, width, horizon - kHudHeight,
                  palette::rgb(palette::Role::Sky));
    surface_.fill(0, horizon, width, height - horizon,
                  palette::rgb(palette::Role::Grass));

    Scene::draw(renderer);

    // HUD: primitives on top of raw pixels, which is the coexistence the road
    // renderer needs.
    renderer.drawText("F-1 RACE", 6, 4, Color::White, 2);
    renderer.drawText("COLOUR PROBE / F1", 6, 22, Color::White, 1);
    renderer.drawText("A - SWAP", 6, 33, Color::White, 1);

    drawProbe(renderer, 8, kHudHeight + 10);

    // Legend on the right, one line per role.
    const int legendX = 8 + kSwatchColumns * (kSwatchSize + kSwatchGap) + 10;
    int legendY = kHudHeight + 10;
    for (int i = 0; i < palette::kRoleCount; ++i) {
        const int role = reversed_ ? (palette::kRoleCount - 1 - i) : i;
        renderer.drawText(kRoleNames[role], legendX, legendY, Color::White, 1);
        legendY += 10;
    }

    // A primitive-written block, read back the same way the swatches are, so
    // the probe covers both directions (raw then primitive, primitive then
    // raw) and not just the one it happens to draw first.
    const int primX = legendX;
    const int primY = legendY + 12;
    renderer.drawFilledRectangle(primX, primY, 26, 26, Color::White);
    renderer.drawFilledRectangle(primX + 30, primY, 26, 26, Color::Black);
    renderer.drawText("PRIM", primX, primY + 30, Color::White, 1);

    checked_ = palette::kRoleCount + 1;
    passed_ = 0;

    // Verify the raw swatches and the primitive block against the value this
    // backend is supposed to store for that colour.
    for (int slot = 0; slot < palette::kRoleCount; ++slot) {
        const int column = slot % kSwatchColumns;
        const int row = slot / kSwatchColumns;
        const int x = 8 + column * (kSwatchSize + kSwatchGap);
        const int y = kHudHeight + 10 + row * (kSwatchSize + kSwatchGap);
        const palette::Role role =
            static_cast<palette::Role>(reversed_ ? (palette::kRoleCount - 1 - slot) : slot);
        if (surface_.read(x + kSwatchSize / 2, y + kSwatchSize / 2) ==
            surface_.encode(palette::rgb(role))) {
            ++passed_;
        }
    }
    if (surface_.read(primX + 13, primY + 13) ==
        surface_.encode(palette::rgb(palette::Role::CentreLine))) {
        ++passed_;
    }

    char status[32];
    std::snprintf(status, sizeof(status), "%s %d/%d", passed_ == checked_ ? "PASS" : "FAIL",
                  passed_, checked_);
    renderer.drawText(status, width - 6 * static_cast<int>(std::strlen(status)) - 6, 33,
                      Color::White, 1);
}

void RaceScene::drawProbe(gfx::Renderer& renderer, int originX, int originY) {
    for (int slot = 0; slot < palette::kRoleCount; ++slot) {
        const int column = slot % kSwatchColumns;
        const int row = slot / kSwatchColumns;
        const int x = originX + column * (kSwatchSize + kSwatchGap);
        const int y = originY + row * (kSwatchSize + kSwatchGap);
        const palette::Role role =
            static_cast<palette::Role>(reversed_ ? (palette::kRoleCount - 1 - slot) : slot);

        surface_.fill(x, y, kSwatchSize, kSwatchSize, palette::rgb(role));
        // One-pixel outline drawn by the engine, immediately over the raw
        // span: adjacent pixels from the two paths, which is where a stride or
        // colour-space mistake shows first.
        renderer.drawRectangle(x - 1, y - 1, kSwatchSize + 2, kSwatchSize + 2, Color::White);
    }
}

} // namespace f1
