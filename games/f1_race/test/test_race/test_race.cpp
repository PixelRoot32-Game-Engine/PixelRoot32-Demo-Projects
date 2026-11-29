/*
 * The rules of the car and the clock, and the HUD's arithmetic -- none of which
 * needs a road to be wrong.
 *
 * F3 adds three things that can only be seen by playing: how the two gears feel,
 * whether the clock and the laps agree about when a circuit is over, and whether
 * the HUD's columns collide. The first two are plain integer rules, so they run
 * here frame by frame in microseconds; the third is checked at compile time in
 * `HudLayout.h`, and re-checked here so a regression shows up in the suite's
 * output rather than only in a build log.
 */
#include <cstdint>

#include <unity.h>

#include "game/render/HudLayout.h"
#include "game/rules/Circuit.h"
#include "game/rules/Gears.h"
#include "game/rules/Race.h"
#include "generated/circuits.h"

namespace {

using namespace f1;

constexpr std::int32_t kFrameMs = 16;

/// Frames of full throttle until the HUD would read `targetKmh`, from a standing
/// start in `gear`. -1 if the gear cannot get there at all.
int framesToReach(Gear gear, int targetKmh) {
    GearBox box;
    if (gear == Gear::High) {
        Driving up;
        up.shiftUp = true;
        box.step(up, kFrameMs);
        box.step(Driving{}, kFrameMs);   // release: the edge has been consumed
    }

    Driving pedal;
    pedal.throttle = true;
    for (int frames = 1; frames <= 5000; ++frames) {
        box.step(pedal, kFrameMs);
        if (box.kmh() >= targetKmh) {
            return frames;
        }
    }
    return -1;
}

/// A four-segment circuit: enough for the race rules, which never look at the
/// curvature at all.
Segment gSegments[4] = {};
Circuit gCircuit{gSegments, 4, 30, 0};

// --- The gearbox -------------------------------------------------------------

void test_low_pulls_harder_than_high(void) {
    const int low = framesToReach(Gear::Low, 100);
    const int high = framesToReach(Gear::High, 100);

    TEST_ASSERT_TRUE(low > 0);
    TEST_ASSERT_TRUE(high > 0);
    // Half the pull in HI is the whole reason to shift down for a corner, so
    // this ordering is the feature, not an accident of the numbers.
    TEST_ASSERT_TRUE(low < high);
}

void test_low_holds_its_ceiling(void) {
    GearBox box;
    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 3000; ++i) {
        box.step(pedal, kFrameMs);
    }

    TEST_ASSERT_EQUAL_INT(GearBox::kLowTopQ8, box.speedQ8());
    TEST_ASSERT_EQUAL_INT(135, box.kmh());
    TEST_ASSERT_EQUAL_INT(100 * GearBox::kLowTopQ8 / GearBox::kHighTopQ8, box.percentOfTop());
}

void test_high_is_the_only_way_past_low(void) {
    GearBox box;
    Driving up;
    up.shiftUp = true;
    box.step(up, kFrameMs);
    TEST_ASSERT_TRUE(box.gear() == Gear::High);

    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 3000; ++i) {
        box.step(pedal, kFrameMs);
    }

    TEST_ASSERT_EQUAL_INT(GearBox::kHighTopQ8, box.speedQ8());
    TEST_ASSERT_EQUAL_INT(300, box.kmh());
    TEST_ASSERT_TRUE(box.speedQ8() > GearBox::kLowTopQ8);
    TEST_ASSERT_EQUAL_INT(100, box.percentOfTop());
}

void test_downshift_drops_to_the_low_ceiling(void) {
    GearBox box;
    Driving up;
    up.shiftUp = true;
    box.step(up, kFrameMs);

    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 3000; ++i) {
        box.step(pedal, kFrameMs);
    }
    TEST_ASSERT_EQUAL_INT(GearBox::kHighTopQ8, box.speedQ8());

    Driving down;
    down.throttle = true;
    down.shiftDown = true;
    box.step(down, kFrameMs);

    TEST_ASSERT_TRUE(box.gear() == Gear::Low);
    TEST_ASSERT_EQUAL_INT(GearBox::kLowTopQ8, box.speedQ8());
}

