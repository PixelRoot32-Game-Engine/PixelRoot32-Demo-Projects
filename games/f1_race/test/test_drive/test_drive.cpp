/*
 * The driving loop, end to end and without a window.
 *
 * A pedal read as an edge query produced one frame of thrust, the car never
 * moved, the road never scrolled and the fault was invisible to every test that
 * existed: the rules take levels, so they behaved; the wiring handed them a
 * single frame of `true`, and only a hand on the keyboard could see it.
 *
 * `Drive::step` is that wiring's other half, so these cases run the loop the
 * scene runs -- pad, gearbox, lap, camera -- one frame at a time. What they pin:
 *
 *   - a held pedal is a second of thrust, not a frame of it;
 *   - the loop is dt-driven, so 60 fps and 120 fps agree;
 *   - steering is a rate that stops at the tarmac's edge, and the car's column
 *     still lands inside the road;
 *   - the line, the lap counter and the clock agree about when a lap ends;
 *   - a dead clock stops the car even with the throttle held.
 */
#include <cstdint>
#include <cstdio>
#include <string>

#include <unity.h>

#include "game/rules/Circuit.h"
#include "game/rules/Controls.h"
#include "game/rules/Drive.h"
#include "game/rules/RoadMath.h"
#include "generated/circuits.h"

