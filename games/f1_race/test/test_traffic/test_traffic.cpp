/*
 * Traffic and the crash, without a road and without a screen.
 *
 * Both are rules that only exist on a panel: a rival's position, whether it is in
 * the way, how long the car is out of the driver's hands. All of it is integers
 * on a fixed array, so all of it runs here in microseconds -- and the cases are
 * the ones that make the difference between a road with cars and a road with
 * shapes that pass through each other.
 *
 * What they pin:
 *
 *   - the field is exactly as big as the circuit says, spaced by construction,
 *     and inside the tarmac;
 *   - a gap closes at the difference of speeds, which is why LOW cannot catch a
 *     fast rival;
 *   - a passed rival is recycled ahead of the camera, clear of every other car;
 *   - nobody drives through anybody: two cars in one lane keep a bumper;
 *   - a hit needs both a length and a width, and the same field twice from the
 *     same seed is the same race;
 *   - the crash is a blast with three frames, then a stall, then the driver.
 */
#include <cstdint>

#include <unity.h>

#include "game/rules/Circuit.h"
#include "game/rules/Crash.h"
#include "game/rules/Gears.h"
#include "game/rules/Race.h"
#include "game/rules/Traffic.h"

namespace {

using namespace f1;

constexpr std::int32_t kFrame = 16;

std::int32_t distance(std::int32_t value) { return value < 0 ? -value : value; }

/// Four segments of nothing: the race rules never look at curvature.
Segment gSegments[4] = {};
Circuit gCircuit{gSegments, 4, 30, 0};

} // namespace

void setUp(void) {}
void tearDown(void) {}

// --- The field ---------------------------------------------------------------

void test_the_field_is_a_fixed_array_of_the_circuit_s_size(void) {
    Traffic field;

    field.start(3, Traffic::kSeed);
    TEST_ASSERT_EQUAL_INT(3, field.count());

    // The array is the ceiling, whatever the data says.
    field.start(250, Traffic::kSeed);
    TEST_ASSERT_EQUAL_INT(Traffic::kMax, field.count());

    field.start(0, Traffic::kSeed);
    TEST_ASSERT_EQUAL_INT(0, field.count());
    TEST_ASSERT_EQUAL_INT(-1, field.hit(0));   // an empty road cannot be hit
}

void test_the_opening_field_is_spaced_and_on_the_tarmac(void) {
    Traffic field;
    field.start(Traffic::kMax, 0x51EDu);

    for (int i = 0; i < field.count(); ++i) {
        const Rival& rival = field.rival(i);
        TEST_ASSERT_TRUE(rival.aheadQ8 >= Traffic::kSpawnMinQ8);
        // On the tarmac: the kerb is at 256 in the same units the car uses.
        TEST_ASSERT_TRUE(distance(rival.xQ8) <= 256);
        TEST_ASSERT_TRUE(rival.palette < Traffic::kPalettes);
        TEST_ASSERT_TRUE(rival.speedQ8 >= Traffic::kSlowestQ8);
        TEST_ASSERT_TRUE(rival.speedQ8 <= Traffic::kFastestQ8);

        for (int j = i + 1; j < field.count(); ++j) {
            TEST_ASSERT_TRUE(distance(field.rival(j).aheadQ8 - rival.aheadQ8) >=
                             Traffic::kMinGapQ8);
        }
    }
}

void test_the_gap_closes_on_a_faster_car_and_opens_on_a_slower_one(void) {
    Traffic reference;
    reference.start(1, 0x1234u);
    const Rival opening = reference.rival(0);

    // One second at five segments per second faster than the rival: the gap has
    // to shrink by five segments, not by a pixel.
    Traffic closing;
    closing.start(1, 0x1234u);
    closing.step(1000, opening.speedQ8 + (5 << 8));
    TEST_ASSERT_TRUE(closing.rival(0).aheadQ8 < opening.aheadQ8 - (4 << 8));

    // And a car five segments a second slower lets it walk away, which is why
    // LOW cannot chase down the fastest rival.
    Traffic falling;
    falling.start(1, 0x1234u);
    falling.step(1000, opening.speedQ8 - (5 << 8));
    TEST_ASSERT_TRUE(falling.rival(0).aheadQ8 > opening.aheadQ8 + (4 << 8));
}

