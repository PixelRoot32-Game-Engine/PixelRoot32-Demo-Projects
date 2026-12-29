#pragma once

#include "BenchScenario.h"

namespace superpixelroot {
class SuperPixelrootScene;
}

namespace superpixelroot::platform::bench {

/**
 * @brief Applies the mid-run scene staging hooks for the scripted frame.
 *
 * World scenarios use per-frame step tables (teleports, room/level resets,
 * enemy/hazard staging); a few scenarios keep hand-written checks. Must run
 * after the frame input is fed and before the scene update.
 *
 * @param scenario Scripted scenario id.
 * @param frame Zero-based scripted frame index.
 * @param scene Scene to stage.
 */
void applyMidRun(ScenarioId scenario, int frame,
                 superpixelroot::SuperPixelrootScene& scene);

}  // namespace superpixelroot::platform::bench
