/*
 * The rules P added: the start lights, the endless fifth circuit, the TOP.
 *
 * All three are clock arithmetic, so they run here in microseconds with no road,
 * no car and no audio. The scene only draws what these decide; if a rule is
 * wrong, this is where it shows before a pixel moves.
 */
#include <cstdint>

#include <unity.h>

#include "game/rules/Circuit.h"
#include "game/rules/Race.h"
#include "game/rules/Session.h"
#include "generated/circuits.h"

namespace {

using namespace f1;

/// A quiet eight-segment table: these cases are about the clock, not the shape.
Segment gSegments[8] = {};
Circuit gCircuit{gSegments, 8, 30, 0};

// --- The start lights --------------------------------------------------------

void test_the_lights_hold_the_clock_for_three_seconds(void) {
    Race race;
    race.start(gCircuit);
    race.armCountdown();
    TEST_ASSERT_EQUAL_INT(3, race.countdownSeconds());
    TEST_ASSERT_EQUAL_INT(30000, race.timeLeftMs);

    // Two seconds in: still held, still the same clock.
    TEST_ASSERT_TRUE(race.countdownStep(2000));
    TEST_ASSERT_EQUAL_INT(1, race.countdownSeconds());
    TEST_ASSERT_EQUAL_INT(30000, race.timeLeftMs);

    // The second that reaches zero releases the car, and STILL has not charged
    // the race: the countdown is free by construction.
    TEST_ASSERT_FALSE(race.countdownStep(1000));
    TEST_ASSERT_EQUAL_INT(0, race.countdownSeconds());
    TEST_ASSERT_EQUAL_INT(30000, race.timeLeftMs);

    // From here the clock is the race's.
    race.advance(1000, 0);
    TEST_ASSERT_EQUAL_INT(29000, race.timeLeftMs);
}

void test_a_restart_puts_the_lights_back_on(void) {
    Race race;
    race.start(gCircuit);
    race.armCountdown();
    for (int frame = 0; frame < 300; ++frame) {
        race.countdownStep(16);
    }
    TEST_ASSERT_EQUAL_INT(0, race.countdownSeconds());

    race.start(gCircuit);
    race.armCountdown();
    TEST_ASSERT_EQUAL_INT(3, race.countdownSeconds());
}

// --- The endless fifth circuit ----------------------------------------------

void test_an_endless_circuit_never_finishes_and_pays_less_each_lap(void) {
    Race race;
    race.start(gCircuit, true);
    TEST_ASSERT_TRUE(race.endless());

    const std::int32_t base = race.timeLeftMs;

    race.crossLine(gCircuit);
    TEST_ASSERT_TRUE(race.state == RaceState::Running);
    TEST_ASSERT_EQUAL_INT(2, race.lap);
    TEST_ASSERT_EQUAL_INT(base + Race::kEndlessFirstExtensionMs, race.timeLeftMs);

    race.crossLine(gCircuit);
    TEST_ASSERT_TRUE(race.state == RaceState::Running);
    TEST_ASSERT_EQUAL_INT(3, race.lap);
    TEST_ASSERT_EQUAL_INT(base + Race::kEndlessFirstExtensionMs +
                              (Race::kEndlessFirstExtensionMs - Race::kEndlessStepMs),
                          race.timeLeftMs);

    // The extension can only fall, and never below its floor: a good driver
    // lasts longer, and nobody lasts forever.
    std::int32_t previous = Race::kEndlessFirstExtensionMs - Race::kEndlessStepMs;
    for (int lap = 0; lap < 20; ++lap) {
        const std::int32_t before = race.timeLeftMs;
        race.crossLine(gCircuit);
        const std::int32_t paid = race.timeLeftMs - before;
        TEST_ASSERT_TRUE(paid <= previous);
        TEST_ASSERT_TRUE(paid >= Race::kEndlessFloorMs);
        previous = paid;
    }
}

void test_an_endless_circuit_still_ends_when_the_clock_does(void) {
    Race race;
    race.start(gCircuit, true);
    race.timeLeftMs = 1;
    race.advance(16, 0);
    TEST_ASSERT_TRUE(race.state == RaceState::TimedOut);
}

void test_a_normal_circuit_still_finishes_after_two_laps(void) {
    Race race;
    race.start(gCircuit);
    TEST_ASSERT_FALSE(race.endless());
    race.crossLine(gCircuit);
    TEST_ASSERT_TRUE(race.state == RaceState::Running);
    race.crossLine(gCircuit);
    TEST_ASSERT_TRUE(race.state == RaceState::Finished);
}

// --- The TOP score -----------------------------------------------------------

void test_only_a_bigger_score_becomes_the_top(void) {
    session::forgetTopScore();
    TEST_ASSERT_EQUAL_UINT32(0, session::topScore);

    TEST_ASSERT_TRUE(session::recordScore(10));
    TEST_ASSERT_EQUAL_UINT32(10, session::topScore);

    TEST_ASSERT_FALSE(session::recordScore(5));
    TEST_ASSERT_FALSE(session::recordScore(10));   // equal is not better
    TEST_ASSERT_EQUAL_UINT32(10, session::topScore);

    TEST_ASSERT_TRUE(session::recordScore(11));
    TEST_ASSERT_EQUAL_UINT32(11, session::topScore);

    session::forgetTopScore();
}

} // namespace

void setUp(void) {}
void tearDown(void) {}

int main(int, char**) {
    UNITY_BEGIN();

    RUN_TEST(test_the_lights_hold_the_clock_for_three_seconds);
    RUN_TEST(test_a_restart_puts_the_lights_back_on);
    RUN_TEST(test_an_endless_circuit_never_finishes_and_pays_less_each_lap);
    RUN_TEST(test_an_endless_circuit_still_ends_when_the_clock_does);
    RUN_TEST(test_a_normal_circuit_still_finishes_after_two_laps);
    RUN_TEST(test_only_a_bigger_score_becomes_the_top);

    return UNITY_END();
}
