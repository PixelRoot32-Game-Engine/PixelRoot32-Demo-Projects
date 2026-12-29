#pragma once

#include <string>

#include "BenchScenario.h"

namespace superpixelroot {
class SuperPixelrootScene;
}

namespace superpixelroot::platform::bench {

/**
 * @brief Sets scene options that must be applied before Engine::init().
 *
 * Only the frozen level viewer needs pre-init state: it turns viewer mode on
 * and selects the start level from --level (1-1 when absent or invalid).
 *
 * @param scene Scene to configure.
 * @param scenario Scripted scenario id.
 * @param levelArg Raw --level argument, or an empty string.
 */
void configureScenarioBeforeInit(superpixelroot::SuperPixelrootScene& scene,
                                 ScenarioId scenario,
                                 const std::string& levelArg);

/**
 * @brief Places the scene on the start level/room/hazards of a scenario.
 *
 * Runs after Engine::init() and setScene(). Scenarios with a fixed start
 * stage their level, room, enemies and hazards; the rest fall back to
 * --level/--room, then to 1-1 (except `title`, which boots to the title).
 *
 * @param scene Scene to stage.
 * @param scenario Scripted scenario id.
 * @param levelArg Raw --level argument, or an empty string.
 * @param roomArg --room value, or -1 when not given.
 */
void setupScenarioAfterInit(superpixelroot::SuperPixelrootScene& scene,
                            ScenarioId scenario,
                            const std::string& levelArg, int roomArg);

}  // namespace superpixelroot::platform::bench
