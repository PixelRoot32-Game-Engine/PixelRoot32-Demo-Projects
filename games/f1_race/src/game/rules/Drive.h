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
 *
 * F4 adds the three ways the road can disagree with the driver, and all three
 * are in the same integer frame: the corner pushes the car outwards, the verge
 * takes speed away, and a rival in the way stops it altogether.
 */
#pragma once

#include <cstdint>

#include "game/rules/Circuit.h"
#include "game/rules/Crash.h"
#include "game/rules/Gears.h"
#include "game/rules/Race.h"
#include "game/rules/RoadMath.h"
#include "game/rules/Traffic.h"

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

    /// The kerb: the car's outer edge is exactly at the tarmac's edge here.
    static constexpr std::int32_t kMaxLateralQ8 = 256;

    /**
     * @brief How far past the kerb the car can be pushed.
     *
     * The cabinet let the car put two wheels on the grass without ending the
     * race, and that is what makes the verge a decision: holding the wheel is
     * faster than feathering it, until the grass takes the speed away. The
     * number is set so the car is still fully inside a 240-px frame at the far
     * end of it.
     */
    static constexpr std::int32_t kVergeLimitQ8 = 300;

    /// @brief Speed the grass takes away, per second, while off the tarmac.
    ///
    /// Half of LOW's pull, so a car on the grass still moves but cannot hold its
    /// speed: the mistake costs momentum before it costs a race.
    static constexpr std::int32_t kVergeDragQ8 = 5 << 8;

    /**
     * @brief Pull of a corner, as a divisor of `curve * speed`.
     *
     * The physical frame is a lateral acceleration of `speed^2 * curvature`,
     * which at low speed is nothing and at the top of HI is a handful of pixels
     * a frame. This constant is that behaviour compressed into one division:
     * with a 43-unit corner (the generated circuit's hairpins) the car drifts
     * about 1.5 units per frame at LOW's ceiling and 3 at HI's, against 10 units
     * per frame of steering. That ratio is the point -- the wheel wins, but a
     * corner at full speed has to be paid for.
     */
    static constexpr std::int32_t kSkidDivisor = 1024;

    /// One whole lateral unit of drift, in the accumulator's scale: the divisor
    /// times milliseconds, so the product below can be added up exactly.
    static constexpr std::int32_t kSkidStep = kSkidDivisor * 1000;

    /**
     * @brief How long the eye takes to catch up with the car's lateral position.
     *
     * The wheel is digital: at 30 fps one held frame moves the car 21 units, and
     * with the eye taking most of that, the whole band would jump seven pixels on
     * every tap -- a curve became a vibration instead of a sweep. The eye is a
     * camera, not a copy of the car: it follows with this much lag (first order),
     * so a tap becomes a glide and the road keeps sliding while a player corrects.
     * Measured: the per-frame movement of the band's bottom edge in a curve falls
     * from 7 px to under 2 px at 30 fps, and the sweep over a quarter-second is
     * unchanged.
     */
    static constexpr std::int32_t kEyeLagMs = 160;

    /**
     * @brief The fastest the eye may slide, in Q8 car units per second.
     *
     * The original's band moves one pixel per frame at 60 Hz while a direction is
     * held: the right edge of the tarmac walks one pixel every frame, measured
     * frame by frame on the rig (eighteen pixels in forty frames). At the demo's
     * bottom scale, a hundred pixels of half width for 256 units, that is 154
     * units a second. Copying the lateral position faster than this is what made
     * the dashes and the rivals strobe: a two-pixel dash moving six pixels a
     * frame never reads as motion. The cap keeps the amplitude -- the band still
     * follows 88 % of the car -- and gives it the original's speed, so a hard
     * correction spends itself in the car's sprite and only the sustained part of
     * a corner slides the world.
     */
    static constexpr std::int32_t kEyeMaxRateQ8 = 154 * 256;

    /// @brief A standing start in LOW, clock full, car on the centreline, lights on.
    /// @param endless True for a level's fifth circuit (see `Race::start`).
    void start(const Circuit& circuit, bool endless = false) {
        gears.reset();
        race.start(circuit, endless);
        traffic.start(circuit.traffic, kTrafficSeed ^ static_cast<std::uint32_t>(circuit.count));
        crash.clear();
        // A new race is never paused: resuming a paused circuit into the next one
        // would leave the car frozen with no key that says why.
        paused = false;
        zQ8 = 0;
        carXQ8 = 0;
        eyeQ8 = 0;
        steer = 0;
        skidAccum = 0;
    }

    /**
     * @brief One frame: the wheel, the pedals, the lap, the clock, the traffic.
     *
     * Order matters and is the same one the scene used: the wheel moves the car
     * across the road, the gearbox turns the pedals into a speed, the race banks
     * the distance the speed bought, and only then does the lap counter get a
     * chance to cross the line. Traffic closes in on the camera after the car has
     * moved, so a hit is decided against the position the frame ended in.
     */
    void step(const PadState& pad, std::int32_t dtMs, const Circuit& circuit) {
        if (dtMs <= 0) {
            return;
        }

        // A pause is not a slow frame. Nothing below this line may run while it
        // is set: no clock, no traffic, no crash timer, no pedal -- otherwise
        // pausing would be a way to lose a race slowly.
        if (paused) {
            return;
        }

        // The start lights hold everything: rivals included, so the player's
        // three seconds do not cost a place on the grid. When they go out, this
        // same frame returns and the step below runs as usual.
        if (race.countdownStep(dtMs)) {
            steer = 0;
            gears.halt();
            return;
        }

        // A crash takes the car out of the driver's hands. No steering, no
        // pedals, no distance; the clock keeps running -- the penalty was paid at
        // impact -- and the rivals keep going, which is what makes a crash a
        // place where time is lost rather than a place where the world stops.
        if (crash.active()) {
            steer = 0;
            gears.halt();
            traffic.step(dtMs, 0);
            race.advance(dtMs, 0);
            crash.step(dtMs);
            if (!crash.active()) {
                // Back on the centreline, from a standstill: the car reappears
                // where the road is, not where it crashed.
                carXQ8 = 0;
            }
            return;
        }

        steer = (pad.right ? 1 : 0) - (pad.left ? 1 : 0);
        carXQ8 += steer * kSteerQ8 * dtMs / 1000;

        // The corner pushes the car towards the outside, in proportion to the
        // speed it is carrying: at a standstill this is exactly zero, which is
        // the rule that is easy to lose and impossible to see in a test that only
        // drives straight. The product is accumulated rather than divided every
        // frame: a drift of 0.4 units a frame is real, and rounding it into an
        // integer position would erase it sixty times a second.
        const std::int32_t curve = segmentAt(circuit, zQ8 >> 8).curve;
        skidAccum += curve * gears.speedQ8() * dtMs;
        while (skidAccum >= kSkidStep) {
            carXQ8 -= 1;
            skidAccum -= kSkidStep;
        }
        while (skidAccum <= -kSkidStep) {
            carXQ8 += 1;
            skidAccum += kSkidStep;
        }

        if (carXQ8 > kVergeLimitQ8) {
            carXQ8 = kVergeLimitQ8;
        }
        if (carXQ8 < -kVergeLimitQ8) {
            carXQ8 = -kVergeLimitQ8;
        }

        // The eye follows the car rather than copying it: see `kEyeLagMs`. This is
        // the only place it moves, because this is the only place the car does.
        followEye(dtMs);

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

        // Two wheels on the grass: the verge takes speed away after the pedals
        // have had their say, so holding the throttle on the grass is a losing
        // trade rather than a shortcut.
        if (carXQ8 > kMaxLateralQ8 || carXQ8 < -kMaxLateralQ8) {
            gears.slow(kVergeDragQ8 * dtMs / 1000);
        }

        const std::int32_t travelledQ8 = gears.speedQ8() * dtMs / 1000;
        race.advance(dtMs, travelledQ8);

        const std::uint32_t lapQ8 = static_cast<std::uint32_t>(circuit.count) << 8;
        if (travelledQ8 > 0 && lapQ8 != 0) {
            zQ8 += static_cast<std::uint32_t>(travelledQ8);
            while (zQ8 >= lapQ8) {
                zQ8 -= lapQ8;
                // Nothing else happens on the line: the car keeps its speed and
                // the next lap starts from the same place.
                race.crossLine(circuit);
            }
        }

        traffic.step(dtMs, gears.speedQ8());

        // A collision is decided once, against where the frame left the car, and
        // only while there is a race to lose: crossing a rival after the clock
        // died is not a crash, it is a car parked in traffic.
        if (race.state == RaceState::Running && traffic.hit(carXQ8) >= 0) {
            crash.start();
            race.penalise(Crash::kPenaltyMs);
            gears.halt();
        }
    }

    GearBox gears;
    Race race;
    Traffic traffic;
    Crash crash;
    /**
     * @brief F6's pause: the world holds still, the clock included.
     *
     * The flag lives here, not in the scene, because a paused frame must not
     * tick the clock, the traffic or the crash timer -- and this is the one
     * place that does all three. The scene owns the edge that toggles it.
     */
    bool paused = false;
    std::uint32_t zQ8 = 0;      ///< Position along the lap, Q8 segments.
    std::int32_t carXQ8 = 0;    ///< -256 kerb, 0 centre, 256 kerb, past it to the grass.
    int steer = 0;              ///< -1, 0 or 1: which way the wheel is turned.
    std::int32_t skidAccum = 0; ///< Sub-unit remainder of the corner's push.

    /// @brief Where the camera sits across the road, -256..256 like the car.
    ///
    /// This is what the road's `Camera::xQ8` gets: not the car's position but the
    /// eye's, which lags it. The scene draws the car against the road this eye
    /// produces, so the difference between the two is exactly how far the car is
    /// from the band's middle -- which is what a driver reads as being off line.
    [[nodiscard]] std::int32_t cameraXQ8() const { return eyeQ8 >> 8; }

    /// The field is laid out from this, mixed with the circuit's length, so two
    /// races on the same circuit see the same traffic and a different circuit is
    /// a different field.
    static constexpr std::uint32_t kTrafficSeed = 0x5F3759DFu;

private:
    /**
     * @brief One frame of the eye catching up with the car.
     *
     * First order: `eye += (target - eye) * dt / (lag + dt)`, kept in Q8 units so
     * a slow approach does not round to a stop. The lag is in milliseconds and
     * the division is by `lag + dt`, which is what makes the approach the same at
     * 30 and at 120 frames a second.
     */
    void followEye(std::int32_t dtMs) {
        const std::int32_t targetQ8 = eyeTargetQ8();
        std::int32_t step = (targetQ8 - eyeQ8) * dtMs / (kEyeLagMs + dtMs);
        const std::int32_t limit = kEyeMaxRateQ8 * dtMs / 1000;
        if (step > limit) {
            step = limit;
        } else if (step < -limit) {
            step = -limit;
        }
        eyeQ8 += step;
    }

    [[nodiscard]] std::int32_t eyeTargetQ8() const {
        return road::eyeXQ8(carXQ8) * 256;
    }

    /// The eye's lateral position in Q8 units; `cameraXQ8` is its whole part.
    std::int32_t eyeQ8 = 0;
};

} // namespace f1
