// Host suite: engine-free hero pose frame selection (PlayerPoses.h).
#include <unity.h>

#include "assets/PlayerPoses.h"

using namespace superpixelroot::assets::player_sprites;

void test_distance_frame_locks_walk_and_run_to_ground_travel(void) {
    TEST_ASSERT_EQUAL_UINT8(0, distanceFrameIndex(-4.0f));
    TEST_ASSERT_EQUAL_UINT8(0, distanceFrameIndex(0.0f));
    TEST_ASSERT_EQUAL_UINT8(0, distanceFrameIndex(7.99f));
    TEST_ASSERT_EQUAL_UINT8(1, distanceFrameIndex(8.0f));
    TEST_ASSERT_EQUAL_UINT8(1, distanceFrameIndex(15.99f));
    TEST_ASSERT_EQUAL_UINT8(2, distanceFrameIndex(16.0f));
    TEST_ASSERT_EQUAL_UINT8(3, distanceFrameIndex(24.0f));
    // The 4-frame cycle wraps every 32 px.
    TEST_ASSERT_EQUAL_UINT8(0, distanceFrameIndex(32.0f));
    TEST_ASSERT_EQUAL_UINT8(1, distanceFrameIndex(40.0f));
}

void test_pose_frame_selection_uses_bank_foot_baseline_and_mirror(void) {
    // Idle wraps its 2 frames; a right-facing small hero is not mirrored.
    PoseFrameSelection s = resolvePoseFrame(PlayerPose::Idle, false, true, 3);
    TEST_ASSERT_FALSE(s.big);
    TEST_ASSERT_EQUAL_UINT8(kSmallIdle0 + 1, s.spriteIndex);
    TEST_ASSERT_FALSE(s.flipX);
    TEST_ASSERT_EQUAL_INT(16, s.footY);

    // Walk/run use the big bank when big, mirrored for a left-facing hero.
    s = resolvePoseFrame(PlayerPose::Walk, true, false, 5);
    TEST_ASSERT_TRUE(s.big);
    TEST_ASSERT_EQUAL_UINT8(kBigWalk0 + 1, s.spriteIndex);
    TEST_ASSERT_TRUE(s.flipX);
    TEST_ASSERT_EQUAL_INT(32, s.footY);
    s = resolvePoseFrame(PlayerPose::Run, false, true, 2);
    TEST_ASSERT_EQUAL_UINT8(kSmallRun0 + 2, s.spriteIndex);
    TEST_ASSERT_EQUAL_INT(16, s.footY);

    // Skid and jump frames follow the same bank choice.
    s = resolvePoseFrame(PlayerPose::Skid, true, false, 7);
    TEST_ASSERT_EQUAL_UINT8(kBigSkid, s.spriteIndex);
    TEST_ASSERT_TRUE(s.flipX);
    s = resolvePoseFrame(PlayerPose::Skid, false, true, 7);
    TEST_ASSERT_EQUAL_UINT8(kSmallSkid, s.spriteIndex);
    s = resolvePoseFrame(PlayerPose::Jump, true, true, 3);
    TEST_ASSERT_EQUAL_UINT8(kBigJump0 + 3, s.spriteIndex);

    // Crouch is big-only even when asked for the small hero.
    s = resolvePoseFrame(PlayerPose::Crouch, false, true, 0);
    TEST_ASSERT_TRUE(s.big);
    TEST_ASSERT_EQUAL_UINT8(kBigCrouch, s.spriteIndex);
    TEST_ASSERT_EQUAL_INT(32, s.footY);

    // Climb wraps its 2 frames for both banks.
    s = resolvePoseFrame(PlayerPose::Climb, false, true, 1);
    TEST_ASSERT_EQUAL_UINT8(kSmallClimb0 + 1, s.spriteIndex);
    s = resolvePoseFrame(PlayerPose::Climb, true, false, 2);
    TEST_ASSERT_EQUAL_UINT8(kBigClimb0, s.spriteIndex);
    TEST_ASSERT_TRUE(s.flipX);
    TEST_ASSERT_EQUAL_INT(32, s.footY);

    // Dead is always the small bank, even for the big hero.
    s = resolvePoseFrame(PlayerPose::Dead, true, true, 9);
    TEST_ASSERT_FALSE(s.big);
    TEST_ASSERT_EQUAL_UINT8(kSmallDead, s.spriteIndex);
    TEST_ASSERT_EQUAL_INT(16, s.footY);

    // Every pose carries the pose block baseline (16 small / 32 big).
    for (uint8_t p = 0; p <= static_cast<uint8_t>(PlayerPose::Dead); ++p) {
        const PlayerPose pose = static_cast<PlayerPose>(p);
        const PoseFrameSelection small =
            resolvePoseFrame(pose, false, true, 0);
        const PoseFrameSelection big = resolvePoseFrame(pose, true, true, 0);
        TEST_ASSERT_EQUAL_INT(small.big ? 32 : 16, small.footY);
        TEST_ASSERT_EQUAL_INT(big.big ? 32 : 16, big.footY);
    }
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_distance_frame_locks_walk_and_run_to_ground_travel);
    RUN_TEST(test_pose_frame_selection_uses_bank_foot_baseline_and_mirror);
    return UNITY_END();
}
