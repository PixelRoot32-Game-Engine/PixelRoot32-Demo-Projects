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

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_fixed_step_runs_one_tick_per_16_667_ms);
    RUN_TEST(test_fixed_step_drops_the_catch_up_surplus);
    RUN_TEST(test_fixed_step_reset_clears_the_remainder);
    return UNITY_END();
}
