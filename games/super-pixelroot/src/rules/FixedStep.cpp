#include "rules/FixedStep.h"

namespace superpixelroot::rules {

int FixedStep::advance(uint32_t deltaMillis) {
    // Convert once, in integers: milliseconds * 1000 overflows 32 bits after
    // about 70 minutes, so the accumulator is 64-bit.
    accumulatorMicros += static_cast<uint64_t>(deltaMillis) * 1000u;

    uint64_t ticks = accumulatorMicros / TickMicros;
    accumulatorMicros %= TickMicros;

    // Drop the surplus rather than queueing it: the next frame starts from the
    // sub-tick remainder only, so a stall can never replay a burst of ticks.
    if (ticks > static_cast<uint64_t>(MaxTicksPerFrame)) {
        ticks = static_cast<uint64_t>(MaxTicksPerFrame);
    }

    return static_cast<int>(ticks);
}

int FixedStep::advanceRoundedMicros(uint64_t deltaMicros) {
    roundedErrorMicros += static_cast<int64_t>(deltaMicros);
    const int64_t period = static_cast<int64_t>(TickMicros);
    const int64_t half = period / 2;
    int64_t ticks = (roundedErrorMicros >= 0)
        ? (roundedErrorMicros + half) / period
        : -((-roundedErrorMicros + half) / period);
    if (ticks < 0) ticks = 0;
    if (ticks > static_cast<int64_t>(MaxTicksPerFrame)) {
        // Long stall: drop the surplus like advance(), keeping only the
        // nearest sub-tick error so it cannot repay a burst over later frames.
        ticks = static_cast<int64_t>(MaxTicksPerFrame);
        int64_t rem = roundedErrorMicros % period;
        if (rem > half) rem -= period;
        else if (rem < -half) rem += period;
        roundedErrorMicros = rem;
    } else {
        roundedErrorMicros -= ticks * period;
    }
    return static_cast<int>(ticks);
}

void FixedStep::reset() {
    accumulatorMicros = 0;
    roundedErrorMicros = 0;
}

uint32_t FixedStep::remainderMicros() const {
    return static_cast<uint32_t>(accumulatorMicros);
}

}  // namespace superpixelroot::rules