namespace {

using namespace f1;

/// One frame at the two rates the demo actually runs at: 60 Hz on the panels,
/// 120 Hz in the native window.
constexpr std::int32_t kFrame60 = 16;
constexpr std::int32_t kFrame120 = 8;

/// The demo's own circuit: 512 segments is long enough that a second of throttle
/// cannot wrap it, so the lap tests are about laps and not about arithmetic.
///
/// Its traffic is switched off here. These cases are about the wheel, the pedals
/// and the clock; a rival in the way would turn them into traffic tests that fail
/// when the seed changes. F4's own cases below put the cars back.
Circuit kLong{circuits::kCircuits[0].segments, circuits::kCircuits[0].count,
              circuits::kCircuits[0].lapTime, 0};

/// The same road with its rivals on it: three cars, ready to be placed.
Circuit kBusy{circuits::kCircuits[0].segments, circuits::kCircuits[0].count,
              circuits::kCircuits[0].lapTime, 3};

/// Sixteen segments: a lap short enough to cross on purpose.
Segment gShortSegments[16] = {};
Circuit gShort{gShortSegments, 16, 30, 0};

void test_held_throttle_accelerates_and_moves_the_camera(void) {
    Drive drive;
    drive.start(kLong);

    PadState pad;
    pad.a = true;
    for (int frame = 0; frame < 60; ++frame) {
        drive.step(pad, kFrame60, kLong);
    }

    TEST_ASSERT_TRUE(drive.gears.kmh() > 50);
    TEST_ASSERT_TRUE(drive.zQ8 > 0);
    TEST_ASSERT_TRUE(drive.race.score() > 0);
    TEST_ASSERT_TRUE(drive.race.timeLeftMs < 41000);
}

void test_a_pedal_is_a_level_and_not_a_frame(void) {
    // One frame of throttle is one frame of thrust...
    Drive tapped;
    tapped.start(kLong);
    PadState pad;
    pad.a = true;
    tapped.step(pad, kFrame60, kLong);
    TEST_ASSERT_TRUE(tapped.gears.speedQ8() < 64);

    // ...and a second of it is a second of thrust. A loop that treated the pad
    // as edges would give the same answer for both, which is the bug this case
    // exists to catch.
    Drive held;
    held.start(kLong);
    for (int frame = 0; frame < 60; ++frame) {
        held.step(pad, kFrame60, kLong);
    }
    TEST_ASSERT_TRUE(held.gears.speedQ8() > 1000);
    TEST_ASSERT_TRUE(held.zQ8 > 400);
}

void test_the_loop_does_not_depend_on_the_frame_rate(void) {
    Drive sixty;
    Drive hundredTwenty;
    sixty.start(kLong);
    hundredTwenty.start(kLong);

    PadState pad;
    pad.a = true;
    for (int frame = 0; frame < 60; ++frame) {
        sixty.step(pad, kFrame60, kLong);
    }
    for (int frame = 0; frame < 120; ++frame) {
        hundredTwenty.step(pad, kFrame120, kLong);
    }

    TEST_ASSERT_INT_WITHIN(64, sixty.gears.speedQ8(), hundredTwenty.gears.speedQ8());
    TEST_ASSERT_INT_WITHIN(64, static_cast<int>(sixty.zQ8),
                           static_cast<int>(hundredTwenty.zQ8));
}

void test_the_wheel_crosses_the_kerb_and_stops_on_the_grass(void) {
    Drive drive;
    drive.start(kLong);

    PadState right;
    right.right = true;
    // A tenth of a second of steering: some travel, but nowhere near the edge.
    for (int frame = 0; frame < 6; ++frame) {
        drive.step(right, kFrame60, kLong);
    }
    TEST_ASSERT_EQUAL_INT(1, drive.steer);
    TEST_ASSERT_TRUE(drive.carXQ8 > 0);
    TEST_ASSERT_TRUE(drive.carXQ8 < Drive::kMaxLateralQ8);

    // The wheel moves the car 10 units a frame, so the kerb at 256 is crossed
    // between the 25th frame and the 26th.
    for (int frame = 6; frame < 25; ++frame) {
        drive.step(right, kFrame60, kLong);
    }
    TEST_ASSERT_TRUE(drive.carXQ8 <= Drive::kMaxLateralQ8);
    drive.step(right, kFrame60, kLong);
    TEST_ASSERT_TRUE(drive.carXQ8 > Drive::kMaxLateralQ8);

    // Held past the kerb, the car stops where the verge stops it, not at the
    // tarmac's edge: that is the room a mistake gets.
    for (int frame = 0; frame < 60; ++frame) {
        drive.step(right, kFrame60, kLong);
    }
    TEST_ASSERT_EQUAL_INT(Drive::kVergeLimitQ8, drive.carXQ8);

    PadState left;
    left.left = true;
    for (int frame = 0; frame < 120; ++frame) {
        drive.step(left, kFrame60, kLong);
    }
    TEST_ASSERT_EQUAL_INT(-Drive::kVergeLimitQ8, drive.carXQ8);
    TEST_ASSERT_EQUAL_INT(-1, drive.steer);
}

void test_the_car_can_put_a_wheel_on_the_grass(void) {
    road::Projection projection;
    projection.build(240, 240);
    const int halfBottom = projection.halfWidth(projection.rows - 1);
    constexpr int kCarHalf = 12;

    const int atKerb =
        road::carColumn(projection.centreX, halfBottom, kCarHalf, Drive::kMaxLateralQ8);
    const int onGrass =
        road::carColumn(projection.centreX, halfBottom, kCarHalf, Drive::kVergeLimitQ8);

    // At the kerb the car's outer edge is exactly the tarmac's edge...
    TEST_ASSERT_EQUAL_INT(projection.centreX + halfBottom - 2 * kCarHalf, atKerb);
    // ...and past it the outer half of the car is over the grass, still inside
    // the frame, which is what makes the verge readable.
    TEST_ASSERT_TRUE(onGrass > atKerb);
    TEST_ASSERT_TRUE(onGrass + 2 * kCarHalf > projection.centreX + halfBottom);
    TEST_ASSERT_TRUE(onGrass + 2 * kCarHalf < 2 * projection.centreX);
}

void test_crossing_the_line_advances_the_lap_and_refills_the_clock(void) {
    Drive drive;
    drive.start(gShort);

    PadState pad;
    pad.a = true;
    for (int frame = 0; frame < 20; ++frame) {
        drive.step(pad, kFrame60, gShort);
    }
    TEST_ASSERT_EQUAL_INT(1, drive.race.lap);

    // Park the car a hair short of the line with a nearly empty clock: one more
    // frame has to take the wrap, count the lap and refill the clock.
    const std::uint32_t lapQ8 = static_cast<std::uint32_t>(gShort.count) << 8;
    drive.zQ8 = lapQ8 - 1;
    drive.race.timeLeftMs = 5000;
    drive.step(pad, kFrame60, gShort);

    TEST_ASSERT_EQUAL_INT(2, drive.race.lap);
    TEST_ASSERT_EQUAL_INT(30000, drive.race.timeLeftMs);
    TEST_ASSERT_TRUE(drive.zQ8 < lapQ8);
}

void test_a_dead_clock_stops_the_car_even_with_the_throttle_held(void) {
    Drive drive;
    drive.start(kLong);

    PadState pad;
    pad.a = true;
    for (int frame = 0; frame < 60; ++frame) {
        drive.step(pad, kFrame60, kLong);
    }
    TEST_ASSERT_TRUE(drive.gears.speedQ8() > 0);

    drive.race.timeLeftMs = 1;
    drive.step(pad, kFrame60, kLong);
    TEST_ASSERT_TRUE(drive.race.state == RaceState::TimedOut);

    // The frame that killed the clock still carried the car -- the clock is
    // consumed after the car has moved -- and the next frame takes the pedals
    // away and leaves the car where it is.
    const std::uint32_t stoppedZ = drive.zQ8;
    drive.step(pad, kFrame60, kLong);
    TEST_ASSERT_EQUAL_INT(0, drive.gears.speedQ8());

    for (int frame = 0; frame < 120; ++frame) {
        drive.step(pad, kFrame60, kLong);
    }
    TEST_ASSERT_EQUAL_INT(0, drive.gears.speedQ8());
    TEST_ASSERT_EQUAL_INT(stoppedZ, drive.zQ8);
}

void test_a_pause_freezes_the_clock_the_car_and_the_traffic(void) {
    Drive drive;
    drive.start(kBusy);

    PadState pad;
    pad.a = true;
    for (int frame = 0; frame < 30; ++frame) {
        drive.step(pad, kFrame60, kBusy);
    }

    const std::uint32_t movingZ = drive.zQ8;
    const int movingKmh = drive.gears.kmh();
    const std::int32_t movingClock = drive.race.timeLeftMs;
    const std::uint32_t moveScore = drive.race.score();
    TEST_ASSERT_TRUE(movingClock < 41000);

    // A pause is not a slow frame: five seconds of held throttle with the clock
    // stopped must leave the world exactly where it was, or pausing would be a
    // way to lose a race slowly.
    drive.paused = true;
    for (int frame = 0; frame < 300; ++frame) {
        drive.step(pad, kFrame60, kBusy);
    }
    TEST_ASSERT_EQUAL_UINT32(movingZ, drive.zQ8);
    TEST_ASSERT_EQUAL_INT(movingKmh, drive.gears.kmh());
    TEST_ASSERT_EQUAL_INT32(movingClock, drive.race.timeLeftMs);
    TEST_ASSERT_EQUAL_UINT32(moveScore, drive.race.score());

    // Resuming picks the race up where it was, with the pedal still held.
    drive.paused = false;
    for (int frame = 0; frame < 30; ++frame) {
        drive.step(pad, kFrame60, kBusy);
    }
    TEST_ASSERT_TRUE(drive.zQ8 > movingZ);
    TEST_ASSERT_TRUE(drive.race.timeLeftMs < movingClock);

    // A new race is never born paused: the key that would resume it is the one
    // the player just pressed to start it.
    drive.paused = true;
    drive.start(kBusy);
    TEST_ASSERT_FALSE(drive.paused);
}

void test_start_clears_the_last_race(void) {
    Drive drive;
    drive.start(kLong);

    PadState pad;
    pad.a = true;
    pad.right = true;
    for (int frame = 0; frame < 60; ++frame) {
        drive.step(pad, kFrame60, kLong);
    }

    drive.start(kLong);
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(drive.zQ8));
    TEST_ASSERT_EQUAL_INT(0, drive.carXQ8);
    TEST_ASSERT_EQUAL_INT(0, drive.gears.speedQ8());
    TEST_ASSERT_EQUAL_INT(41000, drive.race.timeLeftMs);
    TEST_ASSERT_TRUE(drive.race.state == RaceState::Running);
    // A new race is not still inside the last crash either.
    TEST_ASSERT_FALSE(drive.crash.active());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(kLong.traffic), drive.traffic.count());
}

