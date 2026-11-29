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

#include <unity.h>

#include "game/rules/Circuit.h"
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
const Circuit& kLong = circuits::kCircuits[0];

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

void test_steering_is_a_rate_that_stops_at_the_edge(void) {
    Drive drive;
    drive.start(kLong);

    PadState right;
    right.a = true;
    right.right = true;
    // A tenth of a second of steering: some travel, but nowhere near the edge.
    for (int frame = 0; frame < 6; ++frame) {
        drive.step(right, kFrame60, kLong);
    }
    TEST_ASSERT_EQUAL_INT(1, drive.steer);
    TEST_ASSERT_TRUE(drive.carXQ8 > 0);
    TEST_ASSERT_TRUE(drive.carXQ8 < Drive::kMaxLateralQ8);

    // Held long enough, the car reaches the tarmac's edge and stays there.
    for (int frame = 0; frame < 60; ++frame) {
        drive.step(right, kFrame60, kLong);
    }
    TEST_ASSERT_EQUAL_INT(Drive::kMaxLateralQ8, drive.carXQ8);

    PadState left;
    left.a = true;
    left.left = true;
    for (int frame = 0; frame < 120; ++frame) {
        drive.step(left, kFrame60, kLong);
    }
    TEST_ASSERT_EQUAL_INT(-Drive::kMaxLateralQ8, drive.carXQ8);
    TEST_ASSERT_EQUAL_INT(-1, drive.steer);
}

void test_the_car_stays_on_the_tarmac_at_both_edges(void) {
    road::Projection projection;
    projection.build(240, 240);
    const int halfBottom = projection.halfWidth(projection.rows - 1);
    constexpr int kCarHalf = 12;

    Drive drive;
    drive.start(kLong);
    PadState right;
    right.right = true;
    for (int frame = 0; frame < 60; ++frame) {
        drive.step(right, kFrame60, kLong);
    }
    const int rightColumn =
        road::carColumn(projection.centreX, halfBottom, kCarHalf, drive.carXQ8);
    TEST_ASSERT_EQUAL_INT(projection.centreX + halfBottom - 2 * kCarHalf, rightColumn);

    PadState left;
    left.left = true;
    for (int frame = 0; frame < 120; ++frame) {
        drive.step(left, kFrame60, kLong);
    }
    const int leftColumn =
        road::carColumn(projection.centreX, halfBottom, kCarHalf, drive.carXQ8);
    TEST_ASSERT_EQUAL_INT(projection.centreX - halfBottom, leftColumn);
    TEST_ASSERT_TRUE(rightColumn > leftColumn);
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
}

} // namespace

void setUp(void) {}
void tearDown(void) {}

int main(int, char**) {
    UNITY_BEGIN();

    RUN_TEST(test_held_throttle_accelerates_and_moves_the_camera);
    RUN_TEST(test_a_pedal_is_a_level_and_not_a_frame);
    RUN_TEST(test_the_loop_does_not_depend_on_the_frame_rate);
    RUN_TEST(test_steering_is_a_rate_that_stops_at_the_edge);
    RUN_TEST(test_the_car_stays_on_the_tarmac_at_both_edges);
    RUN_TEST(test_crossing_the_line_advances_the_lap_and_refills_the_clock);
    RUN_TEST(test_a_dead_clock_stops_the_car_even_with_the_throttle_held);
    RUN_TEST(test_start_clears_the_last_race);

    return UNITY_END();
}