void test_held_shift_fires_once(void) {
    GearBox box;

    // Holding the button is one shift, however many frames it is held.
    Driving up;
    up.shiftUp = true;
    box.step(up, kFrameMs);
    TEST_ASSERT_TRUE(box.gear() == Gear::High);
    for (int i = 0; i < 10; ++i) {
        box.step(up, kFrameMs);
    }
    TEST_ASSERT_TRUE(box.gear() == Gear::High);

    // Adding the other button while the first is still held: one shift down,
    // then the box settles instead of oscillating between the gears.
    Driving both;
    both.shiftUp = true;
    both.shiftDown = true;
    box.step(both, kFrameMs);
    TEST_ASSERT_TRUE(box.gear() == Gear::Low);
    for (int i = 0; i < 10; ++i) {
        box.step(both, kFrameMs);
    }
    TEST_ASSERT_TRUE(box.gear() == Gear::Low);

    // Releasing is what arms the button again.
    Driving downOnly;
    downOnly.shiftDown = true;
    box.step(downOnly, kFrameMs);
    box.step(Driving{}, kFrameMs);
    box.step(up, kFrameMs);
    TEST_ASSERT_TRUE(box.gear() == Gear::High);
}

void test_brake_stops_and_never_reverses(void) {
    GearBox box;
    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 600; ++i) {
        box.step(pedal, kFrameMs);
    }
    TEST_ASSERT_TRUE(box.speedQ8() > 0);

    Driving brake;
    brake.brake = true;
    for (int i = 0; i < 2000; ++i) {
        box.step(brake, kFrameMs);
    }
    TEST_ASSERT_EQUAL_INT(0, box.speedQ8());
}

void test_acceleration_does_not_depend_on_the_frame_rate(void) {
    // The same second of throttle at 60 and at 120 fps has to move the car the
    // same distance: the rules integrate against dt, and a pedal held for one
    // frame must not be the only frame that counts.
    GearBox slow;
    GearBox fast;
    Driving pedal;
    pedal.throttle = true;

    for (int frame = 0; frame < 60; ++frame) {
        slow.step(pedal, 16);
    }
    for (int frame = 0; frame < 120; ++frame) {
        fast.step(pedal, 8);
    }

    const int difference = slow.speedQ8() - fast.speedQ8();
    TEST_ASSERT_TRUE(difference <= 64 && difference >= -64);
    TEST_ASSERT_TRUE(slow.kmh() > 0);
}

void test_coasting_slows_down(void) {
    GearBox box;
    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 600; ++i) {
        box.step(pedal, kFrameMs);
    }
    const std::int32_t fast = box.speedQ8();

    for (int i = 0; i < 60; ++i) {
        box.step(Driving{}, kFrameMs);
    }
    TEST_ASSERT_TRUE(box.speedQ8() < fast);
    // Drag is gentle: a second of coasting must not stop the car dead.
    TEST_ASSERT_TRUE(box.speedQ8() > 0);
}

void test_halt_keeps_the_gear(void) {
    GearBox box;
    Driving up;
    up.shiftUp = true;
    box.step(up, kFrameMs);
    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 600; ++i) {
        box.step(pedal, kFrameMs);
    }

    box.halt();
    TEST_ASSERT_EQUAL_INT(0, box.speedQ8());
    TEST_ASSERT_TRUE(box.gear() == Gear::High);
}

void test_reset_returns_to_a_standing_start(void) {
    GearBox box;
    Driving up;
    up.shiftUp = true;
    box.step(up, kFrameMs);
    box.step(Driving{}, kFrameMs);

    box.reset();
    TEST_ASSERT_TRUE(box.gear() == Gear::Low);
    TEST_ASSERT_EQUAL_INT(0, box.speedQ8());
}

