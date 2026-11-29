/**
 * @file TitleScene.h
 * @brief The screen the demo opens on: three levels, a cursor, and a way in.
 *
 * The scene owns almost nothing. The levels are a table in `rules/Levels.h`, the
 * layout is `render/TitlePainter.h`, and the only state here is which line the
 * cursor is on and whether the buttons were already down last frame. That is
 * deliberate: the screen is data and a painter, so the suite can assert what it
 * prints and the preview can draw it without a board.
 *
 * Selecting a level hands the number to `RaceScene::beginLevel` and swaps the
 * scene; the engine calls the race scene's `init()`, which starts the race from
 * that level's first circuit.
 */
#pragma once

#include <core/Scene.h>
#include <graphics/Renderer.h>

namespace f1 {

class RaceScene;

class TitleScene : public pixelroot32::core::Scene {
public:
    void init() override;
    void update(unsigned long deltaTime) override;
    void draw(pixelroot32::graphics::Renderer& renderer) override;

    /// @brief The race this screen starts. Owned by the platform file, like every
    ///        scene in this demo.
    void setRaceScene(RaceScene* race) { race_ = race; }

    [[nodiscard]] int selectedLevel() const { return selected_; }

private:
    RaceScene* race_ = nullptr;

    /// The level the cursor is on. It survives a trip back to the title, so a
    /// player who finished level 1 finds the cursor where they left it.
    int selected_ = 0;

    bool upHeld_ = false;
    bool downHeld_ = false;
    bool startHeld_ = false;
};

} // namespace f1
