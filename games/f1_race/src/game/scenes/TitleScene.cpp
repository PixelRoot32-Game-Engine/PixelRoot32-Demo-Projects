#include "game/scenes/TitleScene.h"

#include <core/Engine.h>

#include "game/render/InkColor.h"
#include "game/render/TitlePainter.h"
#include "game/rules/Controls.h"
#include "game/rules/Levels.h"
#include "game/scenes/RaceScene.h"

namespace pr32 = pixelroot32;

extern pr32::core::Engine engine;

namespace f1 {

namespace gfx = pr32::graphics;

namespace {

/// The screen as the engine provides it: two primitives and the inks the
/// painter names. Everything about what to draw is in `TitlePainter.h`.
struct RendererTarget {
    gfx::Renderer& renderer;

    void rect(int x, int y, int w, int h, hud::Ink ink) {
        renderer.drawFilledRectangle(x, y, w, h, render::colorOf(ink));
    }

    void text(const char* text, int x, int y, int scale, hud::Ink ink) {
        renderer.drawText(text, x, y, render::colorOf(ink), scale);
    }
};

} // namespace

void TitleScene::init() {
    // The cursor is not reset: coming back from a finished level should land on
    // the level that was just played.
    if (selected_ < 0 || selected_ >= levels::kLevelCount) {
        selected_ = 0;
    }
    upHeld_ = false;
    downHeld_ = false;
    startHeld_ = false;
}

void TitleScene::update(unsigned long deltaTime) {
    Scene::update(deltaTime);

    auto& input = engine.getInputManager();

    // A menu is edges, on purpose: one press moves the cursor once, however long
    // the pad is held down.
    const bool up = input.isButtonPressed(controls::kUp);
    if (up && !upHeld_) {
        selected_ = (selected_ + levels::kLevelCount - 1) % levels::kLevelCount;
    }
    upHeld_ = up;

    const bool down = input.isButtonPressed(controls::kDown);
    if (down && !downHeld_) {
        selected_ = (selected_ + 1) % levels::kLevelCount;
    }
    downHeld_ = down;

    // A starts the level, and so does Start: on the panel they are different
    // buttons and both feel like "go".
    const bool start = input.isButtonPressed(controls::kStart) ||
                       input.isButtonPressed(controls::kA);
    if (start && !startHeld_ && race_ != nullptr) {
        race_->beginLevel(selected_);
        engine.setScene(race_);
        return;
    }
    startHeld_ = start;
}

void TitleScene::draw(gfx::Renderer& renderer) {
    const levels::Level& chosen = levels::kLevels[selected_];

    RendererTarget target{renderer};
    title::paint(target, renderer.getLogicalWidth(), renderer.getLogicalHeight(), selected_,
                 chosen.first, levels::last(chosen));

    Scene::draw(renderer);
}

} // namespace f1