// --- The clock, the laps and the score ---------------------------------------

void test_start_uses_the_circuits_clock(void) {
    Race race;
    race.start(gCircuit);

    TEST_ASSERT_EQUAL_INT(30000, race.timeLeftMs);
    TEST_ASSERT_EQUAL_INT(30, race.secondsLeft());
    TEST_ASSERT_EQUAL_INT(1, race.lap);
    TEST_ASSERT_EQUAL_INT(0, race.score());
    TEST_ASSERT_TRUE(race.state == RaceState::Running);
}

void test_advance_banks_distance_and_clock(void) {
    Race race;
    race.start(gCircuit);

    race.advance(kFrameMs, 73);
    TEST_ASSERT_EQUAL_INT(30000 - kFrameMs, race.timeLeftMs);
    TEST_ASSERT_TRUE(race.score() > 0);

    const std::uint32_t earned = race.score();
    race.advance(kFrameMs, 73);
    TEST_ASSERT_TRUE(race.score() > earned);
}

void test_first_lap_refills_the_clock(void) {
    Race race;
    race.start(gCircuit);
    for (int i = 0; i < 60; ++i) {
        race.advance(kFrameMs, 73);
    }
    TEST_ASSERT_TRUE(race.timeLeftMs < 30000);

    race.crossLine(gCircuit);
    TEST_ASSERT_EQUAL_INT(2, race.lap);
    TEST_ASSERT_EQUAL_INT(30000, race.timeLeftMs);
    TEST_ASSERT_TRUE(race.state == RaceState::Running);
}

void test_second_lap_finishes_the_circuit(void) {
    Race race;
    race.start(gCircuit);
    race.crossLine(gCircuit);
    TEST_ASSERT_TRUE(race.state == RaceState::Running);

    race.crossLine(gCircuit);
    TEST_ASSERT_TRUE(race.state == RaceState::Finished);
    TEST_ASSERT_EQUAL_INT(2, race.lap);
}

void test_finished_race_freezes_clock_and_score(void) {
    Race race;
    race.start(gCircuit);
    race.crossLine(gCircuit);
    race.crossLine(gCircuit);
    const std::int32_t frozenClock = race.timeLeftMs;
    const std::uint32_t frozenScore = race.score();

    for (int i = 0; i < 120; ++i) {
        race.advance(kFrameMs, 73);
    }
    TEST_ASSERT_EQUAL_INT(frozenClock, race.timeLeftMs);
    TEST_ASSERT_EQUAL_INT(frozenScore, race.score());
}

void test_timeout_stops_the_race(void) {
    Race race;
    race.start(gCircuit);
    race.advance(30000, 0);

    TEST_ASSERT_TRUE(race.state == RaceState::TimedOut);
    TEST_ASSERT_EQUAL_INT(0, race.timeLeftMs);
    TEST_ASSERT_EQUAL_INT(0, race.secondsLeft());

    // A dead clock cannot be crossed into a new lap.
    race.crossLine(gCircuit);
    TEST_ASSERT_EQUAL_INT(1, race.lap);
    TEST_ASSERT_TRUE(race.state == RaceState::TimedOut);
}

void test_seconds_left_rounds_up(void) {
    Race race;
    race.start(gCircuit);

    race.timeLeftMs = 1;
    TEST_ASSERT_EQUAL_INT(1, race.secondsLeft());
    race.timeLeftMs = 999;
    TEST_ASSERT_EQUAL_INT(1, race.secondsLeft());
    race.timeLeftMs = 1000;
    TEST_ASSERT_EQUAL_INT(1, race.secondsLeft());
    race.timeLeftMs = 1001;
    TEST_ASSERT_EQUAL_INT(2, race.secondsLeft());
}

