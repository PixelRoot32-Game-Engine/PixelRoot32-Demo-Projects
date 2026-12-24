#pragma once

#include <cstdint>

namespace superpixelroot::rules {

/**
 * @class FixedStep
 * @brief Fixed 60 Hz clock with a bounded catch-up.
 *
 * Rules run on this clock instead of on the frame delta, so simulated time
 * alone decides the game state and the same script reproduces the same run at
 * any frame rate. A stall cannot queue a burst of ticks: the surplus is
 * dropped and only the sub-tick remainder survives.
 */
class FixedStep {
public:
    /// One tick: the 60 Hz period, in microseconds.
    static constexpr uint32_t TickMicros = 16667;
    /// Upper bound on ticks per frame; anything beyond is dropped.
    static constexpr int MaxTicksPerFrame = 5;
    /// Millisecond value handed to per-frame work for one tick.
    static constexpr uint32_t TickMs = 16;

    /**
     * @brief Adds one frame delta and reports how many ticks to run.
     * @param deltaMillis Frame delta since the previous call, in milliseconds.
     * @return Ticks to run this frame, 0..MaxTicksPerFrame.
     */
    int advance(uint32_t deltaMillis);

    /**
     * @brief Adds a high-resolution frame delta and reports ticks to run,
     *        rounding to the nearest tick with a signed sub-tick remainder.
     *
     * Used by the native simulator's wall-clock loop: a frame arriving within
     * half a tick of the 60 Hz period (e.g. 16.5-17.0 ms vsync intervals)
     * always runs exactly one tick instead of occasionally flipping between 0
     * and 2 ticks. Deterministic callers keep advance().
     */
    int advanceRoundedMicros(uint64_t deltaMicros);

    /// Clears the accumulator so a new run starts on a clean clock.
    void reset();

    /// Unconsumed sub-tick time left for the next call, in microseconds.
    uint32_t remainderMicros() const;

private:
    uint64_t accumulatorMicros = 0;
    int64_t roundedErrorMicros = 0;
};

}  // namespace superpixelroot::rules
