// Smoke suite for the engine-free rules layer.
#include <unity.h>

#include "rules/FixedStep.h"

using superpixelroot::rules::FixedStep;

void test_fixed_step_runs_one_tick_per_16_667_ms(void) {
    FixedStep step;
    TEST_ASSERT_EQUAL_INT(1, step.advance(17));
    TEST_ASSERT_EQUAL_INT(0, step.advance(1));
}

void test_fixed_step_drops_the_catch_up_surplus(void) {
    FixedStep step;
    TEST_ASSERT_EQUAL_INT(FixedStep::MaxTicksPerFrame, step.advance(1000));
    TEST_ASSERT_LESS_THAN_UINT32(FixedStep::TickMicros, step.remainderMicros());
}

void test_fixed_step_reset_clears_the_remainder(void) {
    FixedStep step;
    (void)step.advance(5);
    step.reset();
    TEST_ASSERT_EQUAL_UINT32(0, step.remainderMicros());
    TEST_ASSERT_EQUAL_INT(0, step.advance(0));
}

void test_rounded_step_keeps_vsync_jitter_at_one_tick(void) {
    FixedStep step;
    // Vsync delivers frames within +-1.5 ms of the 16.67 ms period; rounding
    // to the nearest tick must keep every frame at exactly one tick.
    int total = 0;
    for (int i = 0; i < 60; ++i) {
        const uint64_t micros = (i % 2 == 0) ? 15300u : 18000u;
        TEST_ASSERT_EQUAL_INT(1, step.advanceRoundedMicros(micros));
        total += 1;
    }
    TEST_ASSERT_EQUAL_INT(60, total);
}

void test_rounded_step_catches_up_on_real_dropped_frames(void) {
    FixedStep step;
    TEST_ASSERT_EQUAL_INT(1, step.advanceRoundedMicros(FixedStep::TickMicros));
    TEST_ASSERT_EQUAL_INT(2, step.advanceRoundedMicros(FixedStep::TickMicros * 2));
    TEST_ASSERT_EQUAL_INT(3, step.advanceRoundedMicros(FixedStep::TickMicros * 3));
}

void test_rounded_step_drops_a_stall_surplus_and_reset_clears_error(void) {
    FixedStep step;
    TEST_ASSERT_EQUAL_INT(FixedStep::MaxTicksPerFrame,
                          step.advanceRoundedMicros(1000000u));
    // The surplus is gone: the next period runs one tick, not a burst.
    TEST_ASSERT_EQUAL_INT(1, step.advanceRoundedMicros(FixedStep::TickMicros));

    // A sub-tick error must not survive reset() into a new run.
    FixedStep fresh;
    TEST_ASSERT_EQUAL_INT(1, fresh.advanceRoundedMicros(12000u));
    fresh.reset();
    TEST_ASSERT_EQUAL_INT(1, fresh.advanceRoundedMicros(12000u));
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_fixed_step_runs_one_tick_per_16_667_ms);
    RUN_TEST(test_fixed_step_drops_the_catch_up_surplus);
    RUN_TEST(test_fixed_step_reset_clears_the_remainder);
    RUN_TEST(test_rounded_step_keeps_vsync_jitter_at_one_tick);
    RUN_TEST(test_rounded_step_catches_up_on_real_dropped_frames);
    RUN_TEST(test_rounded_step_drops_a_stall_surplus_and_reset_clears_error);
    return UNITY_END();
}
