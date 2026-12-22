// Host suite: SMB player physics numbers (engine-free rules layer).
#include <unity.h>

#include <cmath>

#include "rules/SmbPhysics.h"

using namespace superpixelroot::rules;

namespace {

MotionState grounded() {
    MotionState s;
    s.onGround = true;
    return s;
}

}  // namespace

void test_accel_to_walk_and_run_caps(void) {
    MotionState s = grounded();
    MotionInput in;
    in.moveDir = 1;

    // Walk: acceleration 0x98/4096 up to 1.5 px/frame.
    stepMotion(s, in);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kWalkAccel, s.vx);
    for (int i = 0; i < 80; ++i) stepMotion(s, in);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kMaxWalkSpeed, s.vx);

    // Run: acceleration 0xE4/4096 up to 2.5 px/frame.
    in.run = true;
    stepMotion(s, in);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kMaxWalkSpeed + kRunAccel, s.vx);
    for (int i = 0; i < 120; ++i) stepMotion(s, in);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kMaxRunSpeed, s.vx);
}

void test_release_decelerates_to_stop_on_ground(void) {
    MotionState s = grounded();
    s.vx = 1.0f;
    MotionInput in;
    stepMotion(s, in);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f - kReleaseDecel, s.vx);
    for (int i = 0; i < 80; ++i) stepMotion(s, in);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, s.vx);
}

void test_skid_decelerates_faster_than_release(void) {
    MotionState s = grounded();
    s.vx = kMaxRunSpeed;
    MotionInput in;
    in.moveDir = -1;
    in.run = true;
    stepMotion(s, in);
    TEST_ASSERT_TRUE(s.skidding);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kMaxRunSpeed - kSkidDecel, s.vx);
    TEST_ASSERT_TRUE(kSkidDecel > kReleaseDecel);
}

void test_standing_jump_and_run_bonus(void) {
    MotionState s = grounded();
    MotionInput in;
    in.jumpPressed = true;
    in.jumpHeld = true;
    stepMotion(s, in);
    TEST_ASSERT_TRUE(s.justJumped);
    TEST_ASSERT_FALSE(s.onGround);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -kJumpSpeed, s.vy);

    MotionState r = grounded();
    r.vx = kMaxRunSpeed;
    MotionInput rin = in;
    rin.moveDir = 1;
    rin.run = true;
    stepMotion(r, rin);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -(kJumpSpeed + kJumpRunBonus * kMaxRunSpeed), r.vy);
}

void test_jump_requires_ground_and_press_edge(void) {
    MotionState s;
    s.onGround = false;
    MotionInput in;
    in.jumpPressed = true;
    in.jumpHeld = true;
    stepMotion(s, in);
    TEST_ASSERT_FALSE(s.justJumped);
    TEST_ASSERT_TRUE(s.vy >= 0.0f);

    MotionState g = grounded();
    in.jumpPressed = false;  // held but not pressed: no jump
    in.jumpHeld = true;
    stepMotion(g, in);
    TEST_ASSERT_FALSE(g.justJumped);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, g.vy);
}

void test_variable_jump_height_hold_vs_release(void) {
    MotionState hold = grounded();
    MotionState rel = grounded();
    MotionInput in;
    in.jumpPressed = true;
    in.jumpHeld = true;
    stepMotion(hold, in);
    stepMotion(rel, in);
    rel.vy = hold.vy;

    float yHold = 0.0f;
    float yRel = 0.0f;
    float apexHold = 0.0f;
    float apexRel = 0.0f;
    for (int i = 0; i < 80; ++i) {
        MotionInput h;
        h.jumpHeld = true;
        stepMotion(hold, h);
        MotionInput r;
        r.jumpHeld = false;
        stepMotion(rel, r);
        yHold += hold.vy;
        yRel += rel.vy;
        if (yHold < apexHold) apexHold = yHold;
        if (yRel < apexRel) apexRel = yRel;
    }
    TEST_ASSERT_TRUE(-apexHold > -apexRel + 10.0f);
    TEST_ASSERT_TRUE(hold.vy >= 0.0f);
    TEST_ASSERT_TRUE(rel.vy >= 0.0f);
}

