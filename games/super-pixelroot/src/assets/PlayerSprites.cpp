#include "assets/PlayerSprites.h"

namespace superpixelroot::assets::player_sprites {

namespace {

struct PoseSpec {
    uint8_t smallBase;
    uint8_t bigBase;
    uint8_t frameCount;
    int     footYSmall;
    int     footYBig;
};

// One row per pose. Bases match SpriteBank's SmallFrame/BigFrame enums; the
// two banks differ only at index 15 (Dead vs Crouch), which frameFor resolves
// by pose. footY is the pose block's baseline, measured on the exported art:
//   small: every frame ends on row 15 except run1/run3 on row 14 (1 px rise)
//   big  : every frame ends on row 31 except run1/run3 on row 29 (2 px rise)
// and crouch occupies rows 16..31. The baseline stays at the cell bottom
// (16/32) for the whole block so planted frames sit on the ground and the
// lifted run frames rise off it (the SMB1 running bounce); anchoring each
// frame to its own lowest row would flatten that bounce out.
constexpr PoseSpec kPoseSpec[] = {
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

}  // namespace

uint8_t distanceFrameIndex(float animDistance) {
    if (!(animDistance > 0.0f)) return 0;
    const int index = static_cast<int>(animDistance / kFrameDistancePx);
    return static_cast<uint8_t>(index & (kRunFrames - 1));
}

PlayerFrame frameFor(PlayerPose pose, bool big, bool facingRight,
                     uint8_t frame) {
    const PoseSpec& spec =
        kPoseSpec[static_cast<uint8_t>(pose) % (sizeof(kPoseSpec) /
                                                sizeof(kPoseSpec[0]))];
    // Dead is always the small hero; only the big hero has a crouch frame.
    if (pose == PlayerPose::Dead) big = false;
    if (pose == PlayerPose::Crouch) big = true;

    const uint8_t index = spec.frameCount > 1
        ? static_cast<uint8_t>(frame % spec.frameCount)
        : 0u;
    const Sprite4bpp* sprite = big
        ? &kMarioBig[spec.bigBase + index]
        : &kMarioSmall[spec.smallBase + index];
    return PlayerFrame{sprite, !facingRight, big ? spec.footYBig : spec.footYSmall};
}

}  // namespace superpixelroot::assets::player_sprites
