/**
 * @file Intro.h
 * @brief The clock that holds the race while a circuit introduces itself.
 *
 * The retail game opens every circuit on a full-screen presentation: a checkered
 * frame, the circuit's loop, and its name. The race, and its start lights, only
 * begin once that screen is done -- so the hold is a rule, not a scene detail,
 * and it lives here where the host suite can prove it.
 *
 * Keeping it out of `Race` matters: the race's clock must not tick while the
 * driver is looking at a map, and the countdown must not be armed either, or the
 * three seconds of lights would be spent behind the presentation.
 */
#pragma once

#include <cstdint>

namespace f1 {

/// @brief How long a circuit's presentation holds the screen before the lights.
struct Intro {
    /// Long enough to read a loop and a number, short enough not to be a wait.
    static constexpr std::int32_t kMs = 2600;

    /// @brief Begin the presentation.
    void start() { ms = kMs; }

    /**
     * @brief One frame of the hold.
     *
     * Zero or negative time does nothing: the rules never invent time.
     */
    void step(std::int32_t dtMs) {
        if (dtMs <= 0 || ms <= 0) {
            return;
        }
        ms -= dtMs;
        if (ms < 0) {
            ms = 0;
        }
    }

    /// @brief True while the presentation owns the screen.
    [[nodiscard]] bool active() const { return ms > 0; }

    /// @brief START: the driver has seen the circuit, arm the lights now.
    void skip() { ms = 0; }

    /// @brief Back to nothing, for a scene that is leaving the race.
    void clear() { ms = 0; }

    /// @brief Time still to hold, in milliseconds.
    std::int32_t ms = 0;
};

} // namespace f1
