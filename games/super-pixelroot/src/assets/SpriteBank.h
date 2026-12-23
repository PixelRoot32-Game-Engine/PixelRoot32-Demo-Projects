#pragma once

// Sprite descriptors for the compiled PixelRoot32 Sprite Compiler headers.
// Each header is generated from assets_src/sprites/<sheet>/<sheet>.pr32sprite
// by `pr32-sprite-compiler` (see _ref/tools/gen_sprites.py); this file only
// joins the generated 4bpp arrays into engine Sprite4bpp descriptors.
//
// Art style: flat geometric PixelRoot look (see _ref/Super - PixelRoot -
// Style.png and _ref/Player Sprite - Style.png) with cell sizes and general
// proportions taken from the NES reference sheets (_ref/mario adnd luigi.png,
// items.png, enemies.png) -- solid palette fills, crisp stair-step shapes, no
// outlines. Animation frame ranges:
//   small hero : 16x16 cells (NES small-Mario size); idle 2 (blink), walk 4,
//                run 4, skid, jump 4 (takeoff, rise, apex, fall), dead,
//                climb 2
//   big hero   : 16x32 cells (NES big-Mario size, 13-row head); idle 2, walk
//                4, run 4, skid, jump 4, crouch (16 px, bottom-aligned),
//                climb 2
//   enemies    : Goomba walk 4 (waddle + blink) + flat (16x8 art), Koopa walk
//                4 (16x24 art bottom-aligned in a 16x32 cell; feet shuffle,
//                head bob, blink), spinning shell 4 (16x16)
//   items      : mushroom, 1-Up, fire flower 2 (color flash), fireball 4
//                (orange/yellow/white flash), coin spin 4 (8x8 flat yellow
//                square shrinking to a bar), brick debris, Starman star

#include "platforms/PlatformDefaults.h"

#ifdef PIXELROOT32_ENABLE_4BPP_SPRITES

#include <graphics/Renderer.h>
#include <cstdint>

#include "generated/sprites/mario_small_sprites.h"
#include "generated/sprites/mario_big_sprites.h"
#include "generated/sprites/enemies_sprites.h"
#include "generated/sprites/items_sprites.h"
#include "generated/sprites/tiles_extra_sprites.h"
#include "assets/SpritePalette.h"
#include "assets/Font8x8.h"

