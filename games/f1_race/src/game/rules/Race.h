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

    /// @brief Start lights: three seconds between the green flag and the clock.
    ///
    /// The original opens every circuit with a countdown, and it is not a
    /// cosmetic pause: the clock starts on GO, so the three seconds are free and
    /// every player gets the same standing start. The counter lives here, where
    /// the clock lives, so no scene can forget to freeze one without the other.
    static constexpr std::int32_t kCountdownMs = 3000;

    /// @brief The endless fifth circuit: the first lap pays this much, and every
    ///        lap after it pays less, as the original's does.
    static constexpr std::int32_t kEndlessFirstExtensionMs = 20000;
    static constexpr std::int32_t kEndlessStepMs = 3000;
    static constexpr std::int32_t kEndlessFloorMs = 5000;

    /**
     * @param endless True for the fifth circuit of a level, which never finishes
     *        and only ends when the clock does.
     */
    void start(const Circuit& circuit, bool endless = false) {
        timeLeftMs = static_cast<std::int32_t>(circuit.lapTime) * 1000;
        distanceQ8 = 0;
        lap = 1;
        state = RaceState::Running;
        countdownMs = 0;
        endless_ = endless;
        extensionMs = kEndlessFirstExtensionMs;
    }

    /**
     * @brief Arms the start lights.
     *
     * Not armed by `start()` on purpose: the countdown is the scene's, because
     * only a scene has lights and a beep. A host test starts a race on the clock
     * and drives; the demo arms three seconds and hears them go out.
     */
    void armCountdown(std::int32_t ms = kCountdownMs) { countdownMs = ms < 0 ? 0 : ms; }

    /**
     * @brief One frame of the start lights.
     *
     * @return true while the lights still hold the car. The frame the countdown
     *         reaches zero returns false, and the clock has not moved: the three
     *         seconds are not charged to the race.
     */
    bool countdownStep(std::int32_t dtMs) {
        if (countdownMs <= 0 || dtMs <= 0) {
            return false;
        }
        countdownMs -= dtMs;
        if (countdownMs < 0) {
            countdownMs = 0;
        }
        return countdownMs > 0;
    }

    /// @brief Whole seconds still on the start lights: 3, 2, 1, then 0 for GO.
    [[nodiscard]] int countdownSeconds() const { return (countdownMs + 999) / 1000; }

    [[nodiscard]] bool endless() const { return endless_; }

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
        if (endless_) {
            // The fifth circuit of a level never ends. Each lap buys less time
            // than the one before, down to a floor: a good driver lasts longer,
            // and nobody lasts forever.
            if (lap < 255) {
                ++lap;
            }
            timeLeftMs += extensionMs;
            extensionMs -= kEndlessStepMs;
            if (extensionMs < kEndlessFloorMs) {
                extensionMs = kEndlessFloorMs;
            }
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
    std::int32_t countdownMs = 0;     ///< Start lights still to burn, in ms.
    std::int32_t extensionMs = kEndlessFirstExtensionMs;  ///< Next endless lap's pay.
    std::uint32_t distanceQ8 = 0;   ///< Total distance travelled, Q8 segments.
    std::uint8_t lap = 1;           ///< 1 or 2; the lap being run.
    RaceState state = RaceState::Running;

private:
    bool endless_ = false;
};

} // namespace f1