// --- The corner, the verge and the traffic -----------------------------------

void test_a_corner_pushes_the_car_outwards_at_speed(void) {
    // One circuit that turns one way only, all the way round.
    Segment turn[8] = {};
    for (int i = 0; i < 8; ++i) {
        turn[i] = Segment{43, 0};
    }
    Circuit corner{turn, 8, 60, 0};

    // Standing still in a corner is standing still: the drift is speed times
    // curvature, and half of that product is zero.
    Drive still;
    still.start(corner);
    still.step(PadState{}, kFrame60, corner);
    TEST_ASSERT_EQUAL_INT(0, still.carXQ8);

    // At speed the right-hander throws the car towards the outside, which is the
    // left kerb. The wheel pulls 10 units a frame the other way at its most, so
    // this is a drift the driver can hold against -- but not ignore.
    Drive fast;
    fast.start(corner);
    PadState pedal;
    pedal.a = true;
    for (int frame = 0; frame < 90; ++frame) {
        fast.step(pedal, kFrame60, corner);
    }
    TEST_ASSERT_TRUE(fast.gears.speedQ8() > (8 << 8));
    TEST_ASSERT_TRUE(fast.carXQ8 < -8);
}

void test_the_eye_glides_so_the_band_does_not_vibrate(void) {
    // The wheel is digital. At 30 fps one held frame moves the car 21 units, and
    // an eye that copied it would shift the band's bottom edge seven pixels on
    // every tap: a curve read as a vibration. The eye follows with a lag, so one
    // frame of wheel moves it a pixel or two and the sweep happens over the
    // quarter-second the player actually holds the key.
    Drive drive;
    drive.start(kLong);
    PadState pad;
    pad.right = true;

    drive.step(pad, 33, kLong);
    TEST_ASSERT_TRUE(drive.carXQ8 >= 20);
    const int target = drive.carXQ8 * road::kEyeFollowPercent / 100;
    const int moved = drive.cameraXQ8();
    TEST_ASSERT_TRUE(moved >= 0);
    TEST_ASSERT_TRUE(moved < target / 2);

    // It never moves the band faster than the original does: the eye is capped
    // at the rate at which the ROM's road walks one pixel per frame at 60 Hz, so
    // a two-pixel dash is never asked to skip six pixels in one frame.
    int previous = drive.cameraXQ8();
    int fastest = 0;
    for (int frame = 0; frame < 90; ++frame) {
        drive.step(pad, 33, kLong);
        const int delta = drive.cameraXQ8() - previous;
        const int size = delta < 0 ? -delta : delta;
        if (size > fastest) {
            fastest = size;
        }
        previous = drive.cameraXQ8();
    }
    // 154 units a second at 33 ms is five units a frame; one of slack for the
    // integer division.
    TEST_ASSERT_TRUE(fastest <= 6);

    // Held for three seconds it has caught up: the sweep is intact, only its
    // speed is the original's.
    const int settled = drive.carXQ8 * road::kEyeFollowPercent / 100;
    const int error = drive.cameraXQ8() - settled;
    TEST_ASSERT_TRUE(error <= 4 && error >= -4);

    // Thirty frames of 33 ms and sixty of 16-plus-17 are the same second: the
    // lag is in time, not in frames.
    Drive half;
    half.start(kLong);
    Drive whole;
    whole.start(kLong);
    for (int frame = 0; frame < 30; ++frame) {
        half.step(pad, 16, kLong);
        half.step(pad, 17, kLong);
        whole.step(pad, 33, kLong);
    }
    const int a = half.cameraXQ8();
    const int b = whole.cameraXQ8();
    const int apart = a > b ? a - b : b - a;
    TEST_ASSERT_TRUE(apart <= 2);

    // A new race starts with the eye on the centreline, not wherever the last
    // one left it.
    drive.start(kLong);
    TEST_ASSERT_EQUAL_INT(0, drive.cameraXQ8());
}

