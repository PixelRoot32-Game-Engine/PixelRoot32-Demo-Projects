#pragma once

// Sprite descriptors for the compiled PixelRoot32 Sprite Compiler headers.
// Each header is generated from assets_src/sprites/<sheet>/<sheet>.pr32sprite
// by `pr32-sprite-compiler` (see _ref/tools/gen_sprites.py); this file only
// joins the generated 4bpp arrays into engine Sprite4bpp descriptors.
//
// Art style: flat geometric PixelRoot look (see _ref/Super - PixelRoot -
// Style.png) -- solid brand-palette fills, rectangular silhouettes, 8 px
// accents. Animation frame ranges:
//   small hero : idle 2 (blink/arm sway), walk 4, skid, jump, fall, dead,
//                climb 2
//   big hero   : idle 2, walk 4, skid, jump, fall, crouch, climb 2
//   enemies    : Goomba walk 4 (waddle + blink) + flat, Koopa walk 4 (feet
//                shuffle, head bob, blink), spinning shell 4
//   items      : mushroom, 1-Up, fire flower 2 (color flash), fireball 2,
//                coin spin 4, brick debris

#include "platforms/PlatformDefaults.h"

#ifdef PIXELROOT32_ENABLE_4BPP_SPRITES

#include <graphics/Renderer.h>
#include <cstdint>

#include "generated/sprites/mario_small_sprites.h"
#include "generated/sprites/mario_big_sprites.h"
#include "generated/sprites/enemies_sprites.h"
#include "generated/sprites/items_sprites.h"
#include "generated/sprites/tiles_extra_sprites.h"
#include "generated/sprites/SpritePalette.h"
#include "generated/sprites/Font8x8.h"

namespace superpixelroot::assets {

using pixelroot32::graphics::Sprite4bpp;

#define PR32_SPRITE(arr, map, w, h) \
    { reinterpret_cast<const uint8_t*>(arr), (map), (w), (h), 16 }

inline constexpr uint8_t kIdleFrames = 2;
inline constexpr uint8_t kWalkFrames = 4;
inline constexpr uint8_t kClimbFrames = 2;
inline constexpr uint8_t kGoombaWalkFrames = 4;
inline constexpr uint8_t kKoopaWalkFrames = 4;
inline constexpr uint8_t kShellSpinFrames = 4;
inline constexpr uint8_t kCoinSpinFrames = 4;

enum SmallFrame : uint8_t {
    kSmallIdle0 = 0, kSmallIdle1,
    kSmallWalk0, kSmallWalk1, kSmallWalk2, kSmallWalk3,
    kSmallSkid, kSmallJump, kSmallFall, kSmallDead,
    kSmallClimb0, kSmallClimb1,
    kSmallFrameCount
};
inline const Sprite4bpp kMarioSmall[kSmallFrameCount] = {
    PR32_SPRITE(MARIO_S_idle0_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_idle1_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_walk0_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_walk1_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_walk2_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_walk3_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_skid_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_jump_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_fall_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_dead_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_climb0_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_climb1_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
};

enum BigFrame : uint8_t {
    kBigIdle0 = 0, kBigIdle1,
    kBigWalk0, kBigWalk1, kBigWalk2, kBigWalk3,
    kBigSkid, kBigJump, kBigFall, kBigCrouch,
    kBigClimb0, kBigClimb1,
    kBigFrameCount
};
inline const Sprite4bpp kMarioBig[kBigFrameCount] = {
    PR32_SPRITE(MARIO_B_idle0_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_idle1_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_walk0_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_walk1_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_walk2_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_walk3_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_skid_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_jump_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_fall_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_crouch_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_climb0_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_climb1_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
};

enum EnemyFrame : uint8_t {
    kGoombaWalk0 = 0, kGoombaWalk1, kGoombaWalk2, kGoombaWalk3, kGoombaFlat,
    kKoopaWalk0, kKoopaWalk1, kKoopaWalk2, kKoopaWalk3,
    kShellSpin0, kShellSpin1, kShellSpin2, kShellSpin3,
    kEnemyFrameCount
};
inline const Sprite4bpp kEnemies[kEnemyFrameCount] = {
    PR32_SPRITE(ENEMY_goomba_walk0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_goomba_walk1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_goomba_walk2_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_goomba_walk3_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_goomba_flat_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_koopa_walk0_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_walk1_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_walk2_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_walk3_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_shell_spin0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_shell_spin1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_shell_spin2_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_shell_spin3_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
};

enum ItemFrame : uint8_t {
    kItemMushroom = 0, kItemOneUp,
    kItemFireFlower0, kItemFireFlower1,
    kItemFireball0, kItemFireball1,
    kItemCoin0, kItemCoin1, kItemCoin2, kItemCoin3,
    kItemBrickPiece,
    kItemFrameCount
};
inline const Sprite4bpp kItems[kItemFrameCount] = {
    PR32_SPRITE(ITEM_mushroom_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_one_up_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_fire_flower0_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_fire_flower1_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_fireball0_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_fireball1_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_coin0_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_coin1_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_coin2_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_coin3_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_brick_piece_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
};

enum ExtraTileFrame : uint8_t {
    kTileUsedBlock = 0, kTileFlag, kExtraTileFrameCount
};
inline const Sprite4bpp kExtraTiles[kExtraTileFrameCount] = {
    PR32_SPRITE(TILE_used_block_4BPP, TILE_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(TILE_flag_4BPP, TILE_PALETTE_MAPPING, 32, 16),
};

}  // namespace superpixelroot::assets

#endif  // PIXELROOT32_ENABLE_4BPP_SPRITES
