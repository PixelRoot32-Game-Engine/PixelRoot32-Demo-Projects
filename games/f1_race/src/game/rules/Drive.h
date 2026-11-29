/**
 * @file Drive.h
 * @brief The driving loop -- pad to gearbox to camera -- as one steppable rule.
 *
 * This is the piece that was living in the scene, and the scene is the one place
 * a host suite cannot reach: it needs a window, a renderer and an engine. So a
 * pedal wired to an edge query produced one frame of thrust, the road never
 * moved, and only a hand on the keyboard could say so.
 *
 * The loop is not really about the screen. Given where the pad is and how long
 * the frame was, what is the car's speed, where is it on the lap and where does
 * it sit across the road? That is a function of integers, and it is here.
 */
#pragma once

#include <cstdint>

#include "game/rules/Circuit.h"
#include "game/rules/Gears.h"
#include "game/rules/Race.h"

namespace f1 {

/**
 * @brief Where the pad is: six levels, no edges.
 *
 * The struct is the contract. Reading a button as a *level* is what the pedals
 * need, and `step` below is written against levels precisely so that a held
 * pedal is a second of thrust rather than one frame of it. Start and Select are
 * not here: they toggle things on the scene, and a toggle is an edge.
 */
struct PadState {
    bool up = false;     ///< Gear lever towards HI.
    bool down = false;   ///< Gear lever towards LOW.
    bool left = false;   ///< Steer left.
    bool right = false;  ///< Steer right.
    bool a = false;      ///< Throttle.
    bool b = false;      ///< Brake.
};

/// The car, the clock and the camera, advanced one frame at a time.
struct Drive {
    /// Lateral travel per second, in the same -256..256 units as `carXQ8`: the
    /// road takes about 0.8 s to cross, which is the weave the cabinet has --
    /// quick enough to dodge a kerb, slow enough to aim. A rate, not a step per
    /// press: holding a direction is what moves the car.
    static constexpr std::int32_t kSteerQ8 = 640;

    /// The car's lateral range: -256 is the left edge of the tarmac, 256 the
    /// right one.
    static constexpr std::int32_t kMaxLateralQ8 = 256;

    /// @brief A standing start in LOW, clock full, car on the centreline.
    void start(const Circuit& circuit) {
        gears.reset();
        race.start(circuit);
        zQ8 = 0;
        carXQ8 = 0;
        steer = 0;
    }

    /**
     * @brief One frame: the wheel, the pedals, the lap, the clock.
     *
     * Order matters and is the same one the scene used: the wheel moves the car
     * across the road, the gearbox turns the pedals into a speed, the race banks
     * the distance the speed bought, and only then does the lap counter get a
     * chance to cross the line.
     */
    void step(const PadState& pad, std::int32_t dtMs, const Circuit& circuit) {
        steer = (pad.right ? 1 : 0) - (pad.left ? 1 : 0);
        carXQ8 += steer * kSteerQ8 * dtMs / 1000;
        if (carXQ8 > kMaxLateralQ8) {
            carXQ8 = kMaxLateralQ8;
        }
        if (carXQ8 < -kMaxLateralQ8) {
            carXQ8 = -kMaxLateralQ8;
        }

        // A stopped clock stops the car where it is: the pedals do nothing, the
        // speed is zeroed and the gear is kept, so the next circuit still starts
        // in LOW. Stepping the gearbox as well as halting it would let a held
        // throttle pull the car along a frozen lap.
        if (race.state != RaceState::Running) {
            gears.halt();
        } else {
            Driving request;
            request.throttle = pad.a;
            request.brake = pad.b;
            request.shiftUp = pad.up;
            request.shiftDown = pad.down;
            gears.step(request, dtMs);
        }

        const std::int32_t travelledQ8 = gears.speedQ8() * dtMs / 1000;
        race.advance(dtMs, travelledQ8);

        const std::uint32_t lapQ8 = static_cast<std::uint32_t>(circuit.count) << 8;
        if (travelledQ8 <= 0 || lapQ8 == 0) {
            return;
        }

        zQ8 += static_cast<std::uint32_t>(travelledQ8);
        while (zQ8 >= lapQ8) {
            zQ8 -= lapQ8;
            // Nothing else happens on the line: the car keeps its speed and the
            // next lap starts from the same place.
            race.crossLine(circuit);
        }
    }

    GearBox gears;
    Race race;
    std::uint32_t zQ8 = 0;      ///< Position along the lap, Q8 segments.
    std::int32_t carXQ8 = 0;    ///< -256 left edge, 0 centre, 256 right edge.
    int steer = 0;              ///< -1, 0 or 1: which way the wheel is turned.
};

} // namespace f1
