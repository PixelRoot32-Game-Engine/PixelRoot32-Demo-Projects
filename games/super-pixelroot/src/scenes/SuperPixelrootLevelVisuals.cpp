#include "scenes/SuperPixelrootLevelVisuals.h"

#include "generated/tilemaps/superpixelroot_level_1_1.h"
#include "generated/tilemaps/superpixelroot_level_1_2.h"
#include "generated/tilemaps/superpixelroot_level_1_3.h"
#include "generated/tilemaps/superpixelroot_level_1_4.h"
#include "generated/tilemaps/superpixelroot_level_2_1.h"
#include "generated/tilemaps/superpixelroot_level_2_2.h"
#include "generated/tilemaps/superpixelroot_level_2_3.h"
#include "generated/tilemaps/superpixelroot_level_2_4.h"
#include "generated/tilemaps/superpixelroot_level_3_1.h"
#include "generated/tilemaps/superpixelroot_level_3_2.h"
#include "generated/tilemaps/superpixelroot_level_3_3.h"
#include "generated/tilemaps/superpixelroot_level_3_4.h"
#include "generated/tilemaps/superpixelroot_level_4_1.h"
#include "generated/tilemaps/superpixelroot_level_4_2.h"
#include "generated/tilemaps/superpixelroot_level_4_3.h"
#include "generated/tilemaps/superpixelroot_level_4_4.h"
#include "generated/tilemaps/superpixelroot_level_5_1.h"
#include "generated/tilemaps/superpixelroot_level_5_2.h"
#include "generated/tilemaps/superpixelroot_level_5_3.h"
#include "generated/tilemaps/superpixelroot_level_5_4.h"
#include "generated/tilemaps/superpixelroot_level_6_1.h"
#include "generated/tilemaps/superpixelroot_level_6_2.h"
#include "generated/tilemaps/superpixelroot_level_6_3.h"
#include "generated/tilemaps/superpixelroot_level_6_4.h"
#include "generated/tilemaps/superpixelroot_level_7_1.h"
#include "generated/tilemaps/superpixelroot_level_7_3.h"
#include "generated/tilemaps/superpixelroot_level_7_4.h"
#include "generated/tilemaps/superpixelroot_level_8_1.h"
#include "generated/tilemaps/superpixelroot_level_8_2.h"
#include "generated/tilemaps/superpixelroot_level_8_3.h"
#include "generated/tilemaps/superpixelroot_level_8_4.h"

