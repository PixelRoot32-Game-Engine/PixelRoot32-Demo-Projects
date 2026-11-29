/**
 * @file Crash.h
 * @brief What happens to the car between hitting a rival and driving again.
 *
 * The original does not end the race on a collision: it burns the car for a
 * moment, leaves it disabled for a second and a half, and takes time off the
 * clock. That is three facts and no rendering, so it belongs here rather than in
 * the scene -- and the state is *derived* from the time left instead of stored
 * beside it, so the blast cannot disagree with the stall or with the frame the
 * painter is on.
 *
 * Nothing in this header knows about `Race`; the penalty is a constant the
 * driving loop applies, which keeps the clock and the crash from depending on
 * each other in both directions.
 */
#pragma once

#include <cstdint>

namespace f1 {

/// Where the car is in the crash.
enum class CrashState : std::uint8_t {
    Driving,   ///< In the driver's hands.
    Blast,     ///< The explosion: the car is a cloud of squares, not a car.
    Stalled,   ///< Engine stopped, off the road, clock still running.
};

/// The car's condition after a collision.
struct Crash {
    /// Long enough to read as an explosion at 30 fps: three frames of 160 ms.
    static constexpr std::int32_t kBlastMs = 480;

    /// Total time out of the driver's hands, blast included. The manual's
    /// "disabled for a moment", sized so a mistake costs a straight.
    static constexpr std::int32_t kStallMs = 1500;

    /// Time taken off the clock at the moment of impact, on top of the 1.5 s
    /// spent stationary: a collision is worth about four seconds of road.
    static constexpr std::int32_t kPenaltyMs = 3000;

    /// Frames the explosion is drawn in. Three, as the cabinet's: the eye reads
    /// an explosion as a burst that resolves, not as an animation.
    static constexpr int kBlastFrames = 3;

    /// @brief Take the hit: full stall, blast first.
    void start() { leftMs_ = kStallMs; }

    /// @brief Run the clock down; at zero the car is the driver's again.
    void step(std::int32_t dtMs) {
        if (dtMs <= 0 || leftMs_ <= 0) {
            return;
        }
        leftMs_ -= dtMs;
        if (leftMs_ < 0) {
            leftMs_ = 0;
        }
    }

    void clear() { leftMs_ = 0; }

    [[nodiscard]] bool active() const { return leftMs_ > 0; }

    /// @brief The phase, derived from the time left: one number, no second copy.
    [[nodiscard]] CrashState state() const {
        if (leftMs_ <= 0) {
            return CrashState::Driving;
        }
        return (kStallMs - leftMs_) < kBlastMs ? CrashState::Blast : CrashState::Stalled;
    }

    /// @brief Which explosion frame to draw, 0..kBlastFrames-1.
    [[nodiscard]] int frame() const {
        if (state() != CrashState::Blast) {
            return 0;
        }
        const std::int32_t elapsed = kStallMs - leftMs_;
        const int frame = static_cast<int>(elapsed * kBlastFrames / kBlastMs);
        return frame < kBlastFrames ? frame : kBlastFrames - 1;
    }

    [[nodiscard]] std::int32_t leftMs() const { return leftMs_; }

private:
    std::int32_t leftMs_ = 0;
};

} // namespace f1
