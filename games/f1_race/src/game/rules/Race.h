/**
 * @file Race.h
 * @brief The clock, the laps and the score: three rules that fit in a struct.
 *
 * The original is not a race against anyone. There is a clock per circuit, two
 * laps to run, and the score is the distance covered -- so "winning" is
 * covering more ground before the clock eats you. This header is that whole
 * rule set, with no road, no car and no engine in it, which is why the host
 * suite can run a full race in microseconds.
 */
#pragma once

#include <cstdint>

#include "game/rules/Circuit.h"

namespace f1 {

/// Where a circuit stands.
enum class RaceState : std::uint8_t {
    Running,    ///< Clock ticking, laps to go.
    TimedOut,   ///< The clock reached zero: the car stops where it is.
    Finished,   ///< Both laps done: the circuit is cleared.
};

struct Race {
    /// Two laps per circuit, as the manual says: the first refills the clock,
    /// the second clears the circuit.
    static constexpr int kLaps = 2;

    /// One point per this many world units of distance. Ten keeps the score in
    /// the hundreds during a lap, which is the range the original showed.
    static constexpr std::uint32_t kWorldUnitsPerPoint = 10;

    void start(const Circuit& circuit) {
        timeLeftMs = static_cast<std::int32_t>(circuit.lapTime) * 1000;
        distanceQ8 = 0;
        lap = 1;
        state = RaceState::Running;
    }

    /// @brief Consumes clock and banks distance for one frame.
    void advance(std::int32_t dtMs, std::int32_t distanceDeltaQ8) {
        if (state != RaceState::Running || dtMs <= 0) {
            return;
        }
        if (distanceDeltaQ8 > 0) {
            distanceQ8 += static_cast<std::uint32_t>(distanceDeltaQ8);
        }
        timeLeftMs -= dtMs;
        if (timeLeftMs <= 0) {
            timeLeftMs = 0;
            state = RaceState::TimedOut;
        }
    }

    /**
     * @brief Takes time off the clock for a mistake.
     *
     * A collision costs time twice -- the 1.5 s spent stationary and a fixed
     * penalty on top -- and a clock that dies from the penalty ends the race the
     * same way one that ran out does. That is why this is here and not in the
     * crash: the clock has one way of stopping.
     */
    void penalise(std::int32_t ms) {
        if (state != RaceState::Running || ms <= 0) {
            return;
        }
        timeLeftMs -= ms;
        if (timeLeftMs <= 0) {
            timeLeftMs = 0;
            state = RaceState::TimedOut;
        }
    }

    /// @brief Called when the car crosses the start line.
    void crossLine(const Circuit& circuit) {
        if (state != RaceState::Running) {
            return;
        }
        if (lap < kLaps) {
            ++lap;
            // The first lap repays the clock in full: the second lap is a fresh
            // attempt at the same circuit, not a continuation of the first.
            timeLeftMs = static_cast<std::int32_t>(circuit.lapTime) * 1000;
        } else {
            state = RaceState::Finished;
        }
    }

    /// @brief Distance covered, in points.
    [[nodiscard]] std::uint32_t score() const {
        return (distanceQ8 * static_cast<std::uint32_t>(kSegmentLength)) /
               (256u * kWorldUnitsPerPoint);
    }

    /// @brief Whole seconds on the clock, rounded up: the clock shows 1 until it
    ///        actually reaches zero, which is how a countdown is read.
    [[nodiscard]] int secondsLeft() const { return (timeLeftMs + 999) / 1000; }

    std::int32_t timeLeftMs = 0;
    std::uint32_t distanceQ8 = 0;   ///< Total distance travelled, Q8 segments.
    std::uint8_t lap = 1;           ///< 1 or 2; the lap being run.
    RaceState state = RaceState::Running;
};

} // namespace f1
