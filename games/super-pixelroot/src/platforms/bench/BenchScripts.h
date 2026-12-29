#pragma once

#include "BenchScenario.h"

namespace superpixelroot {
class SuperPixelrootScene;
}

namespace superpixelroot::rules {
struct InputState;
struct World;
}

namespace superpixelroot::platform::bench {

/**
 * @brief Feeds one frame of scripted buttons for a scenario.
 * @param scenario Scripted scenario id.
 * @param frame Zero-based scripted frame index.
 * @param in Input state to overwrite for this frame.
 */
void applyScript(ScenarioId scenario, int frame,
                 superpixelroot::rules::InputState& in);

/**
 * @brief Closed-loop autoplay bot: holds Right+Run and jumps at pits/walls/enemies.
 * @param w Rules world state read each frame (no engine objects involved).
 * @param jumpFrames Remaining frames of the current jump pulse; updated.
 * @param in Input state to overwrite for this frame.
 */
void applyAuto(const superpixelroot::rules::World& w, int& jumpFrames,
               superpixelroot::rules::InputState& in);

/**
 * @brief Crouch-slide harness for the 1-2 low overhang.
 * @param w Rules world state read each frame.
 * @param crawl true for the crawl fallback, false for the crouch-slide script.
 * @param in Input state to overwrite for this frame.
 */
void applySlide(const superpixelroot::rules::World& w, bool crawl,
                superpixelroot::rules::InputState& in);

/**
 * @brief Picks the per-frame input drive: closed-loop bot, slide harness or script.
 * @param scenario Scripted scenario id.
 * @param frame Zero-based scripted frame index.
 * @param scene Scene whose world state feeds the bots.
 * @param autoJumpFrames Remaining frames of the bot jump pulse; updated.
 * @param input Input state to overwrite for this frame.
 */
void feedInput(ScenarioId scenario, int frame,
               superpixelroot::SuperPixelrootScene& scene,
               int& autoJumpFrames, superpixelroot::rules::InputState& input);

}  // namespace superpixelroot::platform::bench
