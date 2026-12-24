#pragma once

// Engine-free hero pose logic: the pose enum, the small/big bank layout and
// the frame selection PlayerSprites uses. It has no engine headers so the
// host test can pin the pose-to-frame rules without pulling in the renderer.

#include <cstdint>

namespace superpixelroot::assets::player_sprites {

/// Logical animation poses; the scene resolves game state to one of these.
enum class PlayerPose : uint8_t {
    Idle, Walk, Run, Skid, Jump, Crouch, Climb, Dead
};

inline constexpr uint8_t kIdleFrames = 2;
inline constexpr uint8_t kWalkFrames = 4;
inline constexpr uint8_t kRunFrames = 4;
inline constexpr uint8_t kJumpFrames = 4;
inline constexpr uint8_t kClimbFrames = 2;

/// Small hero bank indices (16x16 cells).
enum SmallFrame : uint8_t {
    kSmallIdle0 = 0, kSmallIdle1,
    kSmallWalk0, kSmallWalk1, kSmallWalk2, kSmallWalk3,
    kSmallRun0, kSmallRun1, kSmallRun2, kSmallRun3,
    kSmallSkid,
    kSmallJump0, kSmallJump1, kSmallJump2, kSmallJump3,
    kSmallDead,
    kSmallClimb0, kSmallClimb1,
    kSmallFrameCount
};

/// Big hero bank indices (16x32 cells).
enum BigFrame : uint8_t {
    kBigIdle0 = 0, kBigIdle1,
    kBigWalk0, kBigWalk1, kBigWalk2, kBigWalk3,
    kBigRun0, kBigRun1, kBigRun2, kBigRun3,
    kBigSkid,
    kBigJump0, kBigJump1, kBigJump2, kBigJump3,
    kBigCrouch,
    kBigClimb0, kBigClimb1,
    kBigFrameCount
};

/**
 * Ground distance (world pixels) between two consecutive walk/run frames.
 *
 * The rules layer accumulates `rules::PlayerState::animDistance` from |vx|
 * while the hero moves on the ground; the scene derives the frame index from
 * that distance instead of wall time. The cycle is therefore locked to the
 * ground the hero actually covers: 8 px/frame matches the old cadence at top
 * walk (1.5 px/tick -> 9 px) and top run (2.5 px/tick -> 7.5 px) while making
 * foot-skate impossible at crawl, walk or run speed.
 */
inline constexpr float kFrameDistancePx = 8.0f;

/// Frame index in [0, kRunFrames) for a ground distance in pixels.
inline uint8_t distanceFrameIndex(float animDistance) {
    if (!(animDistance > 0.0f)) return 0;
    const int index = static_cast<int>(animDistance / kFrameDistancePx);
    return static_cast<uint8_t>(index & (kRunFrames - 1));
}

/**
 * Pose table resolved to a bank choice instead of a sprite pointer: the
 * engine-free half of `frameFor`. `spriteIndex` indexes the chosen bank
 * (kMarioSmall or kMarioBig).
 */
struct PoseFrameSelection {
    bool big;
    uint8_t spriteIndex;
    bool flipX;
    int footY;
};

namespace detail {

struct PoseSpec {
    uint8_t smallBase;
    uint8_t bigBase;
    uint8_t frameCount;
    int     footYSmall;
    int     footYBig;
};

// One row per PlayerPose. Bases match the SmallFrame/BigFrame enums; the two
// banks differ only at index 15 (Dead vs Crouch), which resolvePoseFrame
// resolves by pose. footY is the pose block's baseline, measured on the
// exported art:
//   small: every frame ends on row 15 except run1/run3 on row 14 (1 px rise)
//   big  : every frame ends on row 31 except run1/run3 on row 29 (2 px rise)
// and crouch occupies rows 16..31. The baseline stays at the cell bottom
// (16/32) for the whole block so planted frames sit on the ground and the
// lifted run frames rise off it (the SMB1 running bounce); anchoring each
// frame to its own lowest row would flatten that bounce out.
inline constexpr PoseSpec kPoseSpec[] = {
    // Idle  0..1  (blink)
    {kSmallIdle0,  kBigIdle0,  kIdleFrames,  16, 32},
    // Walk  0..3
    {kSmallWalk0,  kBigWalk0,  kWalkFrames,  16, 32},
    // Run   0..3
    {kSmallRun0,   kBigRun0,   kRunFrames,   16, 32},
    // Skid
    {kSmallSkid,   kBigSkid,   1,            16, 32},
    // Jump  0..3  (small jump0 starts on row 1, big jump0 on row 2)
    {kSmallJump0,  kBigJump0,  kJumpFrames,  16, 32},
    // Crouch (big only; small bank entry holds the same slot 15)
    {kSmallDead,   kBigCrouch, 1,            16, 32},
    // Climb 0..1
    {kSmallClimb0, kBigClimb0, kClimbFrames, 16, 32},
    // Dead (small only)
    {kSmallDead,   kBigCrouch, 1,            16, 32},
};

static_assert(sizeof(kPoseSpec) / sizeof(kPoseSpec[0]) ==
                  static_cast<int>(PlayerPose::Dead) + 1,
              "kPoseSpec must have one row per PlayerPose");
static_assert(kRunFrames == kWalkFrames && kRunFrames == 4,
              "walk and run share the distance index; both banks need 4 frames");
static_assert((kRunFrames & (kRunFrames - 1)) == 0,
              "distanceFrameIndex masks a power-of-two frame count");

}  // namespace detail

/**
 * Frame `frame` of `pose` for the small or big hero, mirrored for left.
 * Out-of-range indices wrap. Dead always uses the small bank (SMB1 dying is
 * small) and Crouch always uses the big bank (only the big hero can crouch).
 */
inline PoseFrameSelection resolvePoseFrame(PlayerPose pose, bool big,
                                           bool facingRight, uint8_t frame) {
    const detail::PoseSpec& spec =
        detail::kPoseSpec[static_cast<uint8_t>(pose) %
                          (sizeof(detail::kPoseSpec) /
                           sizeof(detail::kPoseSpec[0]))];
    // Dead is always the small hero; only the big hero has a crouch frame.
    if (pose == PlayerPose::Dead) big = false;
    if (pose == PlayerPose::Crouch) big = true;

    const uint8_t index = spec.frameCount > 1
        ? static_cast<uint8_t>(frame % spec.frameCount)
        : 0u;
    const uint8_t base = big ? spec.bigBase : spec.smallBase;
    return PoseFrameSelection{big, static_cast<uint8_t>(base + index),
                              !facingRight,
                              big ? spec.footYBig : spec.footYSmall};
}

}  // namespace superpixelroot::assets::player_sprites
