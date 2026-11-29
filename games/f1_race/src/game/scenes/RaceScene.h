/**
 * @file RaceScene.h
 * @brief Phase F2: the road, driven by the keyboard, with no car yet.
 *
 * The circuit is a curvature table, the renderer projects it per screen row,
 * and the only thing the player controls is how fast the camera runs along it
 * and how far off-centre it sits. That is enough to answer the only question
 * this phase asks: does the projection read as a road?
 */
#pragma once

#include <cstdint>

#include <core/Scene.h>
#include <graphics/Renderer.h>

#include "game/render/RoadRenderer.h"
#include "game/rules/Circuit.h"
#include "game/rules/RoadMath.h"

namespace f1 {

class RaceScene : public pixelroot32::core::Scene {
public:
    void init() override;
    void update(unsigned long deltaTime) override;
    void draw(pixelroot32::graphics::Renderer& renderer) override;

private:
    /// Reads the pad and moves the camera: this is the whole of F2's input.
    void drive(unsigned long deltaTime);

    /// Cycles the generated circuits, so all of them can be reviewed on screen.
    void nextCircuit();

    /// F1's colour probe, kept on Select: it re-checks the contract on a board.
    void drawProbe(pixelroot32::graphics::Renderer& renderer);

    RoadRenderer road_;
    road::Camera camera_;
    const Circuit* circuit_ = nullptr;
    int circuitIndex_ = 0;
    std::int32_t speedQ8_ = 0;   ///< Segments per second, Q8.
    bool probe_ = false;
    bool selectHeld_ = false;
    bool startHeld_ = false;
};

} // namespace f1
