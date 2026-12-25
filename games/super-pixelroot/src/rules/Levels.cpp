#include "rules/Levels.h"

namespace superpixelroot::rules {

namespace ld = level_data;

// ---------------------------------------------------------------------------
// World 1-1: room 0 overworld (211x15), room 1 bonus room (16x15, sub-room)
// ---------------------------------------------------------------------------

namespace {

// SMB1 Coin Heaven: a 15x15 (one-screen) sky sub-room reached by climbing a
// beanstalk above the main room. Only the cloud floor (row 12, cols 0..10), a
// raised cloud (row 9, cols 5..8) and the exit gap (cols 11..14) are solid;
// the scene draws the cloud platforms and the coins (no exported tilemap).
const uint8_t kCoinHeavenSolid[15 * 15] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

const level_data::CoinDef kHeavenCoins11[] = {
    {2, 2, 11}, {2, 3, 11}, {2, 4, 11}, {2, 5, 11}, {2, 6, 11},
    {2, 7, 11}, {2, 8, 11}, {2, 5, 8}, {2, 6, 8}, {2, 7, 8},
};

const level_data::CoinDef kHeavenCoins12[] = {
    {4, 2, 11}, {4, 3, 11}, {4, 4, 11}, {4, 5, 11}, {4, 6, 11},
    {4, 7, 11}, {4, 8, 11}, {4, 5, 8}, {4, 6, 8}, {4, 7, 8},
};

const RoomDef kRooms11[] = {
    {RoomTheme::Overworld, 211, 15, ld::level_1_1::kRoomSolid0, false},
    {RoomTheme::Underground, 16, 15, ld::level_1_1::kRoomSolid1, true},
    {RoomTheme::Athletic, 15, 15, kCoinHeavenSolid, true},
};

const WarpDef kWarps11[] = {
    // Overworld pipe at (57,9), 2 tiles wide: press Down -> drop into the
    // bonus room at column 2.
    {0, WarpTrigger::DownOnPipe, 57, 9, 0, 1, WarpArrival::DropFromTop, 2, 0},
    // Bonus room exit mouth at col 13, rows 11..12: walk right -> emerge on
    // the overworld return pipe (cols 163..164, top row 11).
    {1, WarpTrigger::RightIntoMouth, 13, 11, 2, 0, WarpArrival::EmergeStanding, 164, 11},
    // Beanstalk top in the overworld -> Coin Heaven sub-room (drop in col 2).
    {0, WarpTrigger::VineTop, 0, 0, 0, 2, WarpArrival::DropFromTop, 2, 0},
};

const LevelDef kLevel11 = {
    "1-1",
    kRooms11, 3,
    0, 2, 13,
    ld::level_1_1::kBlocks, ld::level_1_1::kBlockCount,
    ld::level_1_1::kHiddenBlocks, ld::level_1_1::kHiddenBlocksCount,
    ld::level_1_1::kEnemies, ld::level_1_1::kEnemyCount,
    ld::level_1_1::kCoins, ld::level_1_1::kCoinCount,
    kHeavenCoins11, 10,
    ld::level_1_1::kPlatforms, ld::level_1_1::kPlatformCount,
    ld::level_1_1::kTrampolines, ld::level_1_1::kTrampolineCount,
    ld::level_1_1::kLava, ld::level_1_1::kLavaCount,
    ld::level_1_1::kFireBars, ld::level_1_1::kFireBarCount,
    ld::level_1_1::kPodoboos, ld::level_1_1::kPodobooCount,
    ld::level_1_1::kCurrents, ld::level_1_1::kCurrentCount,
    ld::level_1_1::kCorals, ld::level_1_1::kCoralCount,
    ld::level_1_1::kCannons, ld::level_1_1::kCannonCount,
    ld::level_1_1::kTexts, ld::level_1_1::kTextCount,
    kWarps11, 3,
    0, 198, 2, 12, 202, 8,
    false, 80, 2,
    1, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    -1, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 1-2: 0 Start (16x15), 1 Underground (192x15), 2 Coin room (16x15,
// sub-room), 3 End (35x15). Coordinates are room-local tiles.
// ---------------------------------------------------------------------------

const RoomDef kRooms12[] = {
    {RoomTheme::Overworld, 16, 15, ld::level_1_2::kRoomSolid0, false},
    {RoomTheme::Underground, 192, 15, ld::level_1_2::kRoomSolid1, false},
    {RoomTheme::Underground, 16, 15, ld::level_1_2::kRoomSolid2, true},
    {RoomTheme::Overworld, 35, 15, ld::level_1_2::kRoomSolid3, false},
    {RoomTheme::Athletic, 15, 15, kCoinHeavenSolid, true},
};

const WarpDef kWarps12[] = {
    // Start: horizontal pipe A (cols 10..12, rows 11..12), mouth at col 10 ->
    // drop into the underground at column 2.
    {0, WarpTrigger::RightIntoMouth, 10, 11, 2, 1, WarpArrival::DropFromTop, 2, 0},
    // Underground: pipe B (cols 103..104, top row 10) down -> coin room drop.
    {1, WarpTrigger::DownOnPipe, 103, 10, 0, 2, WarpArrival::DropFromTop, 1, 0},
    // Coin room: exit pipe (cols 13..15, rows 11..12), mouth at col 13 ->
    // emerge on underground pipe C (cols 115..116, top row 11).
    {2, WarpTrigger::RightIntoMouth, 13, 11, 2, 1, WarpArrival::EmergeStanding, 116, 11},
    // Underground: pipe D mouth (cols 166..168, rows 8..9) -> emerge on the
    // End room pipe D (cols 3..4, top row 11).
    {1, WarpTrigger::RightIntoMouth, 166, 8, 2, 3, WarpArrival::EmergeStanding, 4, 11},
    // Beanstalk top in the underground -> Coin Heaven sub-room (drop in col 2).
    {1, WarpTrigger::VineTop, 0, 0, 0, 4, WarpArrival::DropFromTop, 2, 0},
};

const LevelDef kLevel12 = {
    "1-2",
    kRooms12, 5,
    // Start room spawn: open ground between the decorative castle (cols 0..4)
    // and pipe A (cols 10..12); col 2 is the castle doorway and is walled in.
    0, 6, 13,
    ld::level_1_2::kBlocks, ld::level_1_2::kBlockCount,
    ld::level_1_2::kHiddenBlocks, ld::level_1_2::kHiddenBlocksCount,
    ld::level_1_2::kEnemies, ld::level_1_2::kEnemyCount,
    ld::level_1_2::kCoins, ld::level_1_2::kCoinCount,
    kHeavenCoins12, 10,
    ld::level_1_2::kPlatforms, ld::level_1_2::kPlatformCount,
    ld::level_1_2::kTrampolines, ld::level_1_2::kTrampolineCount,
    ld::level_1_2::kLava, ld::level_1_2::kLavaCount,
    ld::level_1_2::kFireBars, ld::level_1_2::kFireBarCount,
    ld::level_1_2::kPodoboos, ld::level_1_2::kPodobooCount,
    ld::level_1_2::kCurrents, ld::level_1_2::kCurrentCount,
    ld::level_1_2::kCorals, ld::level_1_2::kCoralCount,
    ld::level_1_2::kCannons, ld::level_1_2::kCannonCount,
    ld::level_1_2::kTexts, ld::level_1_2::kTextCount,
    kWarps12, 5,
    3, 22, 2, 12, 26, 8,
    true, 96, 4,
    1, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    -1, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 1-3: one 164x15 athletic room (MarioWiki NES map + SMB1
// L_GroundArea7/E_GroundArea7). Platforming islands over the sky, 4 lifts,
// one power-up ? block, checkpoint page 4, 300-second timer, flagpole col 152.
// ---------------------------------------------------------------------------

const RoomDef kRooms13[] = {
    {RoomTheme::Athletic, 164, 15, ld::level_1_3::kRoomSolid0, false},
};

const LevelDef kLevel13 = {
    "1-3",
    kRooms13, 1,
    0, 6, 13,
    ld::level_1_3::kBlocks, ld::level_1_3::kBlockCount,
    ld::level_1_3::kHiddenBlocks, ld::level_1_3::kHiddenBlocksCount,
    ld::level_1_3::kEnemies, ld::level_1_3::kEnemyCount,
    ld::level_1_3::kCoins, ld::level_1_3::kCoinCount,
    nullptr, 0,
    ld::level_1_3::kPlatforms, ld::level_1_3::kPlatformCount,
    ld::level_1_3::kTrampolines, ld::level_1_3::kTrampolineCount,
    ld::level_1_3::kLava, ld::level_1_3::kLavaCount,
    ld::level_1_3::kFireBars, ld::level_1_3::kFireBarCount,
    ld::level_1_3::kPodoboos, ld::level_1_3::kPodobooCount,
    ld::level_1_3::kCurrents, ld::level_1_3::kCurrentCount,
    ld::level_1_3::kCorals, ld::level_1_3::kCoralCount,
    ld::level_1_3::kCannons, ld::level_1_3::kCannonCount,
    ld::level_1_3::kTexts, ld::level_1_3::kTextCount,
    nullptr, 0,
    0, 152, 2, 12, 157, 8,
    false, 65, -1,
    1, -1, 0, 0, 0, 0, 0, 0, 0,
    300, -1,
    -1, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 1-4: one 160x15 castle room (MarioWiki NES map + SMB1 L_CastleArea1 /
// E_CastleArea1). Stairs down to lava pits, one power-up ? block, 7 short
// slow fire bars, 6 hidden coin blocks, horizontal lift over the bridge,
// fake Bowser (world 1) on the bridge over lava, axe on the pillar, retainer
// message; 300-second timer, no checkpoint (halfway page 0).
// ---------------------------------------------------------------------------

const RoomDef kRooms14[] = {
    {RoomTheme::Castle, 160, 15, ld::level_1_4::kRoomSolid0, false},
};

const LevelDef kLevel14 = {
    "1-4",
    kRooms14, 1,
    0, 2, 7,
    ld::level_1_4::kBlocks, ld::level_1_4::kBlockCount,
    ld::level_1_4::kHiddenBlocks, ld::level_1_4::kHiddenBlocksCount,
    ld::level_1_4::kEnemies, ld::level_1_4::kEnemyCount,
    ld::level_1_4::kCoins, ld::level_1_4::kCoinCount,
    nullptr, 0,
    ld::level_1_4::kPlatforms, ld::level_1_4::kPlatformCount,
    ld::level_1_4::kTrampolines, ld::level_1_4::kTrampolineCount,
    ld::level_1_4::kLava, ld::level_1_4::kLavaCount,
    ld::level_1_4::kFireBars, ld::level_1_4::kFireBarCount,
    ld::level_1_4::kPodoboos, ld::level_1_4::kPodobooCount,
    ld::level_1_4::kCurrents, ld::level_1_4::kCurrentCount,
    ld::level_1_4::kCorals, ld::level_1_4::kCoralCount,
    ld::level_1_4::kCannons, ld::level_1_4::kCannonCount,
    ld::level_1_4::kTexts, ld::level_1_4::kTextCount,
    nullptr, 0,
    -1, 0, 0, 0, 0, 0,
    false, -1, -1,
    1, 0, 135, 10, 141, 8, 128, 10, 13,
    300, 104,
    -1, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 2-1: room 0 overworld (213x15), room 1 Coin Heaven (80x15, scrolling
// sub-room, athletic theme), room 2 underground bonus (16x15, fixed-camera
// sub-room). SMB1 L_GroundArea9/E_GroundArea9, L_GroundArea12/E_GroundArea12
// and L_UndergroundArea3 page 0. 400-second timer, checkpoint page 6 (col 96),
// flagpole col 200, end castle col 204. The cloud exit returns the hero to
// the main room at page 10 (col 160, x + 40 px).
// ---------------------------------------------------------------------------

const RoomDef kRooms21[] = {
    {RoomTheme::Overworld, 213, 15, ld::level_2_1::kRoomSolid0, false},
    {RoomTheme::Athletic, 80, 15, ld::level_2_1::kRoomSolid1, true},
    {RoomTheme::Underground, 16, 15, ld::level_2_1::kRoomSolid2, true},
};

const WarpDef kWarps21[] = {
    // Main warp pipe at (103,9) (2 tiles wide, 4 tall): press Down -> drop
    // into the underground bonus room at column 2.
    {0, WarpTrigger::DownOnPipe, 103, 9, 0, 2, WarpArrival::DropFromTop, 2, 0},
    // Underground exit mouth at local col 13, rows 11..12: walk right ->
    // emerge on the main return pipe (cols 115..116, top row 11).
    {2, WarpTrigger::RightIntoMouth, 13, 11, 2, 0, WarpArrival::EmergeStanding, 116, 11},
    // Beanstalk above the vine brick at (83,5) -> Coin Heaven (room 1),
    // drop in at column 2.
    {0, WarpTrigger::VineTop, 0, 0, 0, 1, WarpArrival::DropFromTop, 2, 0},
};

const LevelDef kLevel21 = {
    "2-1",
    kRooms21, 3,
    0, 2, 13,
    ld::level_2_1::kBlocks, ld::level_2_1::kBlockCount,
    ld::level_2_1::kHiddenBlocks, ld::level_2_1::kHiddenBlocksCount,
    ld::level_2_1::kEnemies, ld::level_2_1::kEnemyCount,
    ld::level_2_1::kCoins, ld::level_2_1::kCoinCount,
    nullptr, 0,
    ld::level_2_1::kPlatforms, ld::level_2_1::kPlatformCount,
    ld::level_2_1::kTrampolines, ld::level_2_1::kTrampolineCount,
    ld::level_2_1::kLava, ld::level_2_1::kLavaCount,
    ld::level_2_1::kFireBars, ld::level_2_1::kFireBarCount,
    ld::level_2_1::kPodoboos, ld::level_2_1::kPodobooCount,
    ld::level_2_1::kCurrents, ld::level_2_1::kCurrentCount,
    ld::level_2_1::kCorals, ld::level_2_1::kCoralCount,
    ld::level_2_1::kCannons, ld::level_2_1::kCannonCount,
    ld::level_2_1::kTexts, ld::level_2_1::kTextCount,
    kWarps21, 3,
    0, 200, 2, 12, 204, 8,
    false, 96, 1,
    2, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    160, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 2-2: room 0 Start (16x15 Overworld pipe intro copied from 1-2),
// room 1 Water (192x15 Underwater main room, SMB1 L_WaterArea2), room 2
// Ending (32x15 Overworld sub-room, 1-1 cols 176..207 = SMB1 area $25 page
// 11). Three whirlpool currents, 6 Bloopers, 28 coins, water Cheep-cheep
// frenzy from col 80, checkpoint page 5 (col 80), ending flagpole col 22 /
// castle col 26, 400-second timer. The exit water pipe at (189,7..8) reaches
// the ending room's pipe at cols 3..4 (top row 11).
// ---------------------------------------------------------------------------

const RoomDef kRooms22[] = {
    {RoomTheme::Overworld, 16, 15, ld::level_2_2::kRoomSolid0, false},
    {RoomTheme::Underwater, 192, 15, ld::level_2_2::kRoomSolid1, false},
    {RoomTheme::Overworld, 32, 15, ld::level_2_2::kRoomSolid2, true},
};

const WarpDef kWarps22[] = {
    // Start intro pipe mouth (local col 10, rows 11..12): auto-walk right ->
    // drop into the water room at column 2.
    {0, WarpTrigger::RightIntoMouth, 10, 11, 2, 1, WarpArrival::DropFromTop, 2, 0},
    // Water exit pipe at local col 189, rows 7..8: swim right into it ->
    // emerge standing on the ending room's pipe (cols 3..4, top row 11).
    {1, WarpTrigger::RightIntoMouth, 189, 7, 2, 2, WarpArrival::EmergeStanding, 4, 11},
};

const LevelDef kLevel22 = {
    "2-2",
    kRooms22, 3,
    0, 6, 13,
    nullptr, 0,
    nullptr, 0,
    ld::level_2_2::kEnemies, ld::level_2_2::kEnemyCount,
    ld::level_2_2::kCoins, ld::level_2_2::kCoinCount,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    ld::level_2_2::kCurrents, ld::level_2_2::kCurrentCount,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    kWarps22, 2,
    2, 22, 2, 12, 26, 8,
    true, 80, -1,
    2, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    -1, 1, 80, 192,
};

// ---------------------------------------------------------------------------
// World 2-3: one 237x15 athletic sky room (MarioWiki NES map + SMB1
// L_GroundArea8 / E_GroundArea8, area `$27`, header `$90 $11`). Cloud
// scenery, start/end ground, 3 tree ledges, 13 bridges, hard-block
// pillars/steps, start/end castles, one power-up ? block at (102,5), 35
// coins, flagpole col 225, checkpoint page 7 (col 112), 300-second timer.
// Normal mode has no placed enemies (E_GroundArea8 entries are all
// Hard-Mode-only); endless airborne red Cheep-cheeps spawn from col 26 and
// stop at the stone steps at col 197.
// ---------------------------------------------------------------------------

const RoomDef kRooms23[] = {
    {RoomTheme::Athletic, 237, 15, ld::level_2_3::kRoomSolid0, false},
};

const LevelDef kLevel23 = {
    "2-3",
    kRooms23, 1,
    0, 2, 13,
    ld::level_2_3::kBlocks, ld::level_2_3::kBlockCount,
    ld::level_2_3::kHiddenBlocks, ld::level_2_3::kHiddenBlocksCount,
    ld::level_2_3::kEnemies, ld::level_2_3::kEnemyCount,
    ld::level_2_3::kCoins, ld::level_2_3::kCoinCount,
    nullptr, 0,
    ld::level_2_3::kPlatforms, ld::level_2_3::kPlatformCount,
    ld::level_2_3::kTrampolines, ld::level_2_3::kTrampolineCount,
    ld::level_2_3::kLava, ld::level_2_3::kLavaCount,
    ld::level_2_3::kFireBars, ld::level_2_3::kFireBarCount,
    ld::level_2_3::kPodoboos, ld::level_2_3::kPodobooCount,
    ld::level_2_3::kCurrents, ld::level_2_3::kCurrentCount,
    ld::level_2_3::kCorals, ld::level_2_3::kCoralCount,
    ld::level_2_3::kCannons, ld::level_2_3::kCannonCount,
    ld::level_2_3::kTexts, ld::level_2_3::kTextCount,
    nullptr, 0,
    0, 225, 2, 12, 230, 8,
    false, 112, -1,
    2, -1, 0, 0, 0, 0, 0, 0, 0,
    300, -1,
    -1, -1, 0, 0,
    0, 26, 197,
};

// ---------------------------------------------------------------------------
// World 2-4: one 160x15 castle room (MarioWiki NES map + SMB1 L_CastleArea3 /
// E_CastleArea3, shared 2-4/5-4 castle, area `$62`, header `$9b $07`).
// One power-up ? block at (23,3), 6 open-air coins, 4 lava pools (including
// the black pit under the two rope lifts), 2 Podoboos over the first pool,
// 6 short slow fire bars, two small vertical lifts (up at col 85, down at
// col 88) and the horizontal lift above the bridge, fake Bowser (world 2:
// Green Koopa) on the bridge over lava, axe on the pillar, retainer message;
// 300-second timer, no checkpoint.
// ---------------------------------------------------------------------------

const RoomDef kRooms24[] = {
    {RoomTheme::Castle, 160, 15, ld::level_2_4::kRoomSolid0, false},
};

const LevelDef kLevel24 = {
    "2-4",
    kRooms24, 1,
    0, 2, 7,
    ld::level_2_4::kBlocks, ld::level_2_4::kBlockCount,
    ld::level_2_4::kHiddenBlocks, ld::level_2_4::kHiddenBlocksCount,
    ld::level_2_4::kEnemies, ld::level_2_4::kEnemyCount,
    ld::level_2_4::kCoins, ld::level_2_4::kCoinCount,
    nullptr, 0,
    ld::level_2_4::kPlatforms, ld::level_2_4::kPlatformCount,
    ld::level_2_4::kTrampolines, ld::level_2_4::kTrampolineCount,
    ld::level_2_4::kLava, ld::level_2_4::kLavaCount,
    ld::level_2_4::kFireBars, ld::level_2_4::kFireBarCount,
    ld::level_2_4::kPodoboos, ld::level_2_4::kPodobooCount,
    ld::level_2_4::kCurrents, ld::level_2_4::kCurrentCount,
    ld::level_2_4::kCorals, ld::level_2_4::kCoralCount,
    ld::level_2_4::kCannons, ld::level_2_4::kCannonCount,
    ld::level_2_4::kTexts, ld::level_2_4::kTextCount,
    nullptr, 0,
    -1, 0, 0, 0, 0, 0,
    false, -1, -1,
    2, 0, 135, 10, 141, 8, 128, 10, 13,
    300, 98,
    -1, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 3-1: room 0 main (210x15 Overworld), room 1 Coin Heaven (96x15,
// fixed-camera sub-room, black night backdrop), room 2 underground bonus
// (16x15, sub-room, L_UndergroundArea3 page 4). SMB1 L_GroundArea5 /
// E_GroundArea5 + L_GroundArea21 / E_GroundArea21. 400-second timer,
// checkpoint page 6 (col 96), flagpole col 200, end castle col 204. Pipe at
// (38,9) -> bonus; bonus exit -> main pipe cols 67..68 top row 11; vine brick
// at (131,5) -> Coin Heaven; cloud exit returns to main at page 10 (col 160).
// ---------------------------------------------------------------------------

const RoomDef kRooms31[] = {
    {RoomTheme::Overworld, 210, 15, ld::level_3_1::kRoomSolid0, false},
    {RoomTheme::Night, 96, 15, ld::level_3_1::kRoomSolid1, true},
    {RoomTheme::Underground, 16, 15, ld::level_3_1::kRoomSolid2, true},
};

const WarpDef kWarps31[] = {
    // Main warp pipe at (38,9) (2 tiles wide, 4 tall): press Down -> drop
    // into the underground bonus room at column 2.
    {0, WarpTrigger::DownOnPipe, 38, 9, 0, 2, WarpArrival::DropFromTop, 2, 0},
    // Bonus exit mouth at local col 13, rows 11..12: walk right -> emerge
    // on the main return pipe (cols 67..68, top row 11).
    {2, WarpTrigger::RightIntoMouth, 13, 11, 2, 0,
     WarpArrival::EmergeStanding, 68, 11},
    // Beanstalk above the vine brick at (131,5) -> Coin Heaven (room 1),
    // drop in at column 2.
    {0, WarpTrigger::VineTop, 0, 0, 0, 1, WarpArrival::DropFromTop, 2, 0},
};

const LevelDef kLevel31 = {
    "3-1",
    kRooms31, 3,
    0, 2, 13,
    ld::level_3_1::kBlocks, ld::level_3_1::kBlockCount,
    ld::level_3_1::kHiddenBlocks, ld::level_3_1::kHiddenBlocksCount,
    ld::level_3_1::kEnemies, ld::level_3_1::kEnemyCount,
    ld::level_3_1::kCoins, ld::level_3_1::kCoinCount,
    nullptr, 0,
    ld::level_3_1::kPlatforms, ld::level_3_1::kPlatformCount,
    ld::level_3_1::kTrampolines, ld::level_3_1::kTrampolineCount,
    ld::level_3_1::kLava, ld::level_3_1::kLavaCount,
    ld::level_3_1::kFireBars, ld::level_3_1::kFireBarCount,
    ld::level_3_1::kPodoboos, ld::level_3_1::kPodobooCount,
    ld::level_3_1::kCurrents, ld::level_3_1::kCurrentCount,
    ld::level_3_1::kCorals, ld::level_3_1::kCoralCount,
    ld::level_3_1::kCannons, ld::level_3_1::kCannonCount,
    ld::level_3_1::kTexts, ld::level_3_1::kTextCount,
    kWarps31, 3,
    0, 200, 2, 12, 204, 8,
    false, 96, 1,
    3, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    160, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 3-2: one 219x15 night overworld ground room (black backdrop),
// SMB1 L_GroundArea22 / E_GroundArea22. Trees/fences scenery, 3 pits, one
// power-up ? at (60,6), Starman brick (77,5), ten-coin brick (77,9), plain
// brick (126,6), 7 coins, one pipe with a Piranha Plant, 9-col staircase
// capped at 8, flagpole col 209, short castles at 0 and 213, checkpoint page
// 6 (col 96), 300-second timer.
// ---------------------------------------------------------------------------

const RoomDef kRooms32[] = {
    {RoomTheme::Night, 219, 15, ld::level_3_2::kRoomSolid0, false},
};

const LevelDef kLevel32 = {
    "3-2",
    kRooms32, 1,
    0, 2, 13,
    ld::level_3_2::kBlocks, ld::level_3_2::kBlockCount,
    ld::level_3_2::kHiddenBlocks, ld::level_3_2::kHiddenBlocksCount,
    ld::level_3_2::kEnemies, ld::level_3_2::kEnemyCount,
    ld::level_3_2::kCoins, ld::level_3_2::kCoinCount,
    nullptr, 0,
    ld::level_3_2::kPlatforms, ld::level_3_2::kPlatformCount,
    ld::level_3_2::kTrampolines, ld::level_3_2::kTrampolineCount,
    ld::level_3_2::kLava, ld::level_3_2::kLavaCount,
    ld::level_3_2::kFireBars, ld::level_3_2::kFireBarCount,
    ld::level_3_2::kPodoboos, ld::level_3_2::kPodobooCount,
    ld::level_3_2::kCurrents, ld::level_3_2::kCurrentCount,
    ld::level_3_2::kCorals, ld::level_3_2::kCoralCount,
    ld::level_3_2::kCannons, ld::level_3_2::kCannonCount,
    ld::level_3_2::kTexts, ld::level_3_2::kTextCount,
    nullptr, 0,
    0, 209, 2, 12, 213, 8,
    false, 96, -1,
    3, -1, 0, 0, 0, 0, 0, 0, 0,
    300, -1,
    -1, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 3-3: one 163x15 night athletic room (black backdrop), SMB1
// L_GroundArea1 / E_GroundArea1. Start/end ground, 20 tree ledges with tall
// shafts, 22 coins, one power-up ? at (49,3), 6 horizontal lifts, 1 flimsy
// lift, 2 balance pairs with pulleys, 1 Goomba, 5 red Koopas, 1 red
// Paratroopa, short start castle col 0, tall end castle col 156, flagpole
// col 151, checkpoint page 4 (col 65), 300-second timer.
// ---------------------------------------------------------------------------

const RoomDef kRooms33[] = {
    {RoomTheme::Night, 163, 15, ld::level_3_3::kRoomSolid0, false},
};

const LevelDef kLevel33 = {
    "3-3",
    kRooms33, 1,
    0, 2, 13,
    ld::level_3_3::kBlocks, ld::level_3_3::kBlockCount,
    ld::level_3_3::kHiddenBlocks, ld::level_3_3::kHiddenBlocksCount,
    ld::level_3_3::kEnemies, ld::level_3_3::kEnemyCount,
    ld::level_3_3::kCoins, ld::level_3_3::kCoinCount,
    nullptr, 0,
    ld::level_3_3::kPlatforms, ld::level_3_3::kPlatformCount,
    ld::level_3_3::kTrampolines, ld::level_3_3::kTrampolineCount,
    ld::level_3_3::kLava, ld::level_3_3::kLavaCount,
    ld::level_3_3::kFireBars, ld::level_3_3::kFireBarCount,
    ld::level_3_3::kPodoboos, ld::level_3_3::kPodobooCount,
    ld::level_3_3::kCurrents, ld::level_3_3::kCurrentCount,
    ld::level_3_3::kCorals, ld::level_3_3::kCoralCount,
    ld::level_3_3::kCannons, ld::level_3_3::kCannonCount,
    ld::level_3_3::kTexts, ld::level_3_3::kTextCount,
    nullptr, 0,
    0, 151, 2, 12, 156, 8,
    false, 65, -1,
    3, -1, 0, 0, 0, 0, 0, 0, 0,
    300, -1,
    -1, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 3-4: one 160x15 castle room (MarioWiki NES map + SMB1 L_CastleArea4 /
// E_CastleArea4, area `$63`, header `$9b $07`). Three ? blocks at (42..44,9)
// with the middle one a power-up, 3 open coins at (81..83,6), 4 opening pits,
// 6 lava pools, 9 short slow fire bars, 6 Podoboos, horizontal lift at
// (138,6), Bowser's Flame stream from col 103, fake Bowser (world 3: Buzzy
// Beetle) on the bridge over lava, axe on the pillar, retainer message;
// 300-second timer, no checkpoint.
// ---------------------------------------------------------------------------

const RoomDef kRooms34[] = {
    {RoomTheme::Castle, 160, 15, ld::level_3_4::kRoomSolid0, false},
};

const LevelDef kLevel34 = {
    "3-4",
    kRooms34, 1,
    0, 2, 7,
    ld::level_3_4::kBlocks, ld::level_3_4::kBlockCount,
    ld::level_3_4::kHiddenBlocks, ld::level_3_4::kHiddenBlocksCount,
    ld::level_3_4::kEnemies, ld::level_3_4::kEnemyCount,
    ld::level_3_4::kCoins, ld::level_3_4::kCoinCount,
    nullptr, 0,
    ld::level_3_4::kPlatforms, ld::level_3_4::kPlatformCount,
    ld::level_3_4::kTrampolines, ld::level_3_4::kTrampolineCount,
    ld::level_3_4::kLava, ld::level_3_4::kLavaCount,
    ld::level_3_4::kFireBars, ld::level_3_4::kFireBarCount,
    ld::level_3_4::kPodoboos, ld::level_3_4::kPodobooCount,
    ld::level_3_4::kCurrents, ld::level_3_4::kCurrentCount,
    ld::level_3_4::kCorals, ld::level_3_4::kCoralCount,
    ld::level_3_4::kCannons, ld::level_3_4::kCannonCount,
    ld::level_3_4::kTexts, ld::level_3_4::kTextCount,
    nullptr, 0,
    -1, 0, 0, 0, 0, 0,
    false, -1, -1,
    3, 0, 135, 10, 141, 8, 128, 10, 13,
    300, 103,
    -1, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 4-1: room 0 main (240x15 Overworld, SMB1 L_GroundArea3) + room 1
// bonus (16x15 Underground sub-room, L_UndergroundArea3 page 6). 400 s;
// 6 holes; 2 hard pillars (cols 103, 189); 9-col staircase at 208; flagpole
// 225; start castle col 0 (tall) with foreground wall cols 0..6; end castle
// col 229; pipes (21,10),(116,9),(132,9 warp),(163,11); 20 ? (2 power) + 2
// plain bricks + 1 ten-coin brick; hidden 1-Up (92,5); 34 coins; 3 Lakitu +
// 4 Piranha Plants; checkpoint page 6 (col 96).
// ---------------------------------------------------------------------------

const RoomDef kRooms41[] = {
    {RoomTheme::Overworld, 240, 15, ld::level_4_1::kRoomSolid0, false},
    {RoomTheme::Underground, 16, 15, ld::level_4_1::kRoomSolid1, true},
};

const WarpDef kWarps41[] = {
    // Main warp pipe (cols 132..133, top row 9): press Down -> drop into the
    // bonus room at column 2.
    {0, WarpTrigger::DownOnPipe, 132, 9, 0, 1, WarpArrival::DropFromTop, 2, 0},
    // Bonus exit mouth (cols 13..15, rows 11..12): walk right -> emerge on
    // the main return pipe (cols 163..164, top row 11).
    {1, WarpTrigger::RightIntoMouth, 13, 11, 2, 0, WarpArrival::EmergeStanding,
     164, 11},
};

const LevelDef kLevel41 = {
    "4-1",
    kRooms41, 2,
    0, 2, 13,
    ld::level_4_1::kBlocks, ld::level_4_1::kBlockCount,
    ld::level_4_1::kHiddenBlocks, ld::level_4_1::kHiddenBlocksCount,
    ld::level_4_1::kEnemies, ld::level_4_1::kEnemyCount,
    ld::level_4_1::kCoins, ld::level_4_1::kCoinCount,
    nullptr, 0,
    ld::level_4_1::kPlatforms, ld::level_4_1::kPlatformCount,
    ld::level_4_1::kTrampolines, ld::level_4_1::kTrampolineCount,
    ld::level_4_1::kLava, ld::level_4_1::kLavaCount,
    ld::level_4_1::kFireBars, ld::level_4_1::kFireBarCount,
    ld::level_4_1::kPodoboos, ld::level_4_1::kPodobooCount,
    ld::level_4_1::kCurrents, ld::level_4_1::kCurrentCount,
    ld::level_4_1::kCorals, ld::level_4_1::kCoralCount,
    ld::level_4_1::kCannons, ld::level_4_1::kCannonCount,
    ld::level_4_1::kTexts, ld::level_4_1::kTextCount,
    kWarps41, 2,
    0, 225, 2, 12, 229, 8,
    false, 96, -1,
    4, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    -1, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 4-2: room 0 start intro (16x15 Overworld, copied from 1-2), room 1
// main underground (224x15, SMB1 L_UndergroundArea2), room 2 warp zone
// (64x15 Athletic, L_GroundArea16, 8 mushroom ledges + 3 decorative warp
// pipes), room 3 bonus coin room (16x15 Underground sub-room, page 8), room 4
// ending (32x15 Overworld sub-room, 1-1 cols 176..207). 400 s; 7 lifts; 10
// pipes with Piranha Plants; 7 ? + 49 bricks + 4 hidden coin blocks in the
// main, 25 bricks + 1 ten-coin in the bonus; 42 coins; 23 main enemies +
// ending Piranha; checkpoint page 6 (col 96).
// ---------------------------------------------------------------------------

const RoomDef kRooms42[] = {
    {RoomTheme::Overworld, 16, 15, ld::level_4_2::kRoomSolid0, false},
    {RoomTheme::Underground, 224, 15, ld::level_4_2::kRoomSolid1, false},
    {RoomTheme::Athletic, 64, 15, ld::level_4_2::kRoomSolid2, false},
    {RoomTheme::Underground, 16, 15, ld::level_4_2::kRoomSolid3, true},
    {RoomTheme::Overworld, 32, 15, ld::level_4_2::kRoomSolid4, true},
};

const WarpDef kWarps42[] = {
    // Start intro pipe mouth (cols 10..12, rows 11..12): auto-walk right ->
    // drop into the underground at column 2.
    {0, WarpTrigger::RightIntoMouth, 10, 11, 2, 1, WarpArrival::DropFromTop,
     2, 0},
    // Main beanstalk brick (64,5): climb off the top -> warp zone (col 2).
    {1, WarpTrigger::VineTop, 0, 0, 0, 2, WarpArrival::DropFromTop, 2, 0},
    // Main warp pipe (cols 84..85, top row 10): press Down -> bonus room.
    {1, WarpTrigger::DownOnPipe, 84, 10, 0, 3, WarpArrival::DropFromTop, 2, 0},
    // Bonus exit pipe: walk right -> emerge on the raised floor (cols
    // 185..190 row 10) just left of the sideways exit pipe mouth (col 187).
    {3, WarpTrigger::RightIntoMouth, 13, 11, 2, 1, WarpArrival::EmergeStanding,
     186, 10},
    // Main final pipe (cols 214..215, top row 10): press Down -> emerge on
    // the ending room's pipe (cols 3..4, top row 11).
    {1, WarpTrigger::DownOnPipe, 214, 10, 0, 4, WarpArrival::EmergeStanding,
     4, 11},
};

const LevelDef kLevel42 = {
    "4-2",
    kRooms42, 5,
    0, 6, 13,
    ld::level_4_2::kBlocks, ld::level_4_2::kBlockCount,
    ld::level_4_2::kHiddenBlocks, ld::level_4_2::kHiddenBlocksCount,
    ld::level_4_2::kEnemies, ld::level_4_2::kEnemyCount,
    ld::level_4_2::kCoins, ld::level_4_2::kCoinCount,
    nullptr, 0,
    ld::level_4_2::kPlatforms, ld::level_4_2::kPlatformCount,
    ld::level_4_2::kTrampolines, ld::level_4_2::kTrampolineCount,
    ld::level_4_2::kLava, ld::level_4_2::kLavaCount,
    ld::level_4_2::kFireBars, ld::level_4_2::kFireBarCount,
    ld::level_4_2::kPodoboos, ld::level_4_2::kPodobooCount,
    ld::level_4_2::kCurrents, ld::level_4_2::kCurrentCount,
    ld::level_4_2::kCorals, ld::level_4_2::kCoralCount,
    ld::level_4_2::kCannons, ld::level_4_2::kCannonCount,
    ld::level_4_2::kTexts, ld::level_4_2::kTextCount,
    kWarps42, 5,
    4, 22, 2, 12, 26, 8,
    true, 96, -1,
    4, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    -1, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 4-3: one 159x15 athletic room (clouds, MushroomLedge, SMB1
// L_GroundArea13). Start ground cols 0..14, end ground cols 141..158, 20
// mushroom ledges, 4 pulleys (row 2) driving 4 balance pairs + 3 vertical
// lifts, 1 power-up ? at (43,2), 27 coins, 5 red Koopas + 1 red Paratroopa,
// flagpole 147, short start castle col 0, tall end castle col 152 with the
// foreground wall cols 150..158, checkpoint page 4 (col 65), 300-second
// timer.
// ---------------------------------------------------------------------------

const RoomDef kRooms43[] = {
    {RoomTheme::Athletic, 159, 15, ld::level_4_3::kRoomSolid0, false},
};

const LevelDef kLevel43 = {
    "4-3",
    kRooms43, 1,
    0, 2, 13,
    ld::level_4_3::kBlocks, ld::level_4_3::kBlockCount,
    ld::level_4_3::kHiddenBlocks, ld::level_4_3::kHiddenBlocksCount,
    ld::level_4_3::kEnemies, ld::level_4_3::kEnemyCount,
    ld::level_4_3::kCoins, ld::level_4_3::kCoinCount,
    nullptr, 0,
    ld::level_4_3::kPlatforms, ld::level_4_3::kPlatformCount,
    ld::level_4_3::kTrampolines, ld::level_4_3::kTrampolineCount,
    ld::level_4_3::kLava, ld::level_4_3::kLavaCount,
    ld::level_4_3::kFireBars, ld::level_4_3::kFireBarCount,
    ld::level_4_3::kPodoboos, ld::level_4_3::kPodobooCount,
    ld::level_4_3::kCurrents, ld::level_4_3::kCurrentCount,
    ld::level_4_3::kCorals, ld::level_4_3::kCoralCount,
    ld::level_4_3::kCannons, ld::level_4_3::kCannonCount,
    ld::level_4_3::kTexts, ld::level_4_3::kTextCount,
    nullptr, 0,
    0, 147, 2, 12, 152, 8,
    false, 65, -1,
    4, -1, 0, 0, 0, 0, 0, 0, 0,
    300, -1,
    -1, -1, 0, 0,
};

// ---------------------------------------------------------------------------
// World 4-4: one 192x15 castle room (SMB1 L_CastleArea2 / E_CastleArea2, area
// `$61`). The maze fortress with two loop commands (LoopDef): loop 1 at
// col 74 (stand on the row-6 plateau or go back to col 14 / map marker A),
// loop 2 at col 142 (stand on the row-13 tunnel floor or go back to col 81 /
// map marker B). 944 gray brick cells; 1 decorative vertical pipe at (40,10)
// with a Piranha Plant; 5 lava pools (cols 7-8, 11-12, 88-89, 91-94 and
// 160..172 under the bridge); 4 short slow clockwise fire bars at
// (53,6),(60,9),(115,6),(122,10); 1 Podoboo (col 165); Bowser's Flame stream
// from col 132; fake Bowser (world 4: Spiny) at (167,10) on the 13-tile
// bridge cols 160..172 row 10; axe (173,8), chain (172,9), retainer message;
// no blocks, no coins, no checkpoint; 400-second timer.
// ---------------------------------------------------------------------------

const LoopDef kLoops44[] = {
    {0, 74, 6, 14, 10},
    {0, 142, 13, 81, 13},
};

const RoomDef kRooms44[] = {
    {RoomTheme::Castle, 192, 15, ld::level_4_4::kRoomSolid0, false},
};

const LevelDef kLevel44 = {
    "4-4",
    kRooms44, 1,
    0, 2, 7,
    ld::level_4_4::kBlocks, ld::level_4_4::kBlockCount,
    ld::level_4_4::kHiddenBlocks, ld::level_4_4::kHiddenBlocksCount,
    ld::level_4_4::kEnemies, ld::level_4_4::kEnemyCount,
    ld::level_4_4::kCoins, ld::level_4_4::kCoinCount,
    nullptr, 0,
    ld::level_4_4::kPlatforms, ld::level_4_4::kPlatformCount,
    ld::level_4_4::kTrampolines, ld::level_4_4::kTrampolineCount,
    ld::level_4_4::kLava, ld::level_4_4::kLavaCount,
    ld::level_4_4::kFireBars, ld::level_4_4::kFireBarCount,
    ld::level_4_4::kPodoboos, ld::level_4_4::kPodobooCount,
    ld::level_4_4::kCurrents, ld::level_4_4::kCurrentCount,
    ld::level_4_4::kCorals, ld::level_4_4::kCoralCount,
    ld::level_4_4::kCannons, ld::level_4_4::kCannonCount,
    ld::level_4_4::kTexts, ld::level_4_4::kTextCount,
    nullptr, 0,
    -1, 0, 0, 0, 0, 0,
    false, -1, -1,
    4, 0, 167, 10, 173, 8, 160, 10, 13,
    400, 132,
    -1, -1, 0, 0,
    -1, 0, -1,
    kLoops44, 2,
};

// ---------------------------------------------------------------------------
// World 5-1: room 0 main (208x15 Overworld, SMB1 L_GroundArea11) + room 1
// bonus (16x15 Underground sub-room, L_UndergroundArea3 page 8). 300 s;
// 4 holes; 3 Turtle Cannons (111/159/170); 4 pipes with Piranha Plants
// (44,51,156,163); 31 blocks (StarBrick 91,5; 25 plain + ten-coin 14,7 in
// the bonus), hidden 1-Up (148,9); 10 bonus coins; 35 enemies; warp pipe
// (156,7) -> bonus, bonus exit -> main pipe 164 feet 11; flagpole 199,
// castle 203, checkpoint page 6 (col 96).
// ---------------------------------------------------------------------------

const RoomDef kRooms51[] = {
    {RoomTheme::Overworld, 208, 15, ld::level_5_1::kRoomSolid0, false},
    {RoomTheme::Underground, 16, 15, ld::level_5_1::kRoomSolid1, true},
};

const WarpDef kWarps51[] = {
    // Main warp pipe (cols 156..157, top row 7): press Down -> drop into the
    // bonus room at column 2.
    {0, WarpTrigger::DownOnPipe, 156, 7, 0, 1, WarpArrival::DropFromTop, 2, 0},
    // Bonus exit mouth (cols 13..15, rows 11..12): walk right -> emerge on
    // the main return pipe (cols 163..164, top row 11).
    {1, WarpTrigger::RightIntoMouth, 13, 11, 2, 0, WarpArrival::EmergeStanding,
     164, 11},
};

const LevelDef kLevel51 = {
    "5-1",
    kRooms51, 2,
    0, 2, 13,
    ld::level_5_1::kBlocks, ld::level_5_1::kBlockCount,
    ld::level_5_1::kHiddenBlocks, ld::level_5_1::kHiddenBlocksCount,
    ld::level_5_1::kEnemies, ld::level_5_1::kEnemyCount,
    ld::level_5_1::kCoins, ld::level_5_1::kCoinCount,
    nullptr, 0,
    ld::level_5_1::kPlatforms, ld::level_5_1::kPlatformCount,
    ld::level_5_1::kTrampolines, ld::level_5_1::kTrampolineCount,
    ld::level_5_1::kLava, ld::level_5_1::kLavaCount,
    ld::level_5_1::kFireBars, ld::level_5_1::kFireBarCount,
    ld::level_5_1::kPodoboos, ld::level_5_1::kPodobooCount,
    ld::level_5_1::kCurrents, ld::level_5_1::kCurrentCount,
    ld::level_5_1::kCorals, ld::level_5_1::kCoralCount,
    ld::level_5_1::kCannons, ld::level_5_1::kCannonCount,
    ld::level_5_1::kTexts, ld::level_5_1::kTextCount,
    kWarps51, 2,
    0, 199, 2, 12, 203, 8,
    false, 96, -1,
    5, -1, 0, 0, 0, 0, 0, 0, 0,
    300, -1,
    -1, -1, 0, 0,
    -1, 0, -1,
    nullptr, 0,
    -1, 0, -1, false,
};

// ---------------------------------------------------------------------------
// World 5-2: room 0 main (213x15 Overworld, SMB1 L_GroundArea18), room 1
// water (64x15 Underwater sub-room, L_WaterArea1), room 2 Coin Heaven
// (80x15 Athletic sub-room, L_GroundArea12). 400 s; 9 holes; 4 staircases;
// 3 Piranha pipes (55,115,173); 2 cannons (17,107); trampoline (25,11);
// 55 blocks; 73 coins (12 main + 20 water + 41 heaven); 24 enemies (incl.
// 3 water Bloopers); 2 water LargeLiftDown lifts, 1 Coin Heaven RightPlatform;
// 4 currents; warps (55,10)->water, water (62,7)->main 116, vine (85,5)->
// Coin Heaven, cloud exit at col 128; flagpole 200, castle 204, checkpoint
// col 96. D2: the SMB1 DaySnow palette is not modeled (Overworld theme).
// ---------------------------------------------------------------------------

const RoomDef kRooms52[] = {
    {RoomTheme::Overworld, 213, 15, ld::level_5_2::kRoomSolid0, false},
    {RoomTheme::Underwater, 64, 15, ld::level_5_2::kRoomSolid1, true},
    {RoomTheme::Athletic, 80, 15, ld::level_5_2::kRoomSolid2, true},
};

const WarpDef kWarps52[] = {
    // Main warp pipe (cols 55..56, top row 10): press Down -> drop into the
    // water room at column 2.
    {0, WarpTrigger::DownOnPipe, 55, 10, 0, 1, WarpArrival::DropFromTop, 2, 0},
    // Water exit pipe (col 62, rows 7..8): swim right -> emerge on the main
    // return pipe (cols 115..116, top row 11).
    {1, WarpTrigger::RightIntoMouth, 62, 7, 2, 0, WarpArrival::EmergeStanding,
     116, 11},
    // Beanstalk above the vine brick at (85,5) -> Coin Heaven (room 2).
    {0, WarpTrigger::VineTop, 0, 0, 0, 2, WarpArrival::DropFromTop, 2, 0},
};

const LevelDef kLevel52 = {
    "5-2",
    kRooms52, 3,
    0, 2, 13,
    ld::level_5_2::kBlocks, ld::level_5_2::kBlockCount,
    ld::level_5_2::kHiddenBlocks, ld::level_5_2::kHiddenBlocksCount,
    ld::level_5_2::kEnemies, ld::level_5_2::kEnemyCount,
    ld::level_5_2::kCoins, ld::level_5_2::kCoinCount,
    nullptr, 0,
    ld::level_5_2::kPlatforms, ld::level_5_2::kPlatformCount,
    ld::level_5_2::kTrampolines, ld::level_5_2::kTrampolineCount,
    ld::level_5_2::kLava, ld::level_5_2::kLavaCount,
    ld::level_5_2::kFireBars, ld::level_5_2::kFireBarCount,
    ld::level_5_2::kPodoboos, ld::level_5_2::kPodobooCount,
    ld::level_5_2::kCurrents, ld::level_5_2::kCurrentCount,
    ld::level_5_2::kCorals, ld::level_5_2::kCoralCount,
    ld::level_5_2::kCannons, ld::level_5_2::kCannonCount,
    ld::level_5_2::kTexts, ld::level_5_2::kTextCount,
    kWarps52, 3,
    0, 200, 2, 12, 204, 8,
    false, 96, 2,
    5, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    128, 1, 32, -1,
    -1, 0, -1,
    nullptr, 0,
    -1, 0, -1, false,
};

// ---------------------------------------------------------------------------
// World 5-3: one 164x15 Athletic room (SMB1 L_GroundArea7/E_GroundArea7,
// shared with 1-3). 300 s; 17 tree ledges; 1 power ? at (59,10); 23 coins;
// 8 enemies (3 Goomba, 3 red Koopa, 2 red Paratroopa); 4 two-tile lifts
// (SecondaryHardMode width) at (55,6), (86,8), (94,9), (131,6); Bullet Bill
// frenzy from col 18 to the col 141 Stop_Frenzy (secondary hard on);
// flagpole 152, tall castle 157, checkpoint col 65. D3: spawn (2,13).
// ---------------------------------------------------------------------------

const RoomDef kRooms53[] = {
    {RoomTheme::Athletic, 164, 15, ld::level_5_3::kRoomSolid0, false},
};

const LevelDef kLevel53 = {
    "5-3",
    kRooms53, 1,
    0, 2, 13,
    ld::level_5_3::kBlocks, ld::level_5_3::kBlockCount,
    ld::level_5_3::kHiddenBlocks, ld::level_5_3::kHiddenBlocksCount,
    ld::level_5_3::kEnemies, ld::level_5_3::kEnemyCount,
    ld::level_5_3::kCoins, ld::level_5_3::kCoinCount,
    nullptr, 0,
    ld::level_5_3::kPlatforms, ld::level_5_3::kPlatformCount,
    ld::level_5_3::kTrampolines, ld::level_5_3::kTrampolineCount,
    ld::level_5_3::kLava, ld::level_5_3::kLavaCount,
    ld::level_5_3::kFireBars, ld::level_5_3::kFireBarCount,
    ld::level_5_3::kPodoboos, ld::level_5_3::kPodobooCount,
    ld::level_5_3::kCurrents, ld::level_5_3::kCurrentCount,
    ld::level_5_3::kCorals, ld::level_5_3::kCoralCount,
    ld::level_5_3::kCannons, ld::level_5_3::kCannonCount,
    ld::level_5_3::kTexts, ld::level_5_3::kTextCount,
    nullptr, 0,
    0, 152, 2, 12, 157, 8,
    false, 65, -1,
    5, -1, 0, 0, 0, 0, 0, 0, 0,
    300, -1,
    -1, -1, 0, 0,
    -1, 0, -1,
    nullptr, 0,
    0, 18, 141, true,
};

// ---------------------------------------------------------------------------
// World 5-4: one 160x15 Castle room (SMB1 L_CastleArea3/E_CastleArea3, shared
// with 2-4, area `$62`). 300 s; 1 power ? (23,3); 6 coins; 11 hard
// EmptyBlock fire-bar pivots (incl. long slow cw (23,7) and fast cw (103,11));
// all 23 enemy entries load (secondary hard on): 11 fire bars, 6 Podoboos,
// 3 lifts (85 up, 88 down, 138 horizontal), flame stream col 98, fake Bowser
// world 5 = Lakitu at (135,10), bridge 128/10/13, axe (141,8); 4 lava pools;
// chain (140,9) and retainer col 153 stay blank like 2-4/4-4 (D5). No
// checkpoint/flagpole; secondary flame parameters.
// ---------------------------------------------------------------------------

const RoomDef kRooms54[] = {
    {RoomTheme::Castle, 160, 15, ld::level_5_4::kRoomSolid0, false},
};

const LevelDef kLevel54 = {
    "5-4",
    kRooms54, 1,
    0, 2, 7,
    ld::level_5_4::kBlocks, ld::level_5_4::kBlockCount,
    ld::level_5_4::kHiddenBlocks, ld::level_5_4::kHiddenBlocksCount,
    ld::level_5_4::kEnemies, ld::level_5_4::kEnemyCount,
    ld::level_5_4::kCoins, ld::level_5_4::kCoinCount,
    nullptr, 0,
    ld::level_5_4::kPlatforms, ld::level_5_4::kPlatformCount,
    ld::level_5_4::kTrampolines, ld::level_5_4::kTrampolineCount,
    ld::level_5_4::kLava, ld::level_5_4::kLavaCount,
    ld::level_5_4::kFireBars, ld::level_5_4::kFireBarCount,
    ld::level_5_4::kPodoboos, ld::level_5_4::kPodobooCount,
    ld::level_5_4::kCurrents, ld::level_5_4::kCurrentCount,
    ld::level_5_4::kCorals, ld::level_5_4::kCoralCount,
    ld::level_5_4::kCannons, ld::level_5_4::kCannonCount,
    ld::level_5_4::kTexts, ld::level_5_4::kTextCount,
    nullptr, 0,
    -1, 0, 0, 0, 0, 0,
    false, -1, -1,
    5, 0, 135, 10, 141, 8, 128, 10, 13,
    300, 98,
    -1, -1, 0, 0,
    -1, 0, -1,
    nullptr, 0,
    -1, 0, -1, true,
};

// ---------------------------------------------------------------------------
// World 6-1: one 199x15 Night room (SMB1 L_GroundArea15 / E_GroundArea15, area
// `$2e`). 400 s; 31 blocks (4 ?: 3 coin + 1 power, 22 plain bricks, PowerBrick
// (36,5), 2 TenCoinBrick, 2 HiddenCoin (113,5)/(113,9)), hidden 1-Up (90,8);
// 8 open coins; 2 Lakitu + 1 Piranha on the deco pipe (102,10); Lakitu
// Stop_Frenzy at col 184 (D7); flagpole 186, end castle 192, checkpoint 96;
// secondary hard on (D1, world 6). No warps or extra rooms.
// ---------------------------------------------------------------------------

const RoomDef kRooms61[] = {
    {RoomTheme::Night, 199, 15, ld::level_6_1::kRoomSolid0, false},
};

const LevelDef kLevel61 = {
    "6-1",
    kRooms61, 1,
    0, 2, 13,
    ld::level_6_1::kBlocks, ld::level_6_1::kBlockCount,
    ld::level_6_1::kHiddenBlocks, ld::level_6_1::kHiddenBlocksCount,
    ld::level_6_1::kEnemies, ld::level_6_1::kEnemyCount,
    ld::level_6_1::kCoins, ld::level_6_1::kCoinCount,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    0, 186, 2, 12, 192, 8,
    false, 96, -1,
    6, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    -1, -1, 0, 0,
    -1, 0, -1,
    nullptr, 0,
    -1, 0, -1, true, 184,
};

// ---------------------------------------------------------------------------
// World 6-2: five rooms in one 227x30 scene (SMB1 L_GroundArea4 / E_GroundArea4
// area `$23`): main 227x15 Night, bonus1 16x15 Underground (page 8), water
// 64x15 Underwater (L_WaterArea1), Coin Heaven 94x15 Night (L_GroundArea21),
// bonus2 16x15 Underground (page 6). 400 s; 109 blocks (main 47, bonus1 26,
// bonus2 36 incl. its 12 ceiling bricks per D3); 100 open coins (bonus1 10,
// water 20, heaven 52, bonus2 18); 42 enemies (main 39 = 28 Piranha + 11
// stream, water 3 Blooper); 3 platforms (2 water LargeLiftDown 2 tiles, 1
// Coin Heaven RightPlatform 2 tiles maxCol 94); 4 currents; 7 warps;
// coinHeavenRoom 3 / exit col 160; water frenzy room 2 from col 32;
// flagpole 216, castle 220, checkpoint 96; secondary hard on (D1).
// ---------------------------------------------------------------------------

const RoomDef kRooms62[] = {
    {RoomTheme::Night, 227, 15, ld::level_6_2::kRoomSolid0, false},
    {RoomTheme::Underground, 16, 15, ld::level_6_2::kRoomSolid1, true},
    {RoomTheme::Underwater, 64, 15, ld::level_6_2::kRoomSolid2, true},
    {RoomTheme::Night, 94, 15, ld::level_6_2::kRoomSolid3, true},
    {RoomTheme::Underground, 16, 15, ld::level_6_2::kRoomSolid4, true},
};

const WarpDef kWarps62[] = {
    // Main warp pipe (19,9) -> bonus1.
    {0, WarpTrigger::DownOnPipe, 19, 9, 0, 1, WarpArrival::DropFromTop, 2, 0},
    // Bonus1 exit mouth -> main return pipe (35, top row 11, centre 36).
    {1, WarpTrigger::RightIntoMouth, 13, 11, 2, 0, WarpArrival::EmergeStanding,
     36, 11},
    // Main warp pipe (56,8) -> water room.
    {0, WarpTrigger::DownOnPipe, 56, 8, 0, 2, WarpArrival::DropFromTop, 2, 0},
    // Water exit mouth (62,7..8) -> main return pipe 115 (centre 116).
    {2, WarpTrigger::RightIntoMouth, 62, 7, 2, 0, WarpArrival::EmergeStanding,
     116, 11},
    // Beanstalk above the vine brick (81,5) -> Coin Heaven (room 3).
    {0, WarpTrigger::VineTop, 0, 0, 0, 3, WarpArrival::DropFromTop, 2, 0},
    // Main warp pipe (153,10) -> bonus2.
    {0, WarpTrigger::DownOnPipe, 153, 10, 0, 4, WarpArrival::DropFromTop, 2, 0},
    // Bonus2 exit mouth -> main return pipe 179 (centre 180).
    {4, WarpTrigger::RightIntoMouth, 13, 11, 2, 0, WarpArrival::EmergeStanding,
     180, 11},
};

const LevelDef kLevel62 = {
    "6-2",
    kRooms62, 5,
    0, 2, 13,
    ld::level_6_2::kBlocks, ld::level_6_2::kBlockCount,
    ld::level_6_2::kHiddenBlocks, ld::level_6_2::kHiddenBlocksCount,
    ld::level_6_2::kEnemies, ld::level_6_2::kEnemyCount,
    ld::level_6_2::kCoins, ld::level_6_2::kCoinCount,
    nullptr, 0,
    ld::level_6_2::kPlatforms, ld::level_6_2::kPlatformCount,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    ld::level_6_2::kCurrents, ld::level_6_2::kCurrentCount,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    kWarps62, 7,
    0, 216, 2, 12, 220, 8,
    false, 96, 3,
    6, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    160, 2, 32, -1,
    -1, 0, -1,
    nullptr, 0,
    -1, 0, -1, true, -1,
};

// ---------------------------------------------------------------------------
// World 6-3: one 179x15 Night athletic room (SMB1 L_GroundArea14 /
// E_GroundArea14, area `$2d`). 300 s; 21 tree-ledge islands; 1 power ? at
// (55,3); 24 coins; 0 placed enemies; 16 two-tile platforms (2 vertical
// starting up dir -1, 4 horizontal 3-tile windows, 3 balance pairs xOffsetPx 8,
// 4 flimsy); 2 trampolines (38,11)/(116,11); row-13 Bullet Bill frenzy
// 104..137; flagpole 167, tall castle 172, checkpoint 97 (D4); secondary hard
// on (D1). No warps or foreground layer.
// ---------------------------------------------------------------------------

const RoomDef kRooms63[] = {
    {RoomTheme::Night, 179, 15, ld::level_6_3::kRoomSolid0, false},
};

const LevelDef kLevel63 = {
    "6-3",
    kRooms63, 1,
    0, 2, 13,
    ld::level_6_3::kBlocks, ld::level_6_3::kBlockCount,
    ld::level_6_3::kHiddenBlocks, ld::level_6_3::kHiddenBlocksCount,
    ld::level_6_3::kEnemies, ld::level_6_3::kEnemyCount,
    ld::level_6_3::kCoins, ld::level_6_3::kCoinCount,
    nullptr, 0,
    ld::level_6_3::kPlatforms, ld::level_6_3::kPlatformCount,
    ld::level_6_3::kTrampolines, ld::level_6_3::kTrampolineCount,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    0, 167, 2, 12, 172, 8,
    false, 97, -1,
    6, -1, 0, 0, 0, 0, 0, 0, 0,
    300, -1,
    -1, -1, 0, 0,
    -1, 0, -1,
    nullptr, 0,
    0, 104, 137, true, -1,
};

// ---------------------------------------------------------------------------
// World 6-4: one 160x15 Castle room (SMB1 L_CastleArea1 / E_CastleArea1, area
// `$60`, shared with 1-4). 300 s; 999 gray brick cells; 11 hard EmptyBlock
// pivots; 1 power ? (30,6); 6 hidden coin blocks (kBlocks 7); 0 open coins;
// 0 enemies; 4 lava pools; 11 short slow fire bars; 3 Podoboos; 1 horizontal
// lift (138,6); flame stream col 104; fake Bowser world 6 = Bloober (hammers,
// no flame breath) at (135,10); bridge 128/10/13; axe (141,8). No checkpoint,
// flagpole or warps; secondary hard on (D1) loads all 18 E entries.
// ---------------------------------------------------------------------------

const RoomDef kRooms64[] = {
    {RoomTheme::Castle, 160, 15, ld::level_6_4::kRoomSolid0, false},
};

const LevelDef kLevel64 = {
    "6-4",
    kRooms64, 1,
    0, 2, 7,
    ld::level_6_4::kBlocks, ld::level_6_4::kBlockCount,
    ld::level_6_4::kHiddenBlocks, ld::level_6_4::kHiddenBlocksCount,
    ld::level_6_4::kEnemies, ld::level_6_4::kEnemyCount,
    ld::level_6_4::kCoins, ld::level_6_4::kCoinCount,
    nullptr, 0,
    ld::level_6_4::kPlatforms, ld::level_6_4::kPlatformCount,
    nullptr, 0,
    ld::level_6_4::kLava, ld::level_6_4::kLavaCount,
    ld::level_6_4::kFireBars, ld::level_6_4::kFireBarCount,
    ld::level_6_4::kPodoboos, ld::level_6_4::kPodobooCount,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    -1, 0, 0, 0, 0, 0,
    false, -1, -1,
    6, 0, 135, 10, 141, 8, 128, 10, 13,
    300, 104,
    -1, -1, 0, 0,
    -1, 0, -1,
    nullptr, 0,
    -1, 0, -1, true, -1,
};

// ---------------------------------------------------------------------------
// World 7-1: room 0 main (192x15 Overworld, SMB1 L_GroundArea20) + room 1
// underground bonus (16x15 Underground sub-room, L_UndergroundArea3 page 0).
// 400 s; 51 blocks (40 main + 11 bonus) + hidden 1-Up (93,5); 19 bonus coins;
// 15 enemies (10 stream incl. 4 hard-only + 5 Piranha); 13 Turtle Cannons
// (double stacks at 28/56/146); trampoline (151,11); foreground pipe layer;
// warp pipe (93,10) -> bonus, bonus exit mouth -> main pipe 115 (emerge col
// 116 feet row 11); flagpole 179, end castle 183, checkpoint col 96.
// ---------------------------------------------------------------------------

const RoomDef kRooms71[] = {
    {RoomTheme::Overworld, 192, 15, ld::level_7_1::kRoomSolid0, false},
    {RoomTheme::Underground, 16, 15, ld::level_7_1::kRoomSolid1, true},
};

const WarpDef kWarps71[] = {
    // Main warp pipe (cols 93..94, top row 10): press Down -> drop into the
    // underground bonus room at column 2.
    {0, WarpTrigger::DownOnPipe, 93, 10, 0, 1, WarpArrival::DropFromTop, 2, 0},
    // Bonus exit mouth (cols 13..15, rows 11..12): walk right -> emerge on
    // the main return pipe (cols 115..116, top row 11).
    {1, WarpTrigger::RightIntoMouth, 13, 11, 2, 0, WarpArrival::EmergeStanding,
     116, 11},
};

const LevelDef kLevel71 = {
    "7-1",
    kRooms71, 2,
    0, 2, 13,
    ld::level_7_1::kBlocks, ld::level_7_1::kBlockCount,
    ld::level_7_1::kHiddenBlocks, ld::level_7_1::kHiddenBlocksCount,
    ld::level_7_1::kEnemies, ld::level_7_1::kEnemyCount,
    ld::level_7_1::kCoins, ld::level_7_1::kCoinCount,
    nullptr, 0,
    ld::level_7_1::kPlatforms, ld::level_7_1::kPlatformCount,
    ld::level_7_1::kTrampolines, ld::level_7_1::kTrampolineCount,
    ld::level_7_1::kLava, ld::level_7_1::kLavaCount,
    ld::level_7_1::kFireBars, ld::level_7_1::kFireBarCount,
    ld::level_7_1::kPodoboos, ld::level_7_1::kPodobooCount,
    ld::level_7_1::kCurrents, ld::level_7_1::kCurrentCount,
    ld::level_7_1::kCorals, ld::level_7_1::kCoralCount,
    ld::level_7_1::kCannons, ld::level_7_1::kCannonCount,
    ld::level_7_1::kTexts, ld::level_7_1::kTextCount,
    kWarps71, 2,
    0, 179, 2, 12, 183, 8,
    false, 96, -1,
    7, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    -1, -1, 0, 0,
    -1, 0, -1,
    nullptr, 0,
    -1, 0, -1, true, -1,
};

// ---------------------------------------------------------------------------
// World 7-2: same SMB1 streams as 2-2 (area `$29` intro -> `$01` L_WaterArea2
// -> `$25` page 11 ending; D4 reuses the level_2_2 tilemap scene). 400 s; 0
// blocks; 28 coins, 3 currents, 14 enemies (13 effective Bloopers + ending
// Piranha; the raw (1,71,10) never spawns); water Cheep frenzy room 1 cols
// 80..192; intro 16x15, water 192x15, ending 32x15; checkpoint 80, ending
// flagpole 22 / castle 26; secondary hard on (13 Bloopers, 4-Cheep cap,
// 16-tick Blooper steering).
// ---------------------------------------------------------------------------

const RoomDef kRooms72[] = {
    {RoomTheme::Overworld, 16, 15, ld::level_7_2::kRoomSolid0, false},
    {RoomTheme::Underwater, 192, 15, ld::level_7_2::kRoomSolid1, false},
    {RoomTheme::Overworld, 32, 15, ld::level_7_2::kRoomSolid2, true},
};

const WarpDef kWarps72[] = {
    // Intro pipe mouth (local col 10, rows 11..12): auto-walk right -> drop
    // into the water room at column 2.
    {0, WarpTrigger::RightIntoMouth, 10, 11, 2, 1, WarpArrival::DropFromTop, 2, 0},
    // Water exit pipe at local col 189, rows 7..8: swim right -> emerge on
    // the ending room's pipe (cols 3..4, top row 11).
    {1, WarpTrigger::RightIntoMouth, 189, 7, 2, 2, WarpArrival::EmergeStanding, 4, 11},
};

const LevelDef kLevel72 = {
    "7-2",
    kRooms72, 3,
    0, 6, 13,
    nullptr, 0,
    nullptr, 0,
    ld::level_7_2::kEnemies, ld::level_7_2::kEnemyCount,
    ld::level_7_2::kCoins, ld::level_7_2::kCoinCount,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    ld::level_7_2::kCurrents, ld::level_7_2::kCurrentCount,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    kWarps72, 2,
    2, 22, 2, 12, 26, 8,
    true, 80, -1,
    7, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    -1, 1, 80, 192,
    -1, 0, -1,
    nullptr, 0,
    -1, 0, -1, true, -1,
};

// ---------------------------------------------------------------------------
// World 7-3: one 237x15 Athletic room (SMB1 L_GroundArea8 / E_GroundArea8,
// shared with 2-3, area `$27`, header `$90 $11`). 300 s; 1 power `?` at
// (102,5); 35 coins; 7 placed `$4x` enemies (1 green Koopa, 3 red Koopas, 1
// jumping green Paratroopa `$0e` and 2 flying green Paratroopas `$10` =
// ParatroopaGreenFly); airborne red Cheep frenzy 26..197; checkpoint col 112;
// flagpole 225; tall castle 230; foreground wall cols 228..236; no
// warps/platforms/trampolines/pipes; secondary hard on.
// ---------------------------------------------------------------------------

const RoomDef kRooms73[] = {
    {RoomTheme::Athletic, 237, 15, ld::level_7_3::kRoomSolid0, false},
};

const LevelDef kLevel73 = {
    "7-3",
    kRooms73, 1,
    0, 2, 13,
    ld::level_7_3::kBlocks, ld::level_7_3::kBlockCount,
    ld::level_7_3::kHiddenBlocks, ld::level_7_3::kHiddenBlocksCount,
    ld::level_7_3::kEnemies, ld::level_7_3::kEnemyCount,
    ld::level_7_3::kCoins, ld::level_7_3::kCoinCount,
    nullptr, 0,
    ld::level_7_3::kPlatforms, ld::level_7_3::kPlatformCount,
    ld::level_7_3::kTrampolines, ld::level_7_3::kTrampolineCount,
    ld::level_7_3::kLava, ld::level_7_3::kLavaCount,
    ld::level_7_3::kFireBars, ld::level_7_3::kFireBarCount,
    ld::level_7_3::kPodoboos, ld::level_7_3::kPodobooCount,
    ld::level_7_3::kCurrents, ld::level_7_3::kCurrentCount,
    ld::level_7_3::kCorals, ld::level_7_3::kCoralCount,
    ld::level_7_3::kCannons, ld::level_7_3::kCannonCount,
    ld::level_7_3::kTexts, ld::level_7_3::kTextCount,
    nullptr, 0,
    0, 225, 2, 12, 230, 8,
    false, 112, -1,
    7, -1, 0, 0, 0, 0, 0, 0, 0,
    300, -1,
    -1, -1, 0, 0,
    0, 26, 197,
    nullptr, 0,
    -1, 0, -1, true, -1,
};

// ---------------------------------------------------------------------------
// World 7-4: one 224x15 Castle room (SMB1 L_CastleArea5 / E_CastleArea5, area
// `$64`, header `$5b $07`). 400 s; 1113 gray castle brick cells + 1 hard
// EmptyBlock pivot at (103,7); 0 blocks/coins/hidden/enemies; 4 lava pools;
// 1 short slow clockwise fire bar; 2 Podoboos; 2 flimsy lifts at (18,7) and
// (22,8); Bowser's Flame stream from col 182; fake Bowser world 7 = Hammer
// Bro (fakeKind 7: hammers, no breath) at (199,10) on the bridge 192/10/13;
// axe (205,8), chain (204,9) and retainer col 217 blank/meta only. D3: 6 loop
// commands in 2 groups of 3 (`puzzle` 1: bottom/middle/top around marker A
// (28,10); `puzzle` 2: top/middle/top around marker B (96,13)); any miss in
// a group triggers ONE loopback after its 3rd check. No checkpoint, flagpole,
// castle or warps; secondary hard on.
// ---------------------------------------------------------------------------

const LoopDef kLoops74[] = {
    // Puzzle 1 (triggers 47/63/79): feet rows 13 -> 10 -> 6; dest marker A.
    {0, 47, 13, 28, 10, 1},
    {0, 63, 10, 28, 10, 1},
    {0, 79, 6, 28, 10, 1},
    // Puzzle 2 (triggers 111/127/143): feet rows 6 -> 10 -> 6; dest marker B.
    {0, 111, 6, 96, 13, 2},
    {0, 127, 10, 96, 13, 2},
    {0, 143, 6, 96, 13, 2},
};

const RoomDef kRooms74[] = {
    {RoomTheme::Castle, 224, 15, ld::level_7_4::kRoomSolid0, false},
};

const LevelDef kLevel74 = {
    "7-4",
    kRooms74, 1,
    0, 2, 7,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    ld::level_7_4::kPlatforms, ld::level_7_4::kPlatformCount,
    nullptr, 0,
    ld::level_7_4::kLava, ld::level_7_4::kLavaCount,
    ld::level_7_4::kFireBars, ld::level_7_4::kFireBarCount,
    ld::level_7_4::kPodoboos, ld::level_7_4::kPodobooCount,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    -1, 0, 0, 0, 0, 0,
    false, -1, -1,
    7, 0, 199, 10, 205, 8, 192, 10, 13,
    400, 182,
    -1, -1, 0, 0,
    -1, 0, -1,
    kLoops74, 6,
    -1, 0, -1, true, -1,
};

// ---------------------------------------------------------------------------
// World 8-1: main 389x15 Overworld (SMB1 L_GroundArea17, area `$30`, header
// `$92 $31`) + room 1 underground bonus 16x15 sub-room (L_UndergroundArea3
// page 2). 300 s, spawn (2,13), no checkpoint; 38 blocks + hidden 1-Up (80,8);
// 32 coins (15 main + 17 bonus); 62 enemies (50 stream + 12 Piranha); warps:
// pipe (104,9) -> bonus drop col 2, bonus exit mouth (13,11) -> main pipe
// 115/116; flagpole 376, end castle 380; secondary hard on.
// ---------------------------------------------------------------------------

const RoomDef kRooms81[] = {
    {RoomTheme::Overworld, 389, 15, ld::level_8_1::kRoomSolid0, false},
    {RoomTheme::Underground, 16, 15, ld::level_8_1::kRoomSolid1, true},
};

const WarpDef kWarps81[] = {
    // Main warp pipe (cols 104..105, top row 9): press Down -> drop into the
    // underground bonus room at column 2.
    {0, WarpTrigger::DownOnPipe, 104, 9, 0, 1, WarpArrival::DropFromTop, 2, 0},
    // Bonus exit mouth (cols 13..15, rows 11..12): walk right -> emerge on
    // the main return pipe (cols 115..116, top row 11).
    {1, WarpTrigger::RightIntoMouth, 13, 11, 2, 0, WarpArrival::EmergeStanding,
     116, 11},
};

const LevelDef kLevel81 = {
    "8-1",
    kRooms81, 2,
    0, 2, 13,
    ld::level_8_1::kBlocks, 38,
    ld::level_8_1::kHiddenBlocks, 1,
    ld::level_8_1::kEnemies, 62,
    ld::level_8_1::kCoins, 32,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    kWarps81, 2,
    0, 376, 2, 12, 380, 8,
    false, -1, -1,
    8, -1, 0, 0, 0, 0, 0, 0, 0,
    300, -1,
    -1, -1, 0, 0,
    -1, 0, -1,
    nullptr, 0,
    -1, 0, -1, true, -1,
};

// ---------------------------------------------------------------------------
// World 8-2: main 227x15 Overworld (SMB1 L_GroundArea19, area `$32`, header
// `$50 $b1`) + room 1 underground bonus 16x15 sub-room (L_UndergroundArea3
// page 8). 400 s, spawn (2,13), no checkpoint; 71 blocks (45 main + 26 bonus),
// 0 hidden, 23 enemies (all room 0), 10 bonus coins; 10 Turtle Cannons; 1
// trampoline (44,11); warps: pipe (156,9) -> bonus drop col 2, bonus exit
// mouth (13,11) -> main pipe 163/164; flagpole 216, castle 220; Lakitu stop
// 62; secondary hard on.
// ---------------------------------------------------------------------------

const RoomDef kRooms82[] = {
    {RoomTheme::Overworld, 227, 15, ld::level_8_2::kRoomSolid0, false},
    {RoomTheme::Underground, 16, 15, ld::level_8_2::kRoomSolid1, true},
};

const ld::TrampolineDef kTrampolines82[] = {
    {0, 44, 11},
};

const WarpDef kWarps82[] = {
    // Main warp pipe (cols 156..157, top row 9): press Down -> drop into the
    // underground bonus room at column 2.
    {0, WarpTrigger::DownOnPipe, 156, 9, 0, 1, WarpArrival::DropFromTop, 2, 0},
    // Bonus exit mouth (cols 13..15, rows 11..12): walk right -> emerge on
    // the main pipe (cols 163..164, top row 11).
    {1, WarpTrigger::RightIntoMouth, 13, 11, 2, 0, WarpArrival::EmergeStanding,
     164, 11},
};

const LevelDef kLevel82 = {
    "8-2",
    kRooms82, 2,
    0, 2, 13,
    ld::level_8_2::kBlocks, 71,
    ld::level_8_2::kHiddenBlocks, 0,
    ld::level_8_2::kEnemies, 23,
    ld::level_8_2::kCoins, 10,
    nullptr, 0,
    nullptr, 0,
    kTrampolines82, 1,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    ld::level_8_2::kCannons, ld::level_8_2::kCannonCount,
    nullptr, 0,
    kWarps82, 2,
    0, 216, 2, 12, 220, 8,
    false, -1, -1,
    8, -1, 0, 0, 0, 0, 0, 0, 0,
    400, -1,
    -1, -1, 0, 0,
    -1, 0, -1,
    nullptr, 0,
    -1, 0, -1, true, 62,
};

// ---------------------------------------------------------------------------
// World 8-3: one 229x15 Overworld room (SMB1 L_GroundArea2, area `$21`,
// header `$90 $b1`). 300 s, spawn (2,13), no checkpoint; 33 blocks (30 plain
// bricks + PowerBrick (66,5)/(116,5) + TenCoinBrick (190,9)); 0 coins; 14
// enemies (8 Hammer Bro, 1 green Koopa, 2 green Paratroopa, 3 Piranha); 3
// Turtle Cannons; no warps/loops/platforms; flagpole 214, tall castle 222;
// secondary hard on.
// ---------------------------------------------------------------------------

const RoomDef kRooms83[] = {
    {RoomTheme::Overworld, 229, 15, ld::level_8_3::kRoomSolid0, false},
};

const LevelDef kLevel83 = {
    "8-3",
    kRooms83, 1,
    0, 2, 13,
    ld::level_8_3::kBlocks, 33,
    ld::level_8_3::kHiddenBlocks, 0,
    ld::level_8_3::kEnemies, 14,
    ld::level_8_3::kCoins, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    ld::level_8_3::kCannons, ld::level_8_3::kCannonCount,
    nullptr, 0,
    nullptr, 0,
    0, 214, 2, 12, 222, 8,
    false, -1, -1,
    8, -1, 0, 0, 0, 0, 0, 0, 0,
    300, -1,
    -1, -1, 0, 0,
    -1, 0, -1,
    nullptr, 0,
    -1, 0, -1, true, -1,
};

// ---------------------------------------------------------------------------
// World 8-4: main 320x15 Castle room (SMB1 L_CastleArea6, area `$65`, header
// `$5b $06`) + room 1 72x15 Underwater room (L_WaterArea3, area `$02`, header
// `$49 $0f`), both non-sub. 400 s, spawn (2,7), no checkpoint; 1 HiddenCoin
// block (150,9), 0 hidden 1-Up, 0 coins; 29 enemies (25 main incl. 15
// Piranha + 4 water incl. the pipe-B Piranha); 1 HoriPlatform (70,13) over the
// lava pool; 6 lava pools, 5 room-1 fire bars, 1 Podoboo (279,13); 3 immediate
// loop commands at cols 96/176/256; 8 warps (7 main pipes + water side exit);
// real Bowser at (295,10) on bridge 288/10/13, axe (301,8), flame stream 293;
// flying Cheep frenzy 221..234; secondary hard on.
// ---------------------------------------------------------------------------

const LoopDef kLoops84[] = {
    // Page 6/11/16 page-boundary triggers; reqFeetRow 17 is impossible in a
    // 15-row map so each is an immediate loopback (puzzle 0) to the fixed
    // guide-floor destinations (33,13)/(113,13)/(193,13).
    {0, 96, 17, 33, 13, 0},
    {0, 176, 17, 113, 13, 0},
    {0, 256, 17, 193, 13, 0},
};

const RoomDef kRooms84[] = {
    {RoomTheme::Castle, 320, 15, ld::level_8_4::kRoomSolid0, false},
    {RoomTheme::Underwater, 72, 15, ld::level_8_4::kRoomSolid1, false},
};

const WarpDef kWarps84[] = {
    // 7 main vertical pipes (DownOnPipe, x=pipe left, topY=pipe top).
    {0, WarpTrigger::DownOnPipe, 51, 11, 0, 0, WarpArrival::EmergeStanding,
     20, 11},
    {0, WarpTrigger::DownOnPipe, 81, 8, 0, 0, WarpArrival::EmergeStanding,
     116, 11},
    {0, WarpTrigger::DownOnPipe, 132, 11, 0, 0, WarpArrival::EmergeStanding,
     20, 11},
    {0, WarpTrigger::DownOnPipe, 152, 6, 0, 0, WarpArrival::EmergeStanding,
     196, 11},
    {0, WarpTrigger::DownOnPipe, 212, 7, 0, 0, WarpArrival::EmergeStanding,
     20, 11},
    {0, WarpTrigger::DownOnPipe, 228, 8, 0, 1, WarpArrival::EmergeStanding,
     4, 11},
    {0, WarpTrigger::DownOnPipe, 266, 11, 0, 0, WarpArrival::EmergeStanding,
     20, 11},
    // Water room 1 side exit pipe (local x=68, rows 7..8) -> main exit H.
    {1, WarpTrigger::RightIntoMouth, 68, 7, 2, 0, WarpArrival::EmergeStanding,
     260, 11},
};

const LevelDef kLevel84 = {
    "8-4",
    kRooms84, 2,
    0, 2, 7,
    ld::level_8_4::kBlocks, 1,
    ld::level_8_4::kHiddenBlocks, 0,
    ld::level_8_4::kEnemies, 29,
    ld::level_8_4::kCoins, 0,
    nullptr, 0,
    ld::level_8_4::kPlatforms, ld::level_8_4::kPlatformCount,
    nullptr, 0,
    ld::level_8_4::kLava, ld::level_8_4::kLavaCount,
    ld::level_8_4::kFireBars, ld::level_8_4::kFireBarCount,
    ld::level_8_4::kPodoboos, ld::level_8_4::kPodobooCount,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    nullptr, 0,
    kWarps84, 8,
    -1, 0, 0, 0, 0, 0,
    false, -1, -1,
    8, 0, 295, 10, 301, 8, 288, 10, 13,
    400, 293,
    -1, -1, 0, 0,
    0, 221, 234,
    kLoops84, 3,
    -1, 0, -1, true, -1,
};

}  // namespace

const LevelDef& levelDef(LevelId id) {
    switch (id) {
        case LevelId::World12: return kLevel12;
        case LevelId::World13: return kLevel13;
        case LevelId::World14: return kLevel14;
        case LevelId::World21: return kLevel21;
        case LevelId::World22: return kLevel22;
        case LevelId::World23: return kLevel23;
        case LevelId::World24: return kLevel24;
        case LevelId::World31: return kLevel31;
        case LevelId::World32: return kLevel32;
        case LevelId::World33: return kLevel33;
        case LevelId::World34: return kLevel34;
        case LevelId::World41: return kLevel41;
        case LevelId::World42: return kLevel42;
        case LevelId::World43: return kLevel43;
        case LevelId::World44: return kLevel44;
        case LevelId::World51: return kLevel51;
        case LevelId::World52: return kLevel52;
        case LevelId::World53: return kLevel53;
        case LevelId::World54: return kLevel54;
        case LevelId::World61: return kLevel61;
        case LevelId::World62: return kLevel62;
        case LevelId::World63: return kLevel63;
        case LevelId::World64: return kLevel64;
        case LevelId::World71: return kLevel71;
        case LevelId::World72: return kLevel72;
        case LevelId::World73: return kLevel73;
        case LevelId::World74: return kLevel74;
        case LevelId::World81: return kLevel81;
        case LevelId::World82: return kLevel82;
        case LevelId::World83: return kLevel83;
        case LevelId::World84: return kLevel84;
        default: return kLevel11;
    }
}

LevelId nextLevel(LevelId id) {
    switch (id) {
        case LevelId::World11: return LevelId::World12;
        case LevelId::World12: return LevelId::World13;
        case LevelId::World13: return LevelId::World14;
        case LevelId::World14: return LevelId::World21;
        case LevelId::World21: return LevelId::World22;
        case LevelId::World22: return LevelId::World23;
        case LevelId::World23: return LevelId::World24;
        case LevelId::World24: return LevelId::World31;
        case LevelId::World31: return LevelId::World32;
        case LevelId::World32: return LevelId::World33;
        case LevelId::World33: return LevelId::World34;
        case LevelId::World34: return LevelId::World41;
        case LevelId::World41: return LevelId::World42;
        case LevelId::World42: return LevelId::World43;
        case LevelId::World43: return LevelId::World44;
        case LevelId::World44: return LevelId::World51;
        case LevelId::World51: return LevelId::World52;
        case LevelId::World52: return LevelId::World53;
        case LevelId::World53: return LevelId::World54;
        case LevelId::World54: return LevelId::World61;
        case LevelId::World61: return LevelId::World62;
        case LevelId::World62: return LevelId::World63;
        case LevelId::World63: return LevelId::World64;
        case LevelId::World64: return LevelId::World71;
        case LevelId::World71: return LevelId::World72;
        case LevelId::World72: return LevelId::World73;
        case LevelId::World73: return LevelId::World74;
        case LevelId::World74: return LevelId::World81;
        case LevelId::World81: return LevelId::World82;
        case LevelId::World82: return LevelId::World83;
        case LevelId::World83: return LevelId::World84;
        case LevelId::World84: return LevelId::World11;
        default: return LevelId::World11;
    }
}

}  // namespace superpixelroot::rules
