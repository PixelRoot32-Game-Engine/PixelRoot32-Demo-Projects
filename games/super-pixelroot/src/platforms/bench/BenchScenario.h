#pragma once

#include <cstdint>
#include <string_view>

namespace superpixelroot::platform::bench {

/**
 * @enum ScenarioId
 * @brief Scripted bench scenarios. One id per entry in the scenario table.
 */
enum class ScenarioId : uint8_t {
    Idle,
    Walk,
    Runjump,
    Pipe,
    Viewer,
    Bonus,
    Full,
    Auto,
    Title,
    Trampoline,
    Castle,
    Boss,
    Ending,
    Underwater,
    Leaping,
    Water,
    Underground,
    Slide,
    Crawl,
    Star,
    Fireworks,
    Buzzy,
    Hardmode,
    Hammerbro,
    Lakitu,
    Bulletbill,
    Vine,
    Climb,
    Anim,
    Pause,
    W12,
    W13,
    W14,
    W21,
    W22,
    W23,
    W24,
    W31,
    W32,
    W33,
    W34,
    W41,
    W42,
    W43,
    W44,
    W51,
    W52,
    W53,
    W54,
    W61,
    W62,
    W63,
    W64,
    W71,
    W72,
    W73,
    W74,
    W81,
    W82,
    W83,
    W84
};

/**
 * @brief Looks up a scenario id by its command-line name.
 * @param name Scenario name as passed on the command line.
 * @param out Receives the matching id when found; left unchanged on a miss.
 * @return true when the name matches a scenario table entry, false otherwise.
 */
bool findScenario(std::string_view name, ScenarioId& out);

/**
 * @brief Returns the default frame count of a scenario from the table.
 * @param id Scenario id.
 * @return Default frame count; 900 when the id has no table entry.
 */
int defaultFrames(ScenarioId id);

}  // namespace superpixelroot::platform::bench
