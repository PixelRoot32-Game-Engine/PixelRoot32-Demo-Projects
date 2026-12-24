#pragma once

#include <cstdint>

#include "assets/PlayerPoses.h"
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

/**
 * Frame `frame` of `pose` for the small or big hero, mirrored for left.
 * Out-of-range indices wrap. Dead always uses the small bank (SMB1 dying is
 * small) and Crouch always uses the big bank (only the big hero can crouch).
 * The pose table and selection logic live in the engine-free PlayerPoses.h;
 * this wrapper only binds the selected bank index to its Sprite4bpp.
 */
PlayerFrame frameFor(PlayerPose pose, bool big, bool facingRight,
                     uint8_t frame);

}  // namespace superpixelroot::assets::player_sprites