void test_every_generated_circuit_has_a_startable_clock(void) {
    // A lap time of zero would start the race already dead, and the generator is
    // the only thing that can get that wrong.
    for (int c = 0; c < circuits::kCount; ++c) {
        Race race;
        race.start(circuits::kCircuits[c]);
        TEST_ASSERT_TRUE(race.timeLeftMs > 0);
        TEST_ASSERT_TRUE(race.state == RaceState::Running);

        // And it has to be beatable at the top speed in the top gear: a lap at
        // HI's 20 segments per second is the fastest anyone could run it.
        const int fastestLapMs = circuits::kCircuits[c].count * 1000 / 20;
        TEST_ASSERT_TRUE(race.timeLeftMs > fastestLapMs);
    }
}

// --- The HUD's geometry ------------------------------------------------------

void test_hud_columns_fit_the_narrowest_canvas(void) {
    TEST_ASSERT_EQUAL_INT(hud::kNarrowestWidth - hud::kMargin, hud::kScoreX + hud::kScoreWidth);
    TEST_ASSERT_TRUE(hud::kTimeX + hud::kTimeWidth < hud::kScoreX);
    TEST_ASSERT_TRUE(hud::kUnitX + hud::cellWidth(hud::kUnitCells, 1) < hud::kTimeX);
    TEST_ASSERT_TRUE(hud::kTachX + hud::kTachWidth <= hud::kGearX);
}

void test_hud_band_stays_above_the_road(void) {
    TEST_ASSERT_TRUE(hud::kBandHeight < hud::kNarrowestHeight * road::kHorizonPercent / 100);
    TEST_ASSERT_TRUE(hud::kStateY + hud::kGlyphHeight <= hud::kBandHeight);
    TEST_ASSERT_TRUE(hud::kValueY + hud::kGlyphHeight * hud::kValueScale <= hud::kStateY);
}

void test_hud_columns_still_fit_a_wide_canvas(void) {
    // The right cluster is placed from the frame's right edge, so a wider frame
    // only ever adds gap; the left cluster never moves.
    constexpr int kWide = 320;
    const int scoreX = kWide - hud::kMargin - hud::kScoreWidth;
    const int timeX = scoreX - hud::kColumnGap - hud::kTimeWidth;
    TEST_ASSERT_TRUE(timeX > hud::kUnitX + hud::cellWidth(hud::kUnitCells, 1));
    TEST_ASSERT_EQUAL_INT(kWide - hud::kMargin, scoreX + hud::kScoreWidth);
}

} // namespace

void setUp(void) {}
void tearDown(void) {}

int main(int, char**) {
    UNITY_BEGIN();

    RUN_TEST(test_low_pulls_harder_than_high);
    RUN_TEST(test_low_holds_its_ceiling);
    RUN_TEST(test_high_is_the_only_way_past_low);
    RUN_TEST(test_downshift_drops_to_the_low_ceiling);
    RUN_TEST(test_held_shift_fires_once);
    RUN_TEST(test_brake_stops_and_never_reverses);
    RUN_TEST(test_acceleration_does_not_depend_on_the_frame_rate);
    RUN_TEST(test_coasting_slows_down);
    RUN_TEST(test_halt_keeps_the_gear);
    RUN_TEST(test_reset_returns_to_a_standing_start);

    RUN_TEST(test_start_uses_the_circuits_clock);
    RUN_TEST(test_advance_banks_distance_and_clock);
    RUN_TEST(test_first_lap_refills_the_clock);
    RUN_TEST(test_second_lap_finishes_the_circuit);
    RUN_TEST(test_finished_race_freezes_clock_and_score);
    RUN_TEST(test_timeout_stops_the_race);
    RUN_TEST(test_seconds_left_rounds_up);
    RUN_TEST(test_every_generated_circuit_has_a_startable_clock);

    RUN_TEST(test_hud_columns_fit_the_narrowest_canvas);
    RUN_TEST(test_hud_band_stays_above_the_road);
    RUN_TEST(test_hud_columns_still_fit_a_wide_canvas);

    return UNITY_END();
}
