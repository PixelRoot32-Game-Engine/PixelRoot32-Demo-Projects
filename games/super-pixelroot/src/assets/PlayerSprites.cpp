#include "assets/PlayerSprites.h"

namespace superpixelroot::assets::player_sprites {

PlayerFrame frameFor(PlayerPose pose, bool big, bool facingRight,
                     uint8_t frame) {
    const PoseFrameSelection selected =
        resolvePoseFrame(pose, big, facingRight, frame);
    const Sprite4bpp* sprite = selected.big
        ? &kMarioBig[selected.spriteIndex]
        : &kMarioSmall[selected.spriteIndex];
    return PlayerFrame{sprite, selected.flipX, selected.footY};
}

}  // namespace superpixelroot::assets::player_sprites
