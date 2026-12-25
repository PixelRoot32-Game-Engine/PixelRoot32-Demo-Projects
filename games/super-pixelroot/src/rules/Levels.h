#pragma once

#include <cstdint>

#include "assets/level_data.h"

namespace superpixelroot::rules {

/**
 * @file Levels.h
 * @brief Data-driven level definitions (engine-free).
 *
 * Every level is a list of rooms plus object tables and a warp table. The
 * generated geometry/tables live in `src/assets/level_data.h`; the wiring
 * (room themes, sub-room flags, warps, flagpole/castle, start) lives in
 * `Levels.cpp`. Adding a level means adding its generated namespace and one
 * `LevelDef` entry here.
 */

enum class LevelId : uint8_t {
    World11 = 0, World12 = 1, World13 = 2, World14 = 3, World21 = 4,
    World22 = 5, World23 = 6, World24 = 7, World31 = 8, World32 = 9,
    World33 = 10, World34 = 11, World41 = 12, World42 = 13, World43 = 14,
    World44 = 15, World51 = 16, World52 = 17, World53 = 18, World54 = 19,
    World61 = 20, World62 = 21, World63 = 22, World64 = 23,
    World71 = 24, World72 = 25, World73 = 26, World74 = 27,
    World81 = 28, World82 = 29, World83 = 30, World84 = 31,
    Count = 32
};

enum class RoomTheme : uint8_t {
    Overworld = 0, Underground = 1, Athletic = 2, Castle = 3, Underwater = 4,
    /// SMB1 night athletic room (World 3-3 BackgroundColorCtrl 4): black
    /// backdrop, still Ground BGM.
    Night = 5
};

enum class MusicCue : uint8_t {
    None, Stop, Overworld, Underground, Star, Clear, Death, GameOver, Castle,
    Underwater
};

struct RoomDef {
    RoomTheme theme;
    uint16_t width, height;      ///< tiles
    const uint8_t* solid;        ///< width * height, 1 = solid tile
    bool subRoom;                ///< bonus / coin room: saves the main-room state, fixed camera
};

enum class WarpTrigger : uint8_t {
    DownOnPipe = 0,       ///< stand on the top of a 2-tile vertical pipe and press Down
    RightIntoMouth = 1,   ///< walk right into a horizontal pipe mouth rect
    VineTop = 2,          ///< climb a beanstalk above the top of the room
};

enum class WarpArrival : uint8_t {
    DropFromTop = 0,      ///< fall in from above the screen at column `toX`
    EmergeStanding = 1,   ///< appear standing on top of a pipe centred on tile `toX`
};

struct WarpDef {
    uint8_t fromRoom;
    WarpTrigger trigger;
    uint16_t x;           ///< pipe left tile (DownOnPipe) or mouth left tile (RightIntoMouth)
    uint8_t topY;         ///< pipe top row / mouth top row
    uint8_t rows;         ///< mouth height in tiles (RightIntoMouth); 0 for pipes
    uint8_t toRoom;
    WarpArrival arrival;
    uint16_t toX;         ///< drop column (DropFromTop) or pipe centre tile (EmergeStanding)
    uint8_t toFeetY;      ///< feet tile row (EmergeStanding)
};

/// SMB1 loop command (World 4-4 / World 7-4 maze): when the hero crosses the
/// trigger tile column while standing on the surface whose top solid row is
/// `reqFeetRow` (feet within 1.5 px), the check is passed; otherwise it is
/// missed. `puzzle == 0` acts immediately (World 4-4): a miss sends the hero
/// back to `destTileX` standing on `destFeetRow` and reloads the room's
/// blocks/enemies/hazards (SMB1 ExecGameLoopback: four pages back).
///
/// A nonzero `puzzle` groups the entries that share the same value (World 7-4
/// 3-check tallies): each trigger records pass/fail and only the group's LAST
/// entry acts — all entries passed -> reset and continue; any miss -> ONE
/// loopback to the group's shared `destTileX`/`destFeetRow`, then reset.
struct LoopDef {
    uint8_t room;
    uint16_t triggerTileX;
    uint8_t reqFeetRow;
    uint16_t destTileX;
    uint8_t destFeetRow;
    uint8_t puzzle = 0;   ///< 0 = legacy immediate loop; 1..n = group tally
};

struct LevelDef {
    const char* label;                          ///< HUD label, e.g. "1-1"
    const RoomDef* rooms;
    int roomCount;
    uint8_t startRoom;
    uint8_t startTileX;
    uint8_t startFeetY;
    const level_data::BlockDef* blocks;
    int blockCount;
    const level_data::CellDef* hiddenBlocks;
    int hiddenBlockCount;
    const level_data::EnemyDef* enemies;
    int enemyCount;
    const level_data::CoinDef* coins;
    int coinCount;
    /// Coin Heaven sub-room coins (loaded only when that room is entered so
    /// the main-level coin tables stay unchanged).
    const level_data::CoinDef* extraCoins;
    int extraCoinCount;
    const level_data::PlatformDef* platforms;
    int platformCount;
    const level_data::TrampolineDef* trampolines;  ///< SMB1 jumping boards
    int trampolineCount;
    const level_data::LavaDef* lava;               ///< lava pools (castle pits)
    int lavaCount;
    const level_data::FireBarDef* fireBars;        ///< rotating fire bars
    int fireBarCount;
    const level_data::PodobooDef* podoboos;        ///< lava bubble leapers
    int podobooCount;
    const level_data::CurrentDef* currents;        ///< SMB1 whirlpools (water)
    int currentCount;
    const level_data::CoralDef* corals;            ///< underwater coral reefs
    int coralCount;
    const level_data::CannonDef* cannons;         ///< Bullet Bill Turtle Cannons
    int cannonCount;
    const level_data::TextDef* texts;
    int textCount;
    const WarpDef* warps;
    int warpCount;
    int flagRoom;                               ///< -1 when the level has no flagpole
    int flagpoleX, flagpoleTopY, flagpoleBaseY;
    int castleX, castleY;
    /// SMB1 pipe-intro area (World 1-2): the hero auto-walks right into the
    /// side pipe at level start; player input is ignored until the warp.
    bool autoIntro;
    /// SMB1 halfway page (checkpoint) tile column in the main room; -1 = none.
    /// Computed from half the level length, as the NES HalfwayPage table does.
    int checkpointX;
    /// SMB1 Coin Heaven sub-room reached by climbing a beanstalk; -1 = none.
    int coinHeavenRoom;
    /// SMB1 world number 1..8: picks the fake Bowser identity (1-7), the real
    /// Bowser (8), and which attacks are used (hammers in 6-8; flames in 1-5
    /// and 8).
    int world;
    /// Castle boss room: -1 = none. Bowser stands on the bridge over the lava;
    /// touching the axe tile at the right end collapses the bridge right to
    /// left, dropping him into the lava.
    int bossRoom;
    int bossX, bossY;                          ///< spawn column, feet tile row
    int axeX, axeY;                            ///< axe tile
    int bridgeX, bridgeY, bridgeWidth;         ///< bridge span in tiles
    /// SMB1 level time limit in seconds (400 for 1-1/1-2, 300 for 1-3/1-4).
    uint16_t timeLimit;
    /// SMB1 standalone Bowser's Flame (enemy object $15) spawn column in the
    /// boss room, -1 = none: once the screen right + 48 px reaches it, flames
    /// stream in from 32 px past the right edge until Bowser is on screen.
    int flameSpawnX;
    /// SMB1 Coin Heaven cloud exit column (World 2-1 page 10 screen left =
    /// col 160): falling below Coin Heaven drops the hero at this column in
    /// the main room. -1 keeps the 1-1/1-2 behaviour (return on top of the
    /// beanstalk block that grew the vine).
    int coinHeavenExitX;
    /// SMB1 water Cheep-cheep frenzy (World 2-2 area row $0d ids 9/10):
    /// room index, activation column (screen left page, 80) and stop column
    /// (192). `waterFrenzyRoom < 0` disables the spawner.
    int waterFrenzyRoom;
    int waterFrenzyStartX;
    int waterFrenzyStopX;
    /// SMB1 airborne red Cheep-cheep frenzy (World 2-3 `$14` object):
    /// room index, activation column (col 26) and stop column (col 197,
    /// `$18` Stop_Frenzy). `flyingFrenzyRoom < 0` disables the spawner.
    int flyingFrenzyRoom = -1;
    int flyingFrenzyStartX = 0;
    int flyingFrenzyStopX = -1;
    /// SMB1 loop commands (World 4-4 / 7-4 maze): empty for other levels.
    const LoopDef* loops = nullptr;
    int loopCount = 0;
    /// SMB1 Bullet Bill frenzy (World 5-3 `$17` objects): room index,
    /// activation column (camera left page 18) and stop column (the col 141
    /// Stop_Frenzy object). `bulletFrenzyRoom < 0` disables the spawner.
    int bulletFrenzyRoom = -1;
    int bulletFrenzyStartX = 0;
    int bulletFrenzyStopX = -1;
    /// SMB1 SecondaryHardMode forced on for World 5-3/5-4 (world 5 level >= 3)
    /// and every World 6/7/8 level (WorldNumber > 5): flame speeds/cadence, lift
    /// widths, Blooper steering and Cheep-cheep caps take the secondary
    /// parameters even in Normal Mode.
    bool secondaryHardMode = false;
    /// SMB1 Lakitu Stop_Frenzy column (World 6-1 row-13 object id 10 at col
    /// 184): once the screen right edge plus 48 px reaches it, no new Lakitu
    /// spawns or respawns. -1 = no stop.
    int lakituStopX = -1;
};

const LevelDef& levelDef(LevelId id);
LevelId nextLevel(LevelId id);

}  // namespace superpixelroot::rules