void test_gravity_uses_spec_values_and_max_fall(void) {
    MotionState s;
    s.onGround = false;
    s.vy = 0.0f;
    MotionInput in;
    in.jumpHeld = false;
    stepMotion(s, in);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kGravityRelease, s.vy);

    MotionState hold;
    hold.onGround = false;
    hold.vy = -1.0f;
    MotionInput h;
    h.jumpHeld = true;
    stepMotion(hold, h);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -1.0f + kGravityHold, hold.vy);

    MotionState fall;
    fall.onGround = false;
    fall.vy = 0.0f;
    for (int i = 0; i < 60; ++i) stepMotion(fall, in);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kMaxFallSpeed, fall.vy);
}

void test_big_crouches_and_jump_cancels_crouch(void) {
    MotionState s = grounded();
    MotionInput in;
    in.big = true;
    in.down = true;
    stepMotion(s, in);
    TEST_ASSERT_TRUE(s.crouching);
    s.vx = 1.0f;
    stepMotion(s, in);
    TEST_ASSERT_TRUE(s.vx < 1.0f);

    in.jumpPressed = true;
    stepMotion(s, in);
    TEST_ASSERT_TRUE(s.justJumped);
    TEST_ASSERT_FALSE(s.crouching);
    TEST_ASSERT_TRUE(s.vy < 0.0f);

    MotionState small = grounded();
    in.big = false;
    in.jumpPressed = false;
    stepMotion(small, in);
    TEST_ASSERT_FALSE(small.crouching);
}

void test_air_keeps_run_momentum_over_walk_cap(void) {
    MotionState s;
    s.onGround = false;
    s.vx = kMaxRunSpeed;
    MotionInput in;
    in.moveDir = 1;
    in.run = false;
    stepMotion(s, in);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kMaxRunSpeed, s.vx);
    TEST_ASSERT_TRUE(s.vx > kMaxWalkSpeed);
}

void test_crouch_slide_keeps_momentum_and_crawls(void) {
    // Big hero at full run presses Down: keeps sliding with crouch friction.
    MotionState s = grounded();
    s.vx = kMaxRunSpeed;
    MotionInput in;
    in.big = true;
    in.down = true;
    in.moveDir = 1;
    in.run = true;
    stepMotion(s, in);
    TEST_ASSERT_TRUE(s.crouching);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kMaxRunSpeed - kCrouchSlideDecel, s.vx);

    // Holding Right while crouched: the slide coasts down to the crawl speed
    // and holds it; a run slide covers > 3 tiles (the 1-2 gap needs ~44 px).
    float travel = 0.0f;
    for (int i = 0; i < 200; ++i) {
        stepMotion(s, in);
        travel += s.vx;
    }
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kMaxCrawlSpeed, s.vx);
    TEST_ASSERT_TRUE(travel > 64.0f);

    // From rest, crouching and holding Right crawls (never stuck at a wall).
    MotionState c = grounded();
    MotionInput cin;
    cin.big = true;
    cin.down = true;
    cin.moveDir = 1;
    stepMotion(c, cin);
    TEST_ASSERT_TRUE(c.crouching);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kWalkAccel, c.vx);
    for (int i = 0; i < 80; ++i) stepMotion(c, cin);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, kMaxCrawlSpeed, c.vx);

    // Crouched with no direction: coasts to a stop at the slide rate.
    MotionState n = grounded();
    n.vx = 1.0f;
    MotionInput nin;
    nin.big = true;
    nin.down = true;
    stepMotion(n, nin);
    TEST_ASSERT_TRUE(n.crouching);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f - kCrouchSlideDecel, n.vx);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_accel_to_walk_and_run_caps);
    RUN_TEST(test_release_decelerates_to_stop_on_ground);
    RUN_TEST(test_skid_decelerates_faster_than_release);
    RUN_TEST(test_standing_jump_and_run_bonus);
    RUN_TEST(test_jump_requires_ground_and_press_edge);
    RUN_TEST(test_variable_jump_height_hold_vs_release);
    RUN_TEST(test_gravity_uses_spec_values_and_max_fall);
    RUN_TEST(test_big_crouches_and_jump_cancels_crouch);
    RUN_TEST(test_crouch_slide_keeps_momentum_and_crawls);
    RUN_TEST(test_air_keeps_run_momentum_over_walk_cap);
    return UNITY_END();
}