void test_the_grass_takes_speed_away(void) {
    Segment straight[8] = {};
    Circuit road{straight, 8, 60, 0};

    Drive onTarmac;
    Drive onGrass;
    onTarmac.start(road);
    onGrass.start(road);

    PadState pedal;
    pedal.a = true;
    PadState offTheRoad = pedal;
    offTheRoad.right = true;

    for (int frame = 0; frame < 60; ++frame) {
        onTarmac.step(pedal, kFrame60, road);
        onGrass.step(offTheRoad, kFrame60, road);
    }

    TEST_ASSERT_EQUAL_INT(Drive::kVergeLimitQ8, onGrass.carXQ8);
    // Same pedal, same second: the car that left the road is slower, and that is
    // the whole rule. Leaving the tarmac is a mistake, not a shortcut.
    TEST_ASSERT_TRUE(onGrass.gears.speedQ8() < onTarmac.gears.speedQ8());
}

/// Drive with a single rival placed in the car's own lane, a bumper ahead, and
/// nothing else on the road: the setup every crash case needs.
void forceAHit(Drive& drive, const Circuit& circuit) {
    drive.traffic.start(1, 0xC0FFEEu);
    drive.traffic.mutableRival(0).aheadQ8 = 0;
    drive.traffic.mutableRival(0).xQ8 = drive.carXQ8;
    // It drives on while the player is stopped, or the car would be hit again
    // the instant the stall ends.
    drive.traffic.mutableRival(0).speedQ8 = Traffic::kSlowestQ8;
    drive.traffic.mutableRival(0).palette = 1;
    (void)circuit;
}