namespace superpixelroot {

static const LevelVisuals kLevelVisuals[] = {
    {
        &level_1_1::background,
        &level_1_1::foreground,
        &level_1_1::SUPERPIXELROOT_LEVEL_1_1_ROOM_LAYER,
        &level_1_1::behavior_layers[0],
        &level_1_1::init,
        211 * 30,
    },
    {
        &level_1_2::background,
        &level_1_2::foreground,
        &level_1_2::SUPERPIXELROOT_LEVEL_1_2_ROOM_LAYER,
        &level_1_2::behavior_layers[0],
        &level_1_2::init,
        192 * 45,
    },
    {
        &level_1_3::background,
        nullptr,
        &level_1_3::SUPERPIXELROOT_LEVEL_1_3_ROOM_LAYER,
        &level_1_3::behavior_layers[0],
        &level_1_3::init,
        164 * 15,
    },
    {
        &level_1_4::background,
        nullptr,
        &level_1_4::SUPERPIXELROOT_LEVEL_1_4_ROOM_LAYER,
        &level_1_4::behavior_layers[0],
        &level_1_4::init,
        160 * 15,
    },
    {
        // World 2-1: main 213x15 + Coin Heaven 80x15 + underground 16x15 in
        // one 213x30 scene; foreground holds the 8 vertical pipes and the
        // underground exit pipe mouth.
        &level_2_1::background,
        &level_2_1::foreground,
        &level_2_1::SUPERPIXELROOT_LEVEL_2_1_ROOM_LAYER,
        &level_2_1::behavior_layers[0],
        &level_2_1::init,
        213 * 30,
    },
    {
        // World 2-2: start intro 16x15 + water 192x15 + ending 32x15 in one
        // 192x30 scene; foreground holds the intro pipe, water exit pipe and
        // ending-room Piranha/arrival pipe.
        &level_2_2::background,
        &level_2_2::foreground,
        &level_2_2::SUPERPIXELROOT_LEVEL_2_2_ROOM_LAYER,
        &level_2_2::behavior_layers[0],
        &level_2_2::init,
        192 * 30,
    },
    {
        // World 2-3: one 237x15 athletic sky room (clouds, tree ledges,
        // bridge rail/deck rows, pillars, staircase, flagpole and castle).
        &level_2_3::background,
        nullptr,
        &level_2_3::SUPERPIXELROOT_LEVEL_2_3_ROOM_LAYER,
        &level_2_3::behavior_layers[0],
        &level_2_3::init,
        237 * 15,
    },
    {
        // World 2-4: one 160x15 castle room (bricks, ? block, coins, rope
        // tiles; lava, lifts, fire bars, Podoboos, Bowser bridge and axe are
        // drawn dynamically by the scene).
        &level_2_4::background,
        nullptr,
        &level_2_4::SUPERPIXELROOT_LEVEL_2_4_ROOM_LAYER,
        &level_2_4::behavior_layers[0],
        &level_2_4::init,
        160 * 15,
    },
    {
        // World 3-1: main 210x15 + Coin Heaven 96x15 + underground bonus
        // 16x15 in one 210x30 scene; foreground holds the 5 vertical pipes
        // and the bonus exit pipe mouth.
        &level_3_1::background,
        &level_3_1::foreground,
        &level_3_1::SUPERPIXELROOT_LEVEL_3_1_ROOM_LAYER,
        &level_3_1::behavior_layers[0],
        &level_3_1::init,
        210 * 30,
    },
    {
        // World 3-2: one 219x15 night overworld ground room; foreground
        // holds the single Piranha pipe at (169,10).
        &level_3_2::background,
        &level_3_2::foreground,
        &level_3_2::SUPERPIXELROOT_LEVEL_3_2_ROOM_LAYER,
        &level_3_2::behavior_layers[0],
        &level_3_2::init,
        219 * 15,
    },
    {
        // World 3-3: one 163x15 night athletic room (tree ledges, pulleys,
        // ? block, coins, flagpole and castles; lifts are drawn dynamically).
        &level_3_3::background,
        nullptr,
        &level_3_3::SUPERPIXELROOT_LEVEL_3_3_ROOM_LAYER,
        &level_3_3::behavior_layers[0],
        &level_3_3::init,
        163 * 15,
    },
    {
        // World 3-4: one 160x15 castle room (bricks, 3 ? blocks, 3 coins;
        // lava, pits, lift, fire bars, Podoboos, bridge and axe drawn
        // dynamically by the scene).
        &level_3_4::background,
        nullptr,
        &level_3_4::SUPERPIXELROOT_LEVEL_3_4_ROOM_LAYER,
        &level_3_4::behavior_layers[0],
        &level_3_4::init,
        160 * 15,
    },
    {
        // World 4-1: main 240x15 + underground bonus 16x15 in one 240x30
        // scene; foreground holds the 4 Piranha pipes and the bonus exit
        // pipe mouth.
        &level_4_1::background,
        &level_4_1::foreground,
        &level_4_1::SUPERPIXELROOT_LEVEL_4_1_ROOM_LAYER,
        &level_4_1::behavior_layers[0],
        &level_4_1::init,
        240 * 30,
    },
    {
        // World 4-2: start intro 16x15 + underground 224x15 + warp zone
        // 64x15 + bonus 16x15 + ending 32x15 in one 224x30 scene; foreground
        // holds the pipes the hero enters.
        &level_4_2::background,
        &level_4_2::foreground,
        &level_4_2::SUPERPIXELROOT_LEVEL_4_2_ROOM_LAYER,
        &level_4_2::behavior_layers[0],
        &level_4_2::init,
        224 * 30,
    },
    {
        // World 4-3: one 159x15 athletic room (mushroom ledges, pulleys,
        // ? block, coins, flagpole, castles and end wall; lifts are drawn
        // dynamically).
        &level_4_3::background,
        nullptr,
        &level_4_3::SUPERPIXELROOT_LEVEL_4_3_ROOM_LAYER,
        &level_4_3::behavior_layers[0],
        &level_4_3::init,
        159 * 15,
    },
    {
        // World 4-4: one 192x15 castle maze room (gray bricks + the deco
        // pipe; lava, fire bars, Podoboos, Bowser bridge/axe drawn
        // dynamically by the scene).
        &level_4_4::background,
        nullptr,
        &level_4_4::SUPERPIXELROOT_LEVEL_4_4_ROOM_LAYER,
        &level_4_4::behavior_layers[0],
        &level_4_4::init,
        192 * 15,
    },
    {
        // World 5-1: main 208x15 + underground bonus 16x15 in one 208x30
        // scene; foreground holds the 4 Piranha pipes and the bonus exit
        // pipe mouth. Cannons, coins/Bullet Bills drawn by the scene.
        &level_5_1::background,
        &level_5_1::foreground,
        &level_5_1::SUPERPIXELROOT_LEVEL_5_1_ROOM_LAYER,
        &level_5_1::behavior_layers[0],
        &level_5_1::init,
        208 * 30,
    },
    {
        // World 5-2: main 213x15 + water 64x15 + Coin Heaven 80x15 in one
        // 213x30 scene; foreground holds the 3 main Piranha pipes and the
        // water exit pipe mouth.
        &level_5_2::background,
        &level_5_2::foreground,
        &level_5_2::SUPERPIXELROOT_LEVEL_5_2_ROOM_LAYER,
        &level_5_2::behavior_layers[0],
        &level_5_2::init,
        213 * 30,
    },
    {
        // World 5-3: one 164x15 athletic room (tree ledges, ? block, coins,
        // flagpole and tall castle; 2-tile lifts and Bullet Bills drawn
        // dynamically).
        &level_5_3::background,
        nullptr,
        &level_5_3::SUPERPIXELROOT_LEVEL_5_3_ROOM_LAYER,
        &level_5_3::behavior_layers[0],
        &level_5_3::init,
        164 * 15,
    },
    {
        // World 5-4: one 160x15 castle room (gray bricks, ? block, 6 coins,
        // ropes; lava, lifts, fire bars, Podoboos, Bowser bridge/axe drawn
        // dynamically by the scene).
        &level_5_4::background,
        nullptr,
        &level_5_4::SUPERPIXELROOT_LEVEL_5_4_ROOM_LAYER,
        &level_5_4::behavior_layers[0],
        &level_5_4::init,
        160 * 15,
    },
    {
        // World 6-1: one 199x15 Night room; foreground holds the single deco
        // pipe at (102,10) with its Piranha Plant.
        &level_6_1::background,
        &level_6_1::foreground,
        &level_6_1::SUPERPIXELROOT_LEVEL_6_1_ROOM_LAYER,
        &level_6_1::behavior_layers[0],
        &level_6_1::init,
        199 * 15,
    },
    {
        // World 6-2: main 227x15 + bonus1/water/Coin Heaven/bonus2 in one
        // 227x30 scene; foreground holds the 28 main Piranha pipes and the 3
        // sub-room exit pipes.
        &level_6_2::background,
        &level_6_2::foreground,
        &level_6_2::SUPERPIXELROOT_LEVEL_6_2_ROOM_LAYER,
        &level_6_2::behavior_layers[0],
        &level_6_2::init,
        227 * 30,
    },
    {
        // World 6-3: one 179x15 Night athletic room (tree ledges, ? block,
        // coins, flagpole/castle; lifts, pulleys, ropes, trampolines and
        // Bullet Bills drawn dynamically by the scene).
        &level_6_3::background,
        nullptr,
        &level_6_3::SUPERPIXELROOT_LEVEL_6_3_ROOM_LAYER,
        &level_6_3::behavior_layers[0],
        &level_6_3::init,
        179 * 15,
    },
    {
        // World 6-4: one 160x15 castle room (gray bricks, ? block, 6 hidden
        // coin blocks; lava, 11 fire bars, 3 Podoboos, lift, bridge/axe,
        // Bowser and retainer drawn dynamically by the scene).
        &level_6_4::background,
        nullptr,
        &level_6_4::SUPERPIXELROOT_LEVEL_6_4_ROOM_LAYER,
        &level_6_4::behavior_layers[0],
        &level_6_4::init,
        160 * 15,
    },
    {
        // World 7-1: main 192x15 Overworld + underground bonus 16x15 in one
        // 192x30 scene; foreground holds the 5 Piranha pipes and the bonus
        // exit pipe mouth. Cannons, coins and Bullet Bills drawn by the scene.
        &level_7_1::background,
        &level_7_1::foreground,
        &level_7_1::SUPERPIXELROOT_LEVEL_7_1_ROOM_LAYER,
        &level_7_1::behavior_layers[0],
        &level_7_1::init,
        192 * 30,
    },
    {
        // World 7-2: identical SMB1 streams to 2-2 (area $29 intro, $01 water,
        // $25 page 11 ending); D4 reuses the existing level_2_2 scene symbols.
        // 14 enemies, water/coin/current tables live in kLevel72.
        &level_2_2::background,
        &level_2_2::foreground,
        &level_2_2::SUPERPIXELROOT_LEVEL_2_2_ROOM_LAYER,
        &level_2_2::behavior_layers[0],
        &level_2_2::init,
        192 * 30,
    },
    {
        // World 7-3: one 237x15 Athletic room (clouds, tree ledges, bridge
        // rail/deck rows, pillars, staircase capped at 8, foreground wall,
        // flagpole and tall castle; flying Paratroopas drawn by the scene).
        &level_7_3::background,
        nullptr,
        &level_7_3::SUPERPIXELROOT_LEVEL_7_3_ROOM_LAYER,
        &level_7_3::behavior_layers[0],
        &level_7_3::init,
        237 * 15,
    },
    {
        // World 7-4: one 224x15 castle room (gray bricks, 1 hard fire-bar
        // pivot; 4 lava pools, 2 flimsy lifts, 1 fire bar, 2 Podoboos, flame
        // stream, 6 grouped loop checks, bridge/axe, Bowser and retainer
        // drawn dynamically by the scene).
        &level_7_4::background,
        nullptr,
        &level_7_4::SUPERPIXELROOT_LEVEL_7_4_ROOM_LAYER,
        &level_7_4::behavior_layers[0],
        &level_7_4::init,
        224 * 15,
    },
    {
        // World 8-1: main 389x15 Overworld + underground bonus 16x15 in one
        // 389x30 scene; foreground holds the 12 main Piranha pipes and the
        // bonus exit pipe mouth. 38 blocks + hidden 1-Up, 32 coins, 62 enemies.
        &level_8_1::background,
        &level_8_1::foreground,
        &level_8_1::SUPERPIXELROOT_LEVEL_8_1_ROOM_LAYER,
        &level_8_1::behavior_layers[0],
        &level_8_1::init,
        389 * 30,
    },
    {
        // World 8-2: main 227x15 Overworld + underground bonus 16x15 in one
        // 227x30 scene; foreground holds the 4 main Piranha pipes and the
        // bonus exit pipe mouth. 71 blocks, 10 cannons, 1 trampoline, 23 enemies.
        &level_8_2::background,
        &level_8_2::foreground,
        &level_8_2::SUPERPIXELROOT_LEVEL_8_2_ROOM_LAYER,
        &level_8_2::behavior_layers[0],
        &level_8_2::init,
        227 * 30,
    },
    {
        // World 8-3: one 229x15 Overworld room (foreground wall, 33 bricks,
        // 3 Piranha pipes, 3 cannons, 14 enemies; cannons drawn by the scene).
        &level_8_3::background,
        &level_8_3::foreground,
        &level_8_3::SUPERPIXELROOT_LEVEL_8_3_ROOM_LAYER,
        &level_8_3::behavior_layers[0],
        &level_8_3::init,
        229 * 15,
    },
    {
        // World 8-4: castle 320x15 + underwater 72x15 in one 392x15 scene;
        // foreground holds the 15 main Piranha pipes, the water deco pipe and
        // the water side exit pipe. 1117+364 bricks, hidden coin (150,9),
        // 6 lava pools, HoriPlatform, Podoboo, flying Cheep frenzy, 5 water
        // fire bars, 3 Bloopers, 3 immediate loops, bridge/axe/Bowser drawn
        // dynamically by the scene.
        &level_8_4::background,
        &level_8_4::foreground,
        &level_8_4::SUPERPIXELROOT_LEVEL_8_4_ROOM_LAYER,
        &level_8_4::behavior_layers[0],
        &level_8_4::init,
        392 * 15,
    },
};

const LevelVisuals& visualsFor(rules::LevelId level) {
    const int idx = static_cast<int>(level);
    if (idx < 0 || idx >= static_cast<int>(sizeof(kLevelVisuals) / sizeof(kLevelVisuals[0]))) {
        return kLevelVisuals[0];
    }
    return kLevelVisuals[idx];
}

}  // namespace superpixelroot