void test_a_passed_rival_is_recycled_ahead_of_the_camera(void) {
    Traffic field;
    field.start(2, 0x7777u);

    // Well behind the camera, and the frame that sees it also lets the rival
    // walk forward a little, so it has to be behind by more than a frame.
    field.mutableRival(0).aheadQ8 = Traffic::kPassedQ8 - (4 << 8);
    field.step(kFrame, 0);

    const Rival& recycled = field.rival(0);
    TEST_ASSERT_TRUE(recycled.aheadQ8 >= Traffic::kSpawnMinQ8);

    // And it was not dropped on top of the car that is already there.
    const Rival& other = field.rival(1);
    if (distance(other.xQ8 - recycled.xQ8) < Traffic::kLaneStepQ8) {
        TEST_ASSERT_TRUE(distance(other.aheadQ8 - recycled.aheadQ8) >= Traffic::kMinGapQ8);
    }
}

void test_no_car_drives_through_another_in_its_lane(void) {
    // Two cars in one lane, a bumper apart, and nothing else moving.
    Traffic field;
    field.start(2, 0x2468u);
    field.mutableRival(0).xQ8 = 0;
    field.mutableRival(0).aheadQ8 = 20 << 8;
    field.mutableRival(1).xQ8 = 0;
    field.mutableRival(1).aheadQ8 = (20 << 8) + kFrame;

    field.step(kFrame, 0);

    TEST_ASSERT_TRUE(distance(field.rival(1).aheadQ8 - field.rival(0).aheadQ8) >=
                     Traffic::kMinGapQ8);
}

void test_the_field_stays_apart_flat_out_for_a_minute(void) {
    // Sixty seconds at HI's ceiling: every rival gets passed many times over, so
    // this runs the recycler and the bumper rule thousands of times.
    Traffic field;
    field.start(Traffic::kMax, 0xBEEFu);

    for (int frame = 0; frame < 3600; ++frame) {
        field.step(kFrame, GearBox::kHighTopQ8);
        for (int i = 0; i < field.count(); ++i) {
            for (int j = i + 1; j < field.count(); ++j) {
                if (distance(field.rival(i).xQ8 - field.rival(j).xQ8) >= Traffic::kLaneStepQ8) {
                    continue;   // different lanes: side by side is legal
                }
                TEST_ASSERT_TRUE(distance(field.rival(i).aheadQ8 - field.rival(j).aheadQ8) >=
                                 Traffic::kMinGapQ8);
            }
        }
    }
}

void test_the_same_seed_is_the_same_race(void) {
    Traffic first;
    Traffic second;
    Traffic other;
    first.start(4, 0xDEADBEEFu);
    second.start(4, 0xDEADBEEFu);
    other.start(4, 0xBEEF1234u);

    bool differs = false;
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_EQUAL_INT32(first.rival(i).aheadQ8, second.rival(i).aheadQ8);
        TEST_ASSERT_EQUAL_INT32(first.rival(i).xQ8, second.rival(i).xQ8);
        TEST_ASSERT_EQUAL_INT32(first.rival(i).speedQ8, second.rival(i).speedQ8);
        TEST_ASSERT_EQUAL_UINT8(first.rival(i).palette, second.rival(i).palette);

        if (first.rival(i).xQ8 != other.rival(i).xQ8 ||
            first.rival(i).speedQ8 != other.rival(i).speedQ8) {
            differs = true;
        }
    }
    TEST_ASSERT_TRUE_MESSAGE(differs, "another seed has to lay out another field");
}

void test_a_full_field_shows_the_three_rival_colours(void) {
    Traffic field;
    field.start(Traffic::kMax, 0x1F123BB5u);

    bool seen[Traffic::kPalettes] = {};
    for (int i = 0; i < field.count(); ++i) {
        seen[field.rival(i).palette] = true;
    }
    for (int palette = 0; palette < Traffic::kPalettes; ++palette) {
        TEST_ASSERT_TRUE_MESSAGE(seen[palette], "a full field should use every rival colour");
    }
}

// --- The hit -----------------------------------------------------------------

void test_a_rival_across_the_road_is_not_a_collision(void) {
    Traffic field;
    field.start(1, 0x99u);

    field.mutableRival(0).aheadQ8 = 0;
    field.mutableRival(0).xQ8 = 200;

    TEST_ASSERT_EQUAL_INT(-1, field.hit(0));      // level, but on the far side
    TEST_ASSERT_EQUAL_INT(0, field.hit(200));     // in its own lane
}

void test_a_hit_needs_a_length_and_a_width(void) {
    Traffic field;
    field.start(1, 0x99u);
    Rival& rival = field.mutableRival(0);

    rival.xQ8 = 0;
    rival.aheadQ8 = Traffic::kCarHalfLengthQ8;
    TEST_ASSERT_EQUAL_INT(0, field.hit(0));                                  // touching
    rival.aheadQ8 = Traffic::kCarHalfLengthQ8 + 1;
    TEST_ASSERT_EQUAL_INT(-1, field.hit(0));                                 // a unit clear

    rival.aheadQ8 = 0;
    rival.xQ8 = Traffic::kCarHalfLateralQ8;
    TEST_ASSERT_EQUAL_INT(0, field.hit(0));                                  // overlapping
    rival.xQ8 = Traffic::kCarHalfLateralQ8 + 1;
    TEST_ASSERT_EQUAL_INT(-1, field.hit(0));                                 // beside it
}