namespace superpixelroot::assets {

using pixelroot32::graphics::Sprite4bpp;

#define PR32_SPRITE(arr, map, w, h) \
    { reinterpret_cast<const uint8_t*>(arr), (map), (w), (h), 16 }

inline constexpr uint8_t kIdleFrames = 2;
inline constexpr uint8_t kWalkFrames = 4;
inline constexpr uint8_t kRunFrames = 4;
inline constexpr uint8_t kJumpFrames = 4;
inline constexpr uint8_t kClimbFrames = 2;
inline constexpr uint8_t kGoombaWalkFrames = 4;
inline constexpr uint8_t kKoopaWalkFrames = 4;
inline constexpr uint8_t kShellSpinFrames = 4;
inline constexpr uint8_t kCoinSpinFrames = 4;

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
inline const Sprite4bpp kMarioSmall[kSmallFrameCount] = {
    PR32_SPRITE(MARIO_S_idle0_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_idle1_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_walk0_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_walk1_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_walk2_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_walk3_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_run0_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_run1_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_run2_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_run3_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_skid_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_jump0_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_jump1_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_jump2_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_jump3_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_dead_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_climb0_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(MARIO_S_climb1_4BPP, MARIO_S_PALETTE_MAPPING, 16, 16),
};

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
inline const Sprite4bpp kMarioBig[kBigFrameCount] = {
    PR32_SPRITE(MARIO_B_idle0_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_idle1_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_walk0_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_walk1_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_walk2_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_walk3_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_run0_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_run1_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_run2_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_run3_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_skid_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_jump0_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_jump1_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_jump2_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_jump3_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_crouch_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_climb0_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(MARIO_B_climb1_4BPP, MARIO_B_PALETTE_MAPPING, 16, 32),
};

enum EnemyFrame : uint8_t {
    kGoombaWalk0 = 0, kGoombaWalk1, kGoombaWalk2, kGoombaWalk3, kGoombaFlat,
    kKoopaWalk0, kKoopaWalk1, kKoopaWalk2, kKoopaWalk3,
    kShellSpin0, kShellSpin1, kShellSpin2, kShellSpin3,
    kKoopaRedWalk0, kKoopaRedWalk1, kKoopaRedWalk2, kKoopaRedWalk3,
    kShellRed0, kShellRed1, kShellRed2, kShellRed3,
    kPiranhaClosed, kPiranhaOpen,
    kKoopaParaWalk0, kKoopaParaWalk1, kKoopaParaWalk2, kKoopaParaWalk3,
    kKoopaRedParaWalk0, kKoopaRedParaWalk1, kKoopaRedParaWalk2, kKoopaRedParaWalk3,
    kCheepRed0, kCheepRed1, kCheepGray0, kCheepGray1,
    kBlooper0, kBlooper1,
    kBuzzyWalk0, kBuzzyWalk1, kBuzzyShell0, kBuzzyShell1,
    kHammerBroWalk0, kHammerBroWalk1, kHammerBroThrow0, kHammerBroThrow1,
    kSpinyWalk0, kSpinyWalk1, kSpinyEgg0, kSpinyEgg1,
    kLakitu0, kLakitu1,
    kBulletBill,
    kEnemyFrameCount
};
inline const Sprite4bpp kEnemies[kEnemyFrameCount] = {
    PR32_SPRITE(ENEMY_goomba_walk0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_goomba_walk1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_goomba_walk2_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_goomba_walk3_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_goomba_flat_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    // Koopa art is 16x24 (NES size) bottom-aligned in the 16x32 sheet cell.
    PR32_SPRITE(ENEMY_koopa_walk0_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_walk1_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_walk2_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_walk3_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_shell_spin0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_shell_spin1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_shell_spin2_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_shell_spin3_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    // Red Koopa Troopa (ledge turner): same art with red shell colours.
    PR32_SPRITE(ENEMY_koopa_red_walk0_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_red_walk1_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_red_walk2_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_red_walk3_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_shell_red0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_shell_red1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_shell_red2_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_shell_red3_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    // Piranha Plant: 16x24 art bottom-aligned in the 16x32 cell.
    PR32_SPRITE(ENEMY_piranha0_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_piranha1_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    // Koopa Paratroopa (wings): green hops, red hovers; stomp removes wings.
    PR32_SPRITE(ENEMY_koopa_para_walk0_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_para_walk1_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_para_walk2_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_para_walk3_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_red_para_walk0_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_red_para_walk1_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_red_para_walk2_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_koopa_red_para_walk3_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    // Cheep-cheeps (red/gray) and Blooper: 16x16 flat sprites.
    PR32_SPRITE(ENEMY_cheep_red0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_cheep_red1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_cheep_gray0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_cheep_gray1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_blooper0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_blooper1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    // Buzzy Beetle: 16x16 walking frames and its shell.
    PR32_SPRITE(ENEMY_buzzy_walk0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_buzzy_walk1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_buzzy_shell0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_buzzy_shell1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    // Hammer Bro: 16x24 art bottom-aligned in a 16x32 cell; walk 0-1 and
    // throw pose 2-3 (arm raised).
    PR32_SPRITE(ENEMY_hammer_bro0_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_hammer_bro1_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_hammer_bro2_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_hammer_bro3_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    // Spiny walk 0-1 and Spiny Egg 0-1 (16x16), Lakitu normal/throw pose
    // (16x24 art bottom-aligned in a 16x32 cell).
    PR32_SPRITE(ENEMY_spiny_walk0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_spiny_walk1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_spiny_egg0_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_spiny_egg1_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ENEMY_lakitu0_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    PR32_SPRITE(ENEMY_lakitu1_4BPP, ENEMY_PALETTE_MAPPING, 16, 32),
    // Bullet Bill (16x16, faces left; fired by the Turtle Cannon).
    PR32_SPRITE(ENEMY_bullet_bill_4BPP, ENEMY_PALETTE_MAPPING, 16, 16),
};

enum ItemFrame : uint8_t {
    kItemMushroom = 0, kItemOneUp,
    kItemFireFlower0, kItemFireFlower1,
    kItemFireball0, kItemFireball1, kItemFireball2, kItemFireball3,
    kItemCoin0, kItemCoin1, kItemCoin2, kItemCoin3,
    kItemBrickPiece,
    kItemStar,
    kItemFrameCount
};
inline const Sprite4bpp kItems[kItemFrameCount] = {
    PR32_SPRITE(ITEM_mushroom_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_one_up_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_fire_flower0_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_fire_flower1_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_fireball0_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_fireball1_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_fireball2_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_fireball3_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_coin0_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_coin1_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_coin2_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_coin3_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_brick_piece_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
    PR32_SPRITE(ITEM_star_4BPP, ITEM_PALETTE_MAPPING, 16, 16),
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
