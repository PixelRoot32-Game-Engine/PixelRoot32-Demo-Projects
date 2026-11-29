/**
 * @file Gears.h
 * @brief The two-speed box: LOW, HI, and what a held button is allowed to do.
 *
 * The original has a manual two-speed gearbox -- LOW to pull away, HI for the
 * top end -- and the whole feel of the car comes from two facts: the low gear
 * accelerates harder, and the high gear is the only way past LOW's ceiling.
 * Both are numbers, so both are testable without a road.
 *
 * Shifts are edge-triggered *here*, not in the scene. "A held button shifts
 * once" is a rule of the car, and a rule that lives in the input layer can only
 * be checked by playing; a rule that lives here is a line in the host suite.
 *
 * Speeds are Q8 segments per second, the same unit the projection counts in, so
 * nothing in the demo converts between two notions of "how fast".
 */
#pragma once

#include <cstdint>

namespace f1 {

/// The two gears. There is no neutral: LOW is the gear the car starts in.
enum class Gear : std::uint8_t { Low, High };

/// What the driver is asking for this frame. Levels, not edges: edges are the
/// gearbox's business.
struct Driving {
    bool throttle = false;
    bool brake = false;
    bool shiftUp = false;
    bool shiftDown = false;
};

/// The gearbox and the speed it has produced.
struct GearBox {
    /// Top speed in LOW: 135 km/h at the demo's 15 km/h per segment/second.
    static constexpr std::int32_t kLowTopQ8 = 9 << 8;
    /// Top speed in HI: the cabinet's 300 km/h.
    static constexpr std::int32_t kHighTopQ8 = 20 << 8;
    /// Pull in LOW, in segments per second squared.
    static constexpr std::int32_t kLowAccelQ8 = 7 << 8;
    /// Pull in HI: half of LOW, which is the whole reason to shift down.
    static constexpr std::int32_t kHighAccelQ8 = 7 << 7;
    /// Braking is stronger than either gear, so a mistake is recoverable.
    static constexpr std::int32_t kBrakeQ8 = 22 << 8;
    /// Engine and rolling drag with no pedal held. The manual's "press A to
    /// accelerate and release to decelerate" is this number: from HI's top the
    /// car coasts to a stop in a little over three seconds, so lifting off is a
    /// decision rather than a formality.
    static constexpr std::int32_t kDragQ8 = 6 << 8;

    /// @brief Advances one frame: shifts, then pedals, then the speed clamp.
    void step(const Driving& input, std::int32_t dtMs);

    /// @brief Back to a standing start in LOW.
    void reset();

    /// @brief Everything stopped, gear kept: what a finished or dead race needs.
    void halt();

    /// @brief Takes speed away from outside the pedals: grass, gravel, a wall.
    ///
    /// Separate from `step` because it is not the driver's input and must not be
    /// able to push the car forward: only down, and never below zero.
    void slow(std::int32_t deltaQ8);

    [[nodiscard]] Gear gear() const { return gear_; }
    [[nodiscard]] std::int32_t speedQ8() const { return speedQ8_; }

    /// @brief Top speed of the gear the car is in.
    [[nodiscard]] std::int32_t topQ8() const {
        return gear_ == Gear::High ? kHighTopQ8 : kLowTopQ8;
    }

    /// @brief Speed as a share of HI's top, 0..100: what fills the tachometer.
    [[nodiscard]] int percentOfTop() const {
        return static_cast<int>(speedQ8_ * 100 / kHighTopQ8);
    }

    /// @brief The number the HUD shows, in km/h.
    [[nodiscard]] int kmh() const { return static_cast<int>(speedQ8_ * 15 / 256); }

private:
    Gear gear_ = Gear::Low;
    std::int32_t speedQ8_ = 0;
    bool upHeld_ = false;
    bool downHeld_ = false;
};

inline void GearBox::step(const Driving& input, std::int32_t dtMs) {
    if (dtMs <= 0) {
        return;
    }

    // The shift is consumed on the frame the button goes down. Holding it does
    // nothing more, so a gear cannot be lost by leaning on the D-pad.
    if (input.shiftUp && !upHeld_) {
        gear_ = Gear::High;
    }
    if (input.shiftDown && !downHeld_) {
        gear_ = Gear::Low;
        if (speedQ8_ > kLowTopQ8) {
            // Shifting down brakes the car to the lower gear's ceiling, the way
            // dropping a gear does in the original.
            speedQ8_ = kLowTopQ8;
        }
    }
    upHeld_ = input.shiftUp;
    downHeld_ = input.shiftDown;

    if (input.brake) {
        speedQ8_ -= kBrakeQ8 * dtMs / 1000;
    } else if (input.throttle) {
        const std::int32_t accel = gear_ == Gear::High ? kHighAccelQ8 : kLowAccelQ8;
        speedQ8_ += accel * dtMs / 1000;
    } else {
        speedQ8_ -= kDragQ8 * dtMs / 1000;
    }

    if (speedQ8_ < 0) {
        speedQ8_ = 0;
    }
    if (speedQ8_ > topQ8()) {
        speedQ8_ = topQ8();
    }
}

inline void GearBox::reset() {
    gear_ = Gear::Low;
    speedQ8_ = 0;
    upHeld_ = false;
    downHeld_ = false;
}

inline void GearBox::halt() {
    speedQ8_ = 0;
}

inline void GearBox::slow(std::int32_t deltaQ8) {
    if (deltaQ8 <= 0) {
        return;
    }
    speedQ8_ -= deltaQ8;
    if (speedQ8_ < 0) {
        speedQ8_ = 0;
    }
}

} // namespace f1
