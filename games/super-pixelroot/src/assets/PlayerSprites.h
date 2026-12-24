#pragma once

#include <cstdint>

#include "assets/SpriteBank.h"

namespace superpixelroot::assets::player_sprites {

/**
 * One hero animation frame with everything the scene needs to draw it.
 *
 * The bitmap and its foot anchor travel together (the iso tilemap demo's
 * `player_sprites::Frame` idea): a caller that fetched them separately would
 * have two chances to disagree with itself. `footY` is the row count from the
 * frame's top edge to the hero's feet baseline, so the scene draws at
 * `feetY - footY` regardless of the cell height.
 *
 * `flipX` mirrors the art for the left-facing direction. The NES-style sheet
 * stores every frame right-facing, so the mirror is uniform (`!facingRight`)
 * rather than a per-pose direction table; only one half of the poses is ever
 * stored.
 */
struct PlayerFrame {
    const pixelroot32::graphics::Sprite4bpp* sprite = nullptr;
    bool flipX = false;
    int footY = 16;
};

/// Logical animation poses; the scene resolves game state to one of these.
enum class PlayerPose : uint8_t {
    Idle, Walk, Run, Skid, Jump, Crouch, Climb, Dead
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
uint8_t distanceFrameIndex(float animDistance);

/**
 * Frame `frame` of `pose` for the small or big hero, mirrored for left.
 * Out-of-range indices wrap. Dead always uses the small bank (SMB1 dying is
 * small) and Crouch always uses the big bank (only the big hero can crouch).
 */
PlayerFrame frameFor(PlayerPose pose, bool big, bool facingRight,
                     uint8_t frame);

}  // namespace superpixelroot::assets::player_sprites