void test_a_collision_stops_the_car_and_costs_time(void) {
    Drive drive;
    drive.start(kBusy);
    drive.traffic.start(1, 0xABCu);
    drive.traffic.mutableRival(0).aheadQ8 = 400 << 8;   // parked past the horizon

    PadState pedal;
    pedal.a = true;
    for (int frame = 0; frame < 40; ++frame) {
        drive.step(pedal, kFrame60, kBusy);
    }
    TEST_ASSERT_TRUE(drive.gears.speedQ8() > 0);
    TEST_ASSERT_FALSE(drive.crash.active());

    forceAHit(drive, kBusy);
    const std::int32_t clockBefore = drive.race.timeLeftMs;
    drive.step(pedal, kFrame60, kBusy);

    TEST_ASSERT_TRUE(drive.crash.state() == CrashState::Blast);
    TEST_ASSERT_EQUAL_INT(0, drive.gears.speedQ8());
    // The frame's own tick plus the penalty: the clock pays for the mistake.
    TEST_ASSERT_EQUAL_INT(clockBefore - kFrame60 - Crash::kPenaltyMs, drive.race.timeLeftMs);
}

void test_the_car_is_stopped_during_the_stall_and_comes_back_centred(void) {
    Drive drive;
    drive.start(kBusy);
    drive.traffic.start(1, 0xABCu);
    drive.traffic.mutableRival(0).aheadQ8 = 400 << 8;

    PadState pedal;
    pedal.a = true;
    pedal.right = true;
    for (int frame = 0; frame < 40; ++frame) {
        drive.step(pedal, kFrame60, kBusy);
    }

    forceAHit(drive, kBusy);
    drive.step(pedal, kFrame60, kBusy);
    TEST_ASSERT_TRUE(drive.crash.active());

    // Out of the driver's hands: the throttle does nothing and the car does not
    // creep along a frozen lap.
    const std::uint32_t stoppedAt = drive.zQ8;
    for (int frame = 0; frame < 40; ++frame) {
        drive.step(pedal, kFrame60, kBusy);
    }
    TEST_ASSERT_TRUE(drive.crash.active());
    TEST_ASSERT_EQUAL_UINT32(stoppedAt, drive.zQ8);
    TEST_ASSERT_EQUAL_INT(0, drive.gears.speedQ8());

    // When the stall ends the car is on the centreline, from a standstill --
    // with the pads released, or the wheel would take it off the line again.
    const PadState released;
    for (int frame = 0; frame < 100; ++frame) {
        drive.step(released, kFrame60, kBusy);
    }
    TEST_ASSERT_FALSE(drive.crash.active());
    TEST_ASSERT_EQUAL_INT(0, drive.carXQ8);
    TEST_ASSERT_EQUAL_INT(0, drive.gears.speedQ8());
}