// --- The crash ---------------------------------------------------------------

void test_the_crash_is_a_blast_then_a_stall_then_the_driver_s(void) {
    Crash crash;
    TEST_ASSERT_TRUE(crash.state() == CrashState::Driving);
    TEST_ASSERT_FALSE(crash.active());

    crash.start();
    TEST_ASSERT_TRUE(crash.state() == CrashState::Blast);
    TEST_ASSERT_EQUAL_INT(0, crash.frame());

    crash.step(Crash::kBlastMs / Crash::kBlastFrames);
    TEST_ASSERT_EQUAL_INT(1, crash.frame());
    crash.step(Crash::kBlastMs / Crash::kBlastFrames);
    TEST_ASSERT_EQUAL_INT(2, crash.frame());

    crash.step(Crash::kBlastMs / Crash::kBlastFrames);
    TEST_ASSERT_TRUE(crash.state() == CrashState::Stalled);
    TEST_ASSERT_EQUAL_INT(0, crash.frame());          // nothing to draw
    TEST_ASSERT_TRUE(crash.active());

    crash.step(Crash::kStallMs);
    TEST_ASSERT_TRUE(crash.state() == CrashState::Driving);
    TEST_ASSERT_FALSE(crash.active());
}

void test_the_penalty_takes_time_and_a_clock_that_dies_ends_the_race(void) {
    Race race;
    race.start(gCircuit);
    TEST_ASSERT_EQUAL_INT(30000, race.timeLeftMs);

    race.penalise(Crash::kPenaltyMs);
    TEST_ASSERT_EQUAL_INT(27000, race.timeLeftMs);
    TEST_ASSERT_TRUE(race.state == RaceState::Running);

    // The same penalty on a nearly empty clock ends the race, the same way a
    // clock that simply ran out does.
    race.timeLeftMs = 1000;
    race.penalise(Crash::kPenaltyMs);
    TEST_ASSERT_EQUAL_INT(0, race.timeLeftMs);
    TEST_ASSERT_TRUE(race.state == RaceState::TimedOut);

    // A race that is over cannot be penalised into a different one.
    race.state = RaceState::Finished;
    race.timeLeftMs = 5000;
    race.penalise(1000);
    TEST_ASSERT_EQUAL_INT(5000, race.timeLeftMs);
    TEST_ASSERT_TRUE(race.state == RaceState::Finished);
}

void test_outside_the_pedals_the_gearbox_only_loses_speed(void) {
    GearBox box;
    Driving pedal;
    pedal.throttle = true;
    for (int frame = 0; frame < 100; ++frame) {
        box.step(pedal, kFrame);
    }
    const std::int32_t speed = box.speedQ8();

    box.slow(-1);                    // nonsense in, nothing out
    TEST_ASSERT_EQUAL_INT(speed, box.speedQ8());

    box.slow(speed * 2);             // more than it has: it stops at zero
    TEST_ASSERT_EQUAL_INT(0, box.speedQ8());
}

int main(int, char**) {
    UNITY_BEGIN();

    RUN_TEST(test_the_field_is_a_fixed_array_of_the_circuit_s_size);
    RUN_TEST(test_the_opening_field_is_spaced_and_on_the_tarmac);
    RUN_TEST(test_the_gap_closes_on_a_faster_car_and_opens_on_a_slower_one);
    RUN_TEST(test_a_passed_rival_is_recycled_ahead_of_the_camera);
    RUN_TEST(test_no_car_drives_through_another_in_its_lane);
    RUN_TEST(test_the_field_stays_apart_flat_out_for_a_minute);
    RUN_TEST(test_the_same_seed_is_the_same_race);
    RUN_TEST(test_a_full_field_shows_the_three_rival_colours);
    RUN_TEST(test_a_rival_across_the_road_is_not_a_collision);
    RUN_TEST(test_a_hit_needs_a_length_and_a_width);
    RUN_TEST(test_the_crash_is_a_blast_then_a_stall_then_the_driver_s);
    RUN_TEST(test_the_penalty_takes_time_and_a_clock_that_dies_ends_the_race);
    RUN_TEST(test_outside_the_pedals_the_gearbox_only_loses_speed);

    return UNITY_END();
}