void test_the_blast_shows_its_frames_and_then_the_stall_holds(void) {
    Crash crash;
    crash.start();
    TEST_ASSERT_EQUAL_INT(0, crash.frame());
    crash.step(Crash::kBlastMs / Crash::kBlastFrames);
    TEST_ASSERT_EQUAL_INT(1, crash.frame());
    crash.step(Crash::kBlastMs / Crash::kBlastFrames);
    TEST_ASSERT_EQUAL_INT(2, crash.frame());
    crash.step(Crash::kBlastMs / Crash::kBlastFrames);
    TEST_ASSERT_TRUE(crash.state() == CrashState::Stalled);
    TEST_ASSERT_TRUE(crash.active());
}

// --- The pad seam ------------------------------------------------------------

void test_read_pad_maps_each_control_to_its_button(void) {
    bool down[8] = {};
    down[controls::kA] = true;
    down[controls::kLeft] = true;

    const PadState pad = controls::readPad([&down](std::uint8_t button) {
        return button < 8 && down[button];
    });

    TEST_ASSERT_TRUE(pad.a);
    TEST_ASSERT_TRUE(pad.left);
    TEST_ASSERT_FALSE(pad.b);
    TEST_ASSERT_FALSE(pad.up);
    TEST_ASSERT_FALSE(pad.right);

    // Every driving button is asked for exactly once: a control moved to the
    // wrong index cannot pass this without also breaking the read above.
    int asked[8] = {};
    (void)controls::readPad([&asked](std::uint8_t button) {
        if (button < 8) {
            ++asked[button];
        }
        return false;
    });
    const std::uint8_t expected[] = {controls::kUp,    controls::kDown, controls::kLeft,
                                     controls::kRight, controls::kA,    controls::kB};
    for (std::uint8_t button : expected) {
        TEST_ASSERT_EQUAL_INT(1, asked[button]);
    }
}

/// @brief The scene's source, or false if the runner is not where we think.
bool readSceneSource(std::string& out) {
    const char* candidates[] = {
        "src/game/scenes/RaceScene.cpp",
        "../src/game/scenes/RaceScene.cpp",
        "../../src/game/scenes/RaceScene.cpp",
    };
    for (const char* path : candidates) {
        std::FILE* file = std::fopen(path, "rb");
        if (file == nullptr) {
            continue;
        }
        char chunk[4096];
        std::size_t read = 0;
        while ((read = std::fread(chunk, 1, sizeof(chunk), file)) > 0) {
            out.append(chunk, read);
        }
        std::fclose(file);
        return true;
    }
    return false;
}

void test_the_scene_reads_held_controls_as_held(void) {
    // The guard for the seam itself. The loop below `readPad` is tested; what
    // this case protects is the one line that decides *how* a button is read,
    // because the engine's two queries take the same arguments and return the
    // same type, so no type system can tell them apart. Reading a control with
    // the edge query is exactly the bug that made the car sit at 0 km/h.
    std::string source;
    TEST_ASSERT_TRUE_MESSAGE(readSceneSource(source),
                             "could not read src/game/scenes/RaceScene.cpp: the guard needs the project root as the working directory");

    int heldQueries = 0;
    int edgeQueries = 0;
    std::size_t start = 0;
    while (start < source.size()) {
        std::size_t end = source.find('\n', start);
        if (end == std::string::npos) {
            end = source.size();
        }
        std::string line = source.substr(start, end - start);
        // Comments explain the bug; they are not the bug.
        const std::size_t comment = line.find("//");
        if (comment != std::string::npos) {
            line.erase(comment);
        }

        if (line.find("isButtonDown") != std::string::npos) {
            ++heldQueries;
        }
        if (line.find("isButtonPressed") != std::string::npos) {
            ++edgeQueries;
            TEST_ASSERT_TRUE_MESSAGE(
                line.find("kStart") != std::string::npos || line.find("kSelect") != std::string::npos,
                "a driving control is read with isButtonPressed, which is one frame of thrust, not a held state");
        }
        start = end + 1;
    }

    // One held query, feeding all six controls through `controls::readPad`.
    TEST_ASSERT_EQUAL_MESSAGE(1, heldQueries, "the pad must be read in exactly one place");
    // Start and Select are toggles, and toggles are edges.
    TEST_ASSERT_EQUAL_INT(2, edgeQueries);
}

void test_the_scene_logs_through_the_engine_and_not_printf(void) {
    // The engine has one output path (`pixelroot32::core::logging`), and the
    // demo's profile used to bypass it with printf. Bypassing it is invisible
    // until somebody builds an environment that silences the engine and the
    // measurement tool goes quiet for a reason nobody can find. `snprintf` is a
    // formatter, not a logger, so it does not count.
    std::string source;
    TEST_ASSERT_TRUE_MESSAGE(readSceneSource(source),
                             "could not read src/game/scenes/RaceScene.cpp: the guard needs the project root as the working directory");

    int directPrints = 0;
    std::size_t start = 0;
    while (start < source.size()) {
        std::size_t end = source.find('\n', start);
        if (end == std::string::npos) {
            end = source.size();
        }
        std::string line = source.substr(start, end - start);
        const std::size_t comment = line.find("//");
        if (comment != std::string::npos) {
            line.erase(comment);
        }
        std::size_t at = line.find("printf(");
        while (at != std::string::npos) {
            const bool formatted = at >= 2 && line.compare(at - 2, 2, "sn") == 0;
            if (!formatted) {
                ++directPrints;
            }
            at = line.find("printf(", at + 1);
        }
        start = end + 1;
    }

    TEST_ASSERT_EQUAL_MESSAGE(0, directPrints,
                              "the demo writes its logs through pixelroot32::core::logging, not printf");
}

} // namespace

void setUp(void) {}
void tearDown(void) {}

int main(int, char**) {
    UNITY_BEGIN();

    RUN_TEST(test_held_throttle_accelerates_and_moves_the_camera);
    RUN_TEST(test_a_pedal_is_a_level_and_not_a_frame);
    RUN_TEST(test_the_loop_does_not_depend_on_the_frame_rate);
    RUN_TEST(test_the_wheel_crosses_the_kerb_and_stops_on_the_grass);
    RUN_TEST(test_the_car_can_put_a_wheel_on_the_grass);
    RUN_TEST(test_the_eye_glides_so_the_band_does_not_vibrate);
    RUN_TEST(test_a_corner_pushes_the_car_outwards_at_speed);
    RUN_TEST(test_the_grass_takes_speed_away);
    RUN_TEST(test_a_collision_stops_the_car_and_costs_time);
    RUN_TEST(test_the_car_is_stopped_during_the_stall_and_comes_back_centred);
    RUN_TEST(test_the_blast_shows_its_frames_and_then_the_stall_holds);
    RUN_TEST(test_crossing_the_line_advances_the_lap_and_refills_the_clock);
    RUN_TEST(test_a_dead_clock_stops_the_car_even_with_the_throttle_held);
    RUN_TEST(test_a_pause_freezes_the_clock_the_car_and_the_traffic);
    RUN_TEST(test_start_clears_the_last_race);
    RUN_TEST(test_read_pad_maps_each_control_to_its_button);
    RUN_TEST(test_the_scene_reads_held_controls_as_held);
    RUN_TEST(test_the_scene_logs_through_the_engine_and_not_printf);

    return UNITY_END();
}
