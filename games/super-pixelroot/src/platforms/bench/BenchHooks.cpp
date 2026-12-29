#ifdef PLATFORM_BENCH

#include "BenchHooks.h"

#include <cstddef>
#include <cstdint>

#include "scenes/SuperPixelrootScene.h"

namespace superpixelroot::platform::bench {

namespace {

using superpixelroot::rules::EnemyType;
using superpixelroot::rules::LevelId;

// One staging action of a world scenario. Only the fields named by `op` are
// read by applyStep().
enum class HookOp : uint8_t {
    Teleport,
    StartRoom,
    StartLevel,
    ClearEnemies,
    GrabAxe,
    AddLava,
    AddEnemy
};

struct HookStep {
    int frame;
    HookOp op;
    float x;
    float y;
    LevelId level;
    int room;
    int a;
    int b;
    int c;
    int d;
    EnemyType enemy;
};

constexpr HookStep teleport(int frame, float x, float y) {
    return HookStep{frame, HookOp::Teleport, x, y, LevelId{}, 0, 0, 0, 0, 0, EnemyType{}};
}

constexpr HookStep startRoom(int frame, LevelId level, int room) {
    return HookStep{frame, HookOp::StartRoom, 0.0f, 0.0f, level, room, 0, 0, 0, 0, EnemyType{}};
}

constexpr HookStep startLevel(int frame, LevelId level) {
    return HookStep{frame, HookOp::StartLevel, 0.0f, 0.0f, level, 0, 0, 0, 0, 0, EnemyType{}};
}

constexpr HookStep clearEnemies(int frame) {
    return HookStep{frame, HookOp::ClearEnemies, 0.0f, 0.0f, LevelId{}, 0, 0, 0, 0, 0, EnemyType{}};
}

constexpr HookStep grabAxe(int frame) {
    return HookStep{frame, HookOp::GrabAxe, 0.0f, 0.0f, LevelId{}, 0, 0, 0, 0, 0, EnemyType{}};
}

constexpr HookStep addLava(int frame, int tx, int row, int w, int h) {
    return HookStep{frame, HookOp::AddLava, 0.0f, 0.0f, LevelId{}, 0, tx, row, w, h, EnemyType{}};
}

constexpr HookStep addEnemy(int frame, EnemyType enemy, int col, int row) {
    return HookStep{frame, HookOp::AddEnemy, 0.0f, 0.0f, LevelId{}, 0, col, row, 0, 0, enemy};
}

// Per-frame staging steps of each world scenario. Each table is sorted by
// frame; every row fires once when the scripted frame matches, in table order.
static constexpr HookStep kHooksW21[] = {
    // Main room before the warp pipe at col 103 (shows the pipes).
    teleport(240, 97.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Underground bonus room: drop in at col 2 and land on the floor.
    startRoom(300, rules::LevelId::World21, 2),
    // Place the hero in the drop gap (cols 11..12) on the floor in
    // front of the exit pipe mouth (col 13).
    teleport(390, 11.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Coin Heaven: drop in at col 2, jump the col 4 hole, run past
    // the coins/lift, then run off the col 62 cloud gap to take the
    // cloud exit.
    startRoom(560, rules::LevelId::World21, 1),
    teleport(800, 60.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW22[] = {
    // Water room after the intro pipe: open start area (coral at 11,
    // floating block at 18).
    teleport(160, 6.0f * 16.0f + 2.0f, 8.0f * 16.0f),
    // First whirlpool pit (cols 66..70) with its pillar pairs and
    // coins.
    teleport(300, 55.0f * 16.0f + 2.0f, 7.0f * 16.0f),
    // Page 5: checkpoint + Cheep-cheep frenzy (camera >= col 80)
    // while the coral/block cluster at cols 82..84 is on screen.
    // Clear the room's Bloopers so the hero survives the spawn window
    // and the capture shows the incoming Cheep-cheeps alone.
    clearEnemies(440),
    teleport(440, 88.0f * 16.0f + 2.0f, 8.0f * 16.0f),
    // Exit water pipe mouth at col 189, rows 7..8: swim right in.
    teleport(760, 189.0f * 16.0f - 14.0f, 9.0f * 16.0f),
    // Ending room: step off the arrival pipe so its Piranha can
    // emerge, with the pipe/staircase in view.
    teleport(800, 8.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Run from the staircase to the flagpole at col 22.
    teleport(850, 17.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW23[] = {
    // First bridge (cols 15..30) on the solid deck row 10.
    teleport(120, 20.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Bridge at cols 85..94 with the pillar pair and coins 97..99.
    teleport(220, 88.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // High bridge (cols 100..104, deck row 9) with the power-up ?
    // block at (102,5) and its coins on screen.
    teleport(300, 99.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Fresh run on the bridge at cols 128..142: the airborne red
    // Cheep-cheep frenzy has been active since the col 26 page.
    startLevel(360, rules::LevelId::World23),
    teleport(360, 137.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // End tree ledge (cols 192..204): camera passes the col 197 stop
    // object so the frenzy ends before the stone steps.
    teleport(560, 204.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // End ground after the staircase, before the flagpole (col 225).
    teleport(620, 218.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW24[] = {
    // Left stepping stone in the first lava pool (Podoboo col 16).
    teleport(110, 19.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Right stepping stone: ? block at (23,3) and Podoboo col 30.
    teleport(200, 28.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Floor before the corridor fire bar at (49,9).
    teleport(280, 44.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Under the hanging fire bar at (55,5).
    teleport(360, 58.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Wall before the rope pit: fire bar (82,6) and both lifts.
    teleport(440, 80.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Edge of the rope pit: lifts on the ropes, fire bar (92,10).
    teleport(520, 83.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Coin chamber: two rows of three coins above the row-13 floor.
    teleport(600, 99.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Bridge wall before the shallow lava pits and the bridge.
    teleport(680, 124.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // On the bridge: Bowser, the bridge and the axe pillar.
    teleport(740, 132.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Touch the axe: bridge collapse, Bowser fall, retainer message,
    // then back to the title (2-4 is the last implemented level).
    grabAxe(746),
};

static constexpr HookStep kHooksW31[] = {
    // Start blocks and the first fence/tree corridor. Clear the room's
    // walkers first so the staged teleports stay deterministic (the
    // enemy table is covered by the host tests and the first 100
    // scripted frames).
    clearEnemies(100),
    teleport(100, 14.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Staircase (73..76) and the bridge over the water pool.
    teleport(180, 72.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Water pillar at (88,9) with the second pool and pillar pair.
    teleport(270, 88.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Brick row 111..121, ? blocks and the two Hammer Bros.
    teleport(360, 108.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Jumping board (126,11), steps 129..131 and the vine brick.
    teleport(460, 124.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Block columns at 150..157.
    teleport(560, 150.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ten-coin brick (167,9) and the pillar pair 174..175: stand to
    // the right of the Paratroopa cluster (165..171) so they walk
    // away.
    teleport(650, 173.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // End staircase 183..191 (capped at 8) and the Koopas: stand on
    // the ground just before the first step (col 183 is a solid
    // staircase column, not a floor tile).
    teleport(740, 181.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Flagpole (col 200) and the short end castle.
    teleport(860, 197.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Underground bonus room: drop in at col 2.
    startRoom(940, rules::LevelId::World31, 2),
    // Coin Heaven: drop in at col 2.
    startRoom(1020, rules::LevelId::World31, 1),
};

static constexpr HookStep kHooksW32[] = {
    // Stone post (49,12), coins and the ? block on the pillar (60).
    // Clear the room's walkers so the staged teleports stay
    // deterministic (the enemy table is covered by the host tests
    // and the first 100 scripted frames).
    clearEnemies(110),
    teleport(110, 57.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Star / ten-coin bricks at 77 with the posts 75 and 79, on the
    // ground right of the pit (cols 80..81) so the Goombas at 74 and
    // the Koopa at 78 stay behind the hero.
    teleport(220, 84.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pit 123..124, brick (126,6) stack and pit 128..129: stand past
    // the pit on the ground right of the Goombas at 122 (the Koopa
    // at 134 walks away to the right).
    teleport(330, 131.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Four coins, the Piranha pipe and the Koopa pair.
    teleport(450, 164.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // End staircase, flagpole (col 209) and short castle.
    teleport(600, 190.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW33[] = {
    // First tree ledge (22..27, row 7). Clear the room's walkers so the
    // staged teleports stay deterministic (the enemy table is covered
    // by the host tests and the first 100 scripted frames).
    clearEnemies(100),
    teleport(100, 22.0f * 16.0f + 2.0f, 7.0f * 16.0f),
    // High ledge (55..58, row 3): the power-up ? block at (49,3),
    // the coin pair at (56..57, 2) and the ledges below are in view.
    teleport(200, 56.0f * 16.0f + 2.0f, 3.0f * 16.0f),
    // Long ledge (65..80, row 13): stand at the right end so the red
    // Koopa at 73 walks away, with the towers and the first pulley
    // in view.
    teleport(300, 78.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // First pulley (82..89, row 2) and balance pair platforms: stand
    // on the left balance platform at (81,6).
    teleport(400, 82.0f * 16.0f + 2.0f, 6.0f * 16.0f),
    // High ledge (104..107, row 5) with the coin pair.
    teleport(500, 105.0f * 16.0f + 2.0f, 5.0f * 16.0f),
    // Long ledge (119..130, row 10): stand at the right end so the
    // two red Koopas walk away, with the second pulley in view.
    teleport(600, 129.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // End ground: second pulley (137..141) and flagpole/castle view.
    teleport(700, 145.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Flagpole (col 151) and the tall end castle.
    teleport(800, 148.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW34[] = {
    // Opening platform (18..20, top row 10) with the fire bar at (19,11).
    teleport(100, 18.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Three ? blocks (42..44, row 9) and the first lava pool.
    teleport(200, 36.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Double fire-bar pillars at 54 and 64.
    teleport(300, 50.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Three coins (81..83, row 6) and the pillar at 80.
    teleport(400, 82.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Podoboo platform (90..95, top row 10) over the pools.
    teleport(500, 92.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Platform 99..101 between the triple lava pools.
    teleport(600, 100.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Bridge wall (118..127, top row 10) before the boss bridge.
    teleport(700, 122.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // On the bridge: Bowser, the bridge, the lift and the axe pillar.
    teleport(800, 132.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Touch the axe: bridge collapse, Bowser fall, retainer message,
    // then back to the title (3-4 is the last implemented level).
    grabAxe(806),
};

static constexpr HookStep kHooksW41[] = {
    // Start wall/castle, pipe 21, ? at 25 and the first hole: clear
    // the room's enemies so the staged teleports stay deterministic
    // (the enemy table is covered by the host tests and the first
    // 100 scripted frames).
    clearEnemies(100),
    teleport(100, 24.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Hole 32..33 and the coin group 41..44.
    teleport(180, 36.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // ? rows at 64..66 (row 5 and row 9).
    teleport(260, 62.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // qrow 90..93 and the hidden 1-Up block at (92,5).
    teleport(340, 88.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pillar 103 and the coin row 105..108.
    teleport(420, 98.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipes 116 and the coin row 119..122.
    teleport(500, 118.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Warp pipe 132 and the coin row 135..138.
    teleport(580, 128.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // ? rows 146..153 with the power-up ? at (148,9).
    teleport(660, 140.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Return pipe 163..164 and the holes 149..150 / 174..176.
    teleport(740, 156.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Underground bonus room (room 1): drop in at column 2.
    startRoom(820, rules::LevelId::World41, 1),
    // Back in the main room on the return pipe.
    startRoom(900, rules::LevelId::World41, 0),
    teleport(900, 166.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Holes 180..181, pillar 189 and the gap 190..191.
    teleport(980, 184.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Staircase 208..216 (capped at 8).
    teleport(1060, 204.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ten-coin brick 220, flagpole 225 and castle 229..233.
    teleport(1140, 220.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Run right into the flagpole.
    teleport(1220, 221.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW42[] = {
    // The auto-walked intro pipe has dropped the hero in the main
    // underground room. Clear the room's enemies so the staged
    // teleports stay deterministic.
    clearEnemies(200),
    teleport(200, 4.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Floor run 21..56, brick rows above and the first Goombas.
    teleport(260, 23.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ten-coin brick 43 and the Goomba group at 46.
    teleport(320, 40.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Brick row 50..56, staircase and the gap 57..62 ahead.
    teleport(380, 54.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // After the gap: vine brick (64,5), lifts and bricks.
    teleport(440, 66.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipes 72 (short) and 78 (tall).
    teleport(500, 74.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Warp pipe 84 and the Buzzy pair.
    teleport(560, 82.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Gaps 105..106 and 109..110, pipe 107.
    teleport(620, 100.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Brick row 119..122, gap 123..128 and the lifts 114/123.
    teleport(680, 120.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipes 131/138/142 and the gap 144..145.
    teleport(740, 135.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Staircase 152..154 and the gap 155..159.
    teleport(800, 148.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Brick row 162..171 with the coins, staircase 173..176.
    teleport(860, 168.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipe 180, gap 183..184 and the raised exit floor 185..190.
    teleport(920, 178.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Sideways exit pipe elbow (cols 187..190) on the raised floor.
    teleport(980, 186.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Warp zone (room 2): drop in at column 2.
    startRoom(1040, rules::LevelId::World42, 2),
    // Hole col 4 and the first warp pipe.
    teleport(1100, 8.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Mushroom ledges 16/19/22/23.
    teleport(1160, 24.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ledge 30 and the staircase 40..48.
    teleport(1220, 36.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Warp pipes 50/54 and the wall cols 62..63.
    teleport(1280, 52.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // The three warp pipes 50/54/58 and the wall cols 62..63.
    teleport(1340, 60.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Bonus coin room (room 3): drop in at column 2.
    startRoom(1400, rules::LevelId::World42, 3),
    // Bonus room bricks and the ten-coin brick (14,7).
    teleport(1460, 5.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ending room (room 4): arrival pipe and staircase.
    startRoom(1520, rules::LevelId::World42, 4),
    clearEnemies(1530),
    // Ending flagpole (col 22) and castle (col 26); run right.
    teleport(1580, 14.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW43[] = {
    // Start ground and the low ledges 16/19/23: clear the enemies
    // so the staged teleports stay deterministic.
    clearEnemies(100),
    teleport(100, 17.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ledge (19,5,5) with the coin row 20..22.
    teleport(180, 21.0f * 16.0f + 2.0f, 5.0f * 16.0f),
    // Ledge (32,4,3): ? block at (43,2) right, ledge 36,12.
    teleport(260, 33.0f * 16.0f + 2.0f, 4.0f * 16.0f),
    // Ledge (39,5,5), ? block (43,2) and the coins 38..40.
    teleport(340, 41.0f * 16.0f + 2.0f, 5.0f * 16.0f),
    // First pulley (49..56) and balance pair A (48,5)/B (55,8).
    teleport(420, 49.0f * 16.0f + 2.0f, 5.0f * 16.0f),
    // Upper ledge (70,3,3) over the vertical lifts 58/62.
    teleport(500, 71.0f * 16.0f + 2.0f, 3.0f * 16.0f),
    // Ledge (65,13,5) with ledges 67/70/72/74 above.
    teleport(580, 68.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Second pulley (81..89) and balance pair A (80,5)/B (88,9).
    teleport(660, 82.0f * 16.0f + 2.0f, 5.0f * 16.0f),
    // Third pulley (92..97) with pair A (91,5)/B (96,9).
    teleport(740, 93.0f * 16.0f + 2.0f, 5.0f * 16.0f),
    // Fourth pulley (103..109) with pair A (102,5)/B (108,9).
    teleport(820, 103.0f * 16.0f + 2.0f, 5.0f * 16.0f),
    // Ledge (113,9,5) with the coin row 113..117.
    teleport(900, 115.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Ledge (130,10,5), the vertical lift 136 and flagpole 147.
    teleport(980, 132.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // End ground: flagpole 147 and the end castle/wall.
    teleport(1060, 143.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW44[] = {
    // Loop 1 pass: stand on the row-6 plateau past the fire bars at
    // col 72 (running right crosses the col-74 trigger while
    // standing on row 6).
    clearEnemies(100),
    teleport(100, 72.0f * 16.0f + 2.0f, 6.0f * 16.0f),
    // Loop 1 fail: the lower corridor at ground row 13; the trigger
    // sends the hero back to the marker A block (col 14, row 10).
    teleport(180, 70.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Re-cross loop 1 on the plateau to re-arm / disarm it.
    teleport(250, 73.0f * 16.0f + 2.0f, 6.0f * 16.0f),
    // Loop 2 pass: the tunnel floor at ground row 13, heading right
    // along cols 96..143.
    teleport(360, 139.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Re-arm loop 2 by stepping back left of the col-142 trigger on
    // the middle walkway (row 10).
    teleport(440, 140.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Loop 2 fail: the middle walkway at row 10; the trigger sends
    // the hero back to the marker B ground (col 81, row 13).
    teleport(446, 142.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Re-cross loop 2 on the tunnel floor.
    teleport(500, 142.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Boss room: the block (158..159, row 10) before the bridge.
    teleport(560, 158.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Touch the axe: bridge collapse, Bowser fall, retainer message,
    // then WORLD 5-1 card.
    grabAxe(660),
};

static constexpr HookStep kHooksW51[] = {
    // Start view: short castle, pipes 44/51 ahead. Clear the room's
    // enemies so the staged teleports stay deterministic.
    clearEnemies(100),
    teleport(100, 2.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipes 44 with Piranha, hole 49..50 and the second pipe 51.
    teleport(180, 47.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Brick row 90..92 (StarBrick 91), hard row 89..93 + pillar 89,
    // hole 92..95.
    teleport(260, 84.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Cannon 111, hole 114..115, hard column 116.
    teleport(340, 108.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Hard column 147, bricks 149/150, hole 152..154.
    teleport(420, 145.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Warp pipe 156 (row 7) over the hard shelf 156..157 row 9,
    // cannon 159.
    teleport(500, 151.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Bonus room (room 1): coins rows 5..6, bricks, ten-coin 14,7,
    // exit pipe.
    startRoom(580, rules::LevelId::World51, 1),
    // Back in the main room: return pipe 163..164 and cannon 170.
    startRoom(660, rules::LevelId::World51, 0),
    clearEnemies(660),
    teleport(660, 166.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Stairs 182..186, Paratroopa 182 (feet row 9), pillar 189..190.
    teleport(740, 187.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Floating pillar 189..190 and flagpole 199.
    teleport(820, 192.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Run right into the flagpole at col 199.
    teleport(900, 195.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW52[] = {
    // Start/short castle/staircase 12..15 + cannon 17: clear the
    // room's enemies so the staged teleports stay deterministic.
    clearEnemies(100),
    teleport(100, 2.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Bricks 29..34, jumpspring 25, hole 26..28.
    teleport(160, 22.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    teleport(220, 30.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Staircase 44..47 and pillar pair 48..49.
    teleport(280, 42.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipe 55 (warp pipe), staircase 62..65, hole 66..67 and pillars
    // 68..70 at the right edge.
    teleport(340, 61.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Checkpoint 96 and cannon 107.
    teleport(400, 100.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Coin Heaven drop col 128, hole 127..128 and pillar 129.
    teleport(460, 130.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Staircase 183..184, hole 185 and pillars 186..190.
    teleport(520, 181.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Run right into the flagpole at col 200.
    teleport(580, 196.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Water room (room 1): drop in at col 2; clear the 3 Bloopers.
    startRoom(660, rules::LevelId::World52, 1),
    clearEnemies(660),
    // Coral / water blocks around cols 12..20.
    teleport(720, 17.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Whirlpool 21..25 + LargeLiftDown lift A at cols 22..25, pillar
    // 26..27 and lift B at cols 28..31.
    teleport(780, 21.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    teleport(840, 34.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Coins and water blocks at cols 48..53.
    teleport(900, 48.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Exit pipe body at col 62 rows 7..8 and the coin blocks behind.
    teleport(960, 56.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Exit water pipe mouth (col 62, rows 7..8): swim right in.
    teleport(1020, 62.0f * 16.0f - 14.0f, 9.0f * 16.0f),
    // Coin Heaven (room 2): drop in at col 2.
    startRoom(1100, rules::LevelId::World52, 2),
    // Cloud floor after the col 4 hole; coins rows 5..6 above.
    teleport(1160, 6.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // RightPlatform at (16..18, row 10), coin row 6 cols 15..30.
    teleport(1220, 18.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Coin row 5 cols 36..51.
    teleport(1280, 36.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Cloud end cols 56..61; coins row 5 end + row 12 cols 69..71.
    teleport(1340, 56.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Run right off the col 62 cloud gap into the main-room exit.
    teleport(1400, 56.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW53[] = {
    // Start ground (cols 0..15), short castle, gap at 16; clear the
    // room's enemies so the staged teleports stay deterministic.
    clearEnemies(100),
    teleport(100, 12.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ledge (18..21, row 12).
    clearEnemies(180),
    teleport(180, 19.0f * 16.0f + 2.0f, 12.0f * 16.0f),
    // Ledge (26..30, row 5) above (24..31, row 9), coins 27..29 row 4.
    clearEnemies(260),
    teleport(260, 27.0f * 16.0f + 2.0f, 5.0f * 16.0f),
    // Ledge (35..39, row 8), coins 37/38 row 2, ledge (32..34, 12).
    clearEnemies(340),
    teleport(340, 36.0f * 16.0f + 2.0f, 8.0f * 16.0f),
    // Tall ledge (40..46, row 4), coins 50/51 row 6.
    clearEnemies(420),
    teleport(420, 41.0f * 16.0f + 2.0f, 4.0f * 16.0f),
    // Ledge (59..63, 13), ? block (59,10), ledge (60..63, 5), coins
    // 60..63 row 4, lift 55..56.
    clearEnemies(500),
    teleport(500, 60.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Checkpoint col 65, ledge (65..69, 13), ledges (70..72, 9),
    // (76..81, 6).
    clearEnemies(580),
    teleport(580, 66.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ledge (76..81, 6); camera reaches the second $17 page; lift 86.
    clearEnemies(660),
    teleport(660, 78.0f * 16.0f + 2.0f, 6.0f * 16.0f),
    // Ledge (98..101, 11); lift (94,9), coins (93..98, 4).
    clearEnemies(740),
    teleport(740, 99.0f * 16.0f + 2.0f, 11.0f * 16.0f),
    // Ledge (104..111, 7), red Koopa 110, Paratroopa 114, ledge
    // (113..115, 13), coins row 12.
    clearEnemies(820),
    teleport(820, 106.0f * 16.0f + 2.0f, 7.0f * 16.0f),
    // Ledges (116..119, 9) and (122..125, 9), coins 120/121 row 5,
    // lift (131, 6).
    clearEnemies(900),
    teleport(900, 123.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // End ground (129..163), red Koopa 133, staircase 138..143.
    clearEnemies(980),
    teleport(980, 134.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Flagpole 152, tall castle 157..161, wall 155..163.
    clearEnemies(1060),
    teleport(1060, 149.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW54[] = {
    // Left stepping stone in the first lava pool (Podoboos 16/20/30,
    // long bar at (23,7) starts four columns right).
    teleport(110, 19.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Right stepping stone (23,3 ? block, long bar behind).
    teleport(200, 28.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Corridor platform before the bar at (49,9).
    teleport(280, 44.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Below the hanging bar (55,5); bar (55,13) below the platform.
    teleport(360, 58.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Wall before the rope pit: bar (82,6) and both lifts.
    teleport(440, 80.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Pit edge: lifts 85/88, bar (92,10).
    teleport(520, 83.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Coin chamber: fast bar (103,11) overlaps coin (103,12).
    teleport(600, 99.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Shallow pools 109..110 and 113..114 with their Podoboos and
    // the wall block 111..112.
    teleport(680, 106.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // On the bridge: Bowser (Lakitu), bridge, lift (138,6) and the
    // axe at (141,8).
    teleport(740, 133.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Touch the axe: bridge collapse, Bowser fall, retainer message,
    // then the title (session unlock kept).
    grabAxe(746),
};

static constexpr HookStep kHooksW61[] = {
    // Start view: tall castle, foreground wall 5/6, ground 0..19.
    // Clear the room's enemies so the staged teleports stay
    // deterministic.
    clearEnemies(100),
    teleport(100, 2.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // ? blocks 16/17 row 9, hard stone steps 26..37, hole 20..21
    // behind.
    teleport(180, 24.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Power brick (36,5) + brick (37,5), bricks 41/42 + TenCoin 43.
    teleport(260, 37.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Big hill 48..52, hole 57..58 ahead.
    teleport(340, 47.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Coins 62..64 row 9, staircase 69..73.
    teleport(420, 62.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Columns 84..89, brick rows 90..92,6 / 92..94,10, hidden 1-Up
    // (90,8), hole 93..95.
    teleport(500, 79.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Checkpoint 96, pipe 102 with Piranha, coins 105..107 row 8.
    teleport(580, 97.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Second Lakitu entry 112, hidden coin blocks (113,5)/(113,9),
    // small hill 112..114, staircase 122..126.
    teleport(660, 112.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Landing 134..135, hole 127..133 with bricks 127..134,
    // staircase 143..148.
    teleport(740, 135.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Small hill 160..162, hole 164..166.
    teleport(820, 158.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Staircase 169..173, hole 174..175.
    teleport(900, 167.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pillars 176..177, flagpole 186, end castle 192..196.
    teleport(980, 180.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Run right into the flagpole at col 186.
    teleport(1060, 183.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW62[] = {
    // Main room start: short castle, bricks 10..12, pipe 19 (Piranha).
    // Clear the room's enemies so the staged teleports stay
    // deterministic.
    clearEnemies(100),
    teleport(100, 2.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipes 28/32/35/37, floating pipe 32 on the hard row 8.
    teleport(180, 30.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipe 46, brick 51 + PowerBrick 52, warp pipe 56.
    teleport(260, 44.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipe 62 on the hard row 9, bricks 67..71, pipes 67/74.
    teleport(340, 60.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Bricks 77..81 + VineBrick 81, hidden coin 82, pipes 80/84/87.
    teleport(420, 84.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Checkpoint 96 + CHECK POINT hill, pipes 94/102/105.
    teleport(500, 96.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Return pipe 115, bricks 119..127, hole 123..128.
    teleport(580, 116.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipes 131/135, bricks 138/139 + StarBrick 140, holes 141/143.
    teleport(660, 132.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Bricks 144..146, stairs 149..151, hole 152, warp pipe 153.
    teleport(740, 146.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Hard 156/157, bricks 160..162, pipes 167/174, return pipe 179.
    teleport(820, 156.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipes 181/183, stairs 199/200, pipe 201, stone 203..207.
    teleport(900, 184.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Flagpole 216, end castle 220..224.
    teleport(980, 208.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Bonus1 (room 1): bricks, ten-coin 14,7, exit pipe mouth.
    startRoom(1060, rules::LevelId::World62, 1),
    // Water room (room 2): 3 Bloopers cleared, whirlpools + lifts.
    startRoom(1120, rules::LevelId::World62, 2),
    clearEnemies(1120),
    // Coin Heaven (room 3): cloud floor, coins, RightPlatform.
    startRoom(1180, rules::LevelId::World62, 3),
    // Bonus2 (room 4): bricks, PowerBrick 13,9, coins, exit pipe.
    startRoom(1240, rules::LevelId::World62, 4),
    // Back to the main room near the flagpole at col 216.
    startLevel(1300, rules::LevelId::World62),
    clearEnemies(1300),
    teleport(1300, 210.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW63[] = {
    // Start ground cols 0..15, short castle, gap at 16. Clear the
    // room's enemies (none placed; Bullet Bills come later).
    clearEnemies(100),
    teleport(100, 12.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ledge (18..20, 13); elevated ledge (21..23, 9) ahead.
    teleport(180, 19.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ledge (21..23, 9); vertical lift (28,13) starts up.
    teleport(260, 22.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Ledge (31..34, 9); trampoline (38,11); lift (43,5).
    teleport(340, 32.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Ledge (37..39, 13), trampoline (38,11), lift (43,5).
    teleport(420, 37.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ledge (49..52, 11); lifts (43,5)/(48,7)/(55,6); ? block (55,3).
    teleport(500, 50.0f * 16.0f + 2.0f, 11.0f * 16.0f),
    // Ledge (65..69, 9); pulley (71..75,2); balance (70,5)<->(74,9).
    teleport(580, 66.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Ledge (85..89, 10); ledge (85..87, 3); pulley (79..82,2) +
    // balance (78,5)<->(81,9).
    teleport(660, 86.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Ledge (90..92, 8); ledge (93..95, 13) ahead.
    teleport(740, 91.0f * 16.0f + 2.0f, 8.0f * 16.0f),
    // Ledge (97..100, 13) + CHECK POINT; checkpoint 97; frenzy start
    // col 104 ahead.
    teleport(820, 98.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ledge (107..111, 9); trampoline (116,11); lift (121,5).
    teleport(900, 108.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Ledge (113..117, 13), trampoline (116,11), lift (121,5),
    // balance (126,6)<->(129,9).
    teleport(980, 115.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Ledge (132..135, 13), flimsy lifts (141,7)..(153,7), Stop
    // frenzy col 137.
    teleport(1060, 133.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // End ground 160..178, wall 170..178, castle 172, flagpole 167.
    teleport(1140, 161.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW64[] = {
    // Floor after the first lava pool (13..14), before the hanging
    // column/bar (23,6).
    teleport(110, 17.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Pillar before the bars (? block (30,6), hard (30,10)).
    teleport(200, 29.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Raised corridor before bar (49,6).
    teleport(280, 44.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Corridor between bars (60,6) and (67,6).
    teleport(360, 64.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Hall floor before hanging bars (80,4)/(88,4) and bar (76,9).
    teleport(440, 78.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Hall floor between bars 84/88 and 92.
    teleport(520, 90.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Step before the hidden-block room.
    teleport(600, 100.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Hidden-block room floor (106..113 hidden blocks rows 5/9).
    teleport(680, 107.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // On the bridge (left of the col-131 Podoboo): Bloober Bowser
    // (135,10), bridge, lift (138,6), axe at (141,8).
    teleport(740, 129.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Touch the axe: bridge collapse, Bowser fall, retainer message,
    // then the WORLD 7-1 card.
    grabAxe(746),
};

static constexpr HookStep kHooksW71[] = {
    // Start view: tall castle, foreground wall cols 5/6, ground 0..72.
    // Clear the room's enemies so the staged teleports stay
    // deterministic.
    clearEnemies(100),
    teleport(100, 2.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Cannon 19 (h2), bricks/query 27..29 with PowerBrick (27,5),
    // cannons 28 (double stack), qrow 39..42, cannon 36, hole 73 ahead.
    teleport(180, 19.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipe 76 + Piranha, bricks 62/63/66, hard (64,9), TenCoinBrick
    // (65,9), floating cannon 64, cannons 56 (double stack), cannon 68.
    teleport(260, 47.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Hammer Bros on bricks 82..88 rows 5/9, warp pipe 93 + Piranha,
    // hidden 1-Up (93,5).
    teleport(340, 82.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Underground bonus room (room 1): drop in at col 2; 19 coins in
    // rows 5/7/9 and the exit pipe cols 13..15 rows 11..12.
    startRoom(420, rules::LevelId::World71, 1),
    // Back in the main room: pipe 109 + Piranha, cannon 104, return
    // pipe 115, cannon 122, bricks 134..138 rows 5/9 + Hammer Bros,
    // hard col 141.
    startLevel(500, rules::LevelId::World71),
    clearEnemies(500),
    teleport(500, 105.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipe 128 + Piranha, cannons 122/146 (double stack), bricks
    // 134..138, col 141, bricks (149,150,8), staircase 153..158.
    teleport(580, 125.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Jump board (151,11) -> PowerBrick (151,2), hole 152, bricks
    // (153,154,6), staircase 153..158.
    teleport(660, 150.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Second staircase 162..170 (heights 1..8,8), Buzzy (169,4),
    // flagpole 179 ahead.
    teleport(740, 162.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Flagpole 179 and end castle 183..187; hold right to clear.
    teleport(820, 175.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW72[] = {
    // Water room after the intro pipe: clear the 13 Bloopers and stage
    // the open start area (coral col 11, block row at 18).
    clearEnemies(160),
    teleport(160, 6.0f * 16.0f + 2.0f, 8.0f * 16.0f),
    // First whirlpool pit (cols 66..70), solid columns 64/65/71/72
    // and the coins.
    clearEnemies(300),
    teleport(300, 55.0f * 16.0f + 2.0f, 7.0f * 16.0f),
    // Page 5: checkpoint col 80 + water Cheep frenzy (cap 4) with the
    // coral/block cluster at cols 82..84 on screen.
    clearEnemies(440),
    teleport(440, 88.0f * 16.0f + 2.0f, 8.0f * 16.0f),
    // Exit water pipe mouth at col 189, rows 7..8: swim right in.
    teleport(760, 189.0f * 16.0f - 14.0f, 9.0f * 16.0f),
    // Ending room: step off the arrival pipe for its Piranha.
    teleport(800, 8.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Run from the staircase to the flagpole at col 22.
    teleport(850, 17.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW73[] = {
    // Start view: short castle, ground 0..6, tree ledge 8..15, start
    // staircase 10..12. Clear placed enemies so the staged teleports
    // stay deterministic (enemies are re-added before their landmarks).
    clearEnemies(100),
    teleport(100, 3.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // First tree ledge (8..15, row 13), start staircase 10..12.
    teleport(180, 9.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Mid bridge 15..30 deck row 10; rails non-solid row 9; pillar 31.
    teleport(260, 16.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Bridge 32..46 deck row 10; green Koopa at 39; coins 36..39.
    addEnemy(340, rules::EnemyType::Koopa, 39, 10),
    teleport(340, 32.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Bridge 48..63 deck row 10; jumping green Paratroopa at 52;
    // coins 55..59 rows 5/6; pillars 63/68 ahead.
    addEnemy(420, rules::EnemyType::ParatroopaGreen, 52, 10),
    teleport(420, 53.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Bridge 69..78 deck row 10; coins 72..75; pillar 79 + red Koopa.
    addEnemy(500, rules::EnemyType::RedKoopa, 79, 10),
    teleport(500, 72.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Bridge 85..94 deck row 10; red Koopa at 95; coins 97..99; high
    // bridge 100..104 row 9 + ? block (102,5) ahead; pillars 99/105.
    addEnemy(580, rules::EnemyType::RedKoopa, 95, 10),
    teleport(580, 86.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // High bridge 100..104 deck row 9; ? block (102,5); coins 97..99
    // and 108..110; pillar 105; tree ledge 112..119 ahead.
    teleport(660, 101.0f * 16.0f + 2.0f, 9.0f * 16.0f),
    // Tree ledge 112..119 row 13 (checkpoint 112); red Koopa at 119;
    // bridges 122..124 / 128..142 and coins 133..138 ahead.
    addEnemy(740, rules::EnemyType::RedKoopa, 119, 13),
    teleport(740, 113.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Bridge 128..142 deck row 10; coins 133..138; flying green
    // Paratroopa ($10) at 140; pillar 143; low bridge 147..154 ahead.
    addEnemy(820, rules::EnemyType::ParatroopaGreenFly, 140, 8),
    teleport(820, 130.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Low bridge 147..154 deck row 12; pillars 146/155; flying green
    // Paratroopa ($10) at 156 over the gap; bridge 160..167 ahead.
    addEnemy(900, rules::EnemyType::ParatroopaGreenFly, 156, 10),
    teleport(900, 148.0f * 16.0f + 2.0f, 12.0f * 16.0f),
    // Bridge 160..167 deck row 10; pillar 168; short bridges
    // 171..172 / 175..176 / 179..180; coins 173..178; bridge 184..192.
    teleport(980, 161.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Stone steps row_solid 193..196 row 12; pillars 193..195; tree
    // ledge 192..204 row 13; Stop_Frenzy col 197; staircase 208..216.
    teleport(1060, 194.0f * 16.0f + 2.0f, 12.0f * 16.0f),
    // End ground 207..236, foreground wall 228..236, tall castle
    // 230..234, flagpole 225; hold right into the flagpole.
    teleport(1140, 217.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW74[] = {
    // Puzzle-1 marker A / pillar top (cols 27..31 row 10).
    teleport(110, 28.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Bottom corridor under the band; the run crosses check 1 at col
    // 47 on feet row 13 (pass).
    teleport(160, 45.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Row-10 walkway; the run crosses check 2 at col 63 (feet 10).
    teleport(220, 60.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Band top 70..91; the run crosses check 3 at col 79 (feet 6).
    teleport(280, 75.0f * 16.0f + 2.0f, 6.0f * 16.0f),
    // Band top 110..115; the run crosses check 4 at col 111 (feet 6).
    teleport(340, 110.0f * 16.0f + 2.0f, 6.0f * 16.0f),
    // Row-10 platform 124..130; the run crosses check 5 at col 127.
    teleport(400, 124.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Row-6 walkway 137..152; the run crosses check 6 at col 143.
    teleport(460, 139.0f * 16.0f + 2.0f, 6.0f * 16.0f),
    // First row-13 dip of the "teeth" section (cols 160..162).
    teleport(520, 160.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Row-10 block 163..165 before the gap teeth and flame stream.
    teleport(600, 164.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Row-10 block 168..175: camera reaches col 164 so the secondary
    // hard flame stream arms at col 182.
    teleport(680, 170.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Row-10 block before the boss pool: camera reaches col 181 so
    // Bowser (Hammer Bro) wakes and the flame stream disarms.
    teleport(760, 187.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // On the bridge (cols 192..204 row 10), Podoboo 196 below,
    // Hammer Bro Bowser at (199,10), axe at (205,8).
    teleport(840, 195.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Touch the axe: bridge collapse, retainer message, then the
    // title reset (session unlock kept).
    grabAxe(846),
};

static constexpr HookStep kHooksW81[] = {
    // Start view: tall castle, foreground wall cols 5/6, ground 0..45.
    clearEnemies(100),
    teleport(100, 2.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Reload the enemy table, then stage the Buzzy 18, the Goomba
    // groups 26/33 and the Piranha pipe 35.
    startLevel(180, rules::LevelId::World81),
    teleport(180, 26.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Gaps 46/48/51/54/57, Koopa group 46, coin (64,8).
    teleport(260, 42.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipes 76/82 + Piranhas, hidden 1-Up (80,8), Buzzy 81.
    teleport(330, 74.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipe 94 + Piranha, coin (98,8), warp pipe 104 ahead.
    teleport(400, 92.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Warp pipe 104 + guide and Piranha: dwell so the plant finishes
    // its 80-tick hide + 24-tick emerge before the warp.
    teleport(460, 97.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Enter the warp pipe 104 (Down held by the script): drop into the
    // underground bonus room (room 1) at col 2. Clear the main room's
    // enemies first so the pipe plants do not disturb the warp.
    clearEnemies(600),
    teleport(600, 104.0f * 16.0f + 10.0f, 9.0f * 16.0f),
    // Underground bonus room: 17 coins, brick wall/row, TenCoinBrick
    // (12,9) and the exit pipe mouth cols 13..15.
    teleport(660, 5.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Walk right into the bonus exit mouth (Right held by the script)
    // and emerge from the main pipe 115/116.
    teleport(720, 11.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Reload the main room for the right half: return pipe 115, Koopa
    // group 127, Koopa 133 and pipe 140 ahead.
    startLevel(820, rules::LevelId::World81),
    teleport(820, 130.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pillars 153/163, bricks row 5 154..161 (TenCoinBrick 158),
    // hidden coin (158,9), Paratroopa 161.
    teleport(900, 152.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pillar 163, holes 169/171/174/176, Paratroopas 172/177,
    // brick row 184..191 ahead.
    teleport(980, 164.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Holes 174/176/179, brick row 184..191 (StarBrick 186),
    // gaps 197..201 ahead.
    teleport(1060, 178.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Gaps 197/199/201, pillar 210, Koopa group 210, gaps 221..226.
    teleport(1140, 203.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Keep the later environment stages deterministic.
    clearEnemies(1160),
    // Gaps 221..226 with coins 223/224, hole 237, pipe 238 ahead.
    teleport(1220, 216.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipes 238/242/246, Goomba groups 235/260, Buzzy 254.
    teleport(1300, 230.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipes 242/246 (h5), Goomba groups 260/267, staircase 275..280
    // ahead, narrow gap platform 293..294.
    teleport(1380, 248.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Staircase 275..280, gaps 290..297 + coin platform 293..294,
    // pillars 303/307 ahead.
    teleport(1460, 262.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Staircase 275..280 behind, gaps 290..292/295..297 + narrow
    // platform 293..294 with coins 291/296, pillars 303/307.
    teleport(1540, 286.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pillars 303/307, holes 314..318 + coins 316/317, holes 320..323.
    teleport(1620, 305.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pipes 344/355, pillar run 359..367 ahead (beyond col 255).
    teleport(1700, 338.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pillar run 359..367, flagpole 376, end castle 380..384.
    teleport(1780, 368.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Flagpole 376 and end castle 380..384 with trailing ground
    // 385..388 (script holds Right from frame 1920 to clear).
    teleport(1860, 372.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW82[] = {
    // Start view: short castle cols 0..4, start ground, staircase
    // 17..20 and wall 22..25. Reload the level for the full enemy set.
    startLevel(100, rules::LevelId::World82),
    teleport(100, 2.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Wall 22..25, ? row 29..32 on row 9, hole 36 ahead.
    teleport(170, 27.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Jump board (44,11), OneUpBrick (44,5), row-5 brick row 43..75.
    teleport(220, 43.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Bricks over the hole 78..79, cannons 85/93 ahead, row 5 bricks.
    teleport(290, 70.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Stacked cannons 93 (rows 10/12), PowerBrick (100,9), cannon 105,
    // Buzzy 111 ahead.
    teleport(360, 99.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Floating cannon (119,8), hard (119,9), TenCoinBrick (120,9),
    // Buzzy 111/121/123, cannon 125.
    teleport(430, 116.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Piranha pipe 142, gap 144..153 with islands 145/147, warp pipe
    // 156 ahead: dwell so the Piranha emerges before the warp.
    teleport(500, 140.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Enter the warp pipe 156 (Down held by the script): drop into
    // the underground bonus room (room 1) at col 2.
    clearEnemies(640),
    teleport(640, 156.0f * 16.0f + 10.0f, 9.0f * 16.0f),
    // Bonus room (page 8): ceiling row 2 cols 4..10, coins rows 5/6,
    // 25 bricks + TenCoinBrick (14,7), exit pipe cols 13..15.
    teleport(700, 5.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Walk right into the bonus exit mouth (Right held by the script)
    // and emerge on the main pipe 163/164.
    teleport(740, 11.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Return pipe 163/164 behind, cannon 175, holes 174/176..178.
    teleport(820, 168.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Staircase 182..186 with Goombas (184,10)/(186,8), cannon stacks
    // 191, staircase 199..201 ahead.
    teleport(880, 180.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Cannon stacks 191 (rows 10/12), staircase 199..201, holes
    // 202/204..205.
    teleport(940, 197.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Hard pillars 206/207, flagpole 216, short end castle 220..224.
    teleport(1000, 210.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW83[] = {
    // Start view: short castle cols 0..4, start ground, foreground
    // wall ahead. Reload the level for the full enemy table.
    startLevel(100, rules::LevelId::World83),
    teleport(100, 3.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Cannon 18 (h2), Paratroopa 30 ahead, wall 24..31 on screen.
    teleport(160, 20.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Wall 24..31/37..50, cannon 34 (h3), pipe 53 ahead.
    teleport(220, 35.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Piranha pipe 53 (cols 53..54 rows 9..12), Hammer-Bro bricks
    // 60..67 rows 5/9 ahead: dwell for the Piranha emergence.
    teleport(280, 52.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Hammer-Bro brick rows 60..67 (PowerBrick 66,5), Hammer Bros
    // 63 (ground) and 65 (row 9), Piranha pipe 53 behind.
    teleport(410, 60.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Hard steps 71..74, holes 69..70/75..76, wall 79..84, cannon 86.
    teleport(470, 78.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Cannon 86, wall 88..93, Paratroopa 93, pillar 95, brick rows
    // 115..122 ahead.
    teleport(530, 91.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Pillars 109/110, Hammer-Bro rows 115..122 (PowerBrick 116,5),
    // Hammer Bros 117 (row 9) and 119, holes 124..125 ahead.
    teleport(590, 113.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Hole 128..129, wall 132..165, Koopa 137, Hammer Bro 146,
    // Piranha pipe 168 ahead.
    teleport(650, 140.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Hammer Bro 159, wall 172..191, Piranha pipe 168 (rows 10..12),
    // Hammer Bro 177 ahead: dwell for the Piranha emergence.
    teleport(710, 165.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    clearEnemies(830),
    // TenCoinBrick (190,9), end pit cols 197..207 with floating hard
    // blocks (198,11),(200,9),(202,7),(204..205,5).
    teleport(860, 196.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Floating blocks, end ground 208..228, flagpole 214, tall castle
    // 222..226 (script holds Right from frame 1020 to clear).
    teleport(930, 209.0f * 16.0f + 2.0f, 13.0f * 16.0f),
};

static constexpr HookStep kHooksW84[] = {
    // Start view after the first pool: floor 11..18, lava pool 1
    // (cols 6..10) and pipe A (19..20). Reload the level for a fresh
    // camera and object table, then clear the main-room enemies.
    startLevel(100, rules::LevelId::World84),
    clearEnemies(100),
    teleport(100, 12.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Floor 21..50: warp pipe 51 (+ guide B) and lava pool 2 ahead.
    teleport(150, 44.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Raised block 62..65 top row 10: HoriPlatform (70,13) over pool 2
    // cols 66..74, pipe 81 ahead.
    teleport(200, 63.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Raised block 75..80 top row 10 and warp pipe 81 (rows 8..14)
    // before trigger 96.
    teleport(250, 76.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Stand on pipe 81 top and press Down (script): warp to exit C at
    // cols 115/116 (enterRoom disarms loop 96).
    teleport(290, 81.0f * 16.0f + 10.0f, 8.0f * 16.0f),
    // Exit C 115/116 behind, floor 117..121, pipe 122, warp pipe 132.
    clearEnemies(350),
    teleport(350, 118.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Warp pipe 132 and deco pipe 142 (rows 10..14), floor 134..141.
    teleport(400, 135.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Warp pipe 152 on the row-9 bricks (cols 152..153, top row 6)
    // before trigger 176.
    teleport(450, 157.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Stand on pipe 152 top and press Down (script): warp to exit E at
    // cols 195/196 (enterRoom also disarms loop 176).
    teleport(500, 152.0f * 16.0f + 10.0f, 6.0f * 16.0f),
    // Raised block 206..211 top row 10: hard column 203, deco pipe
    // 204, warp pipe 212 (rows 7..14) and the next raised blocks.
    clearEnemies(560),
    teleport(560, 209.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Raised block 224..227 top row 10 before warp pipe 228; pool 4
    // (cols 220..223) and raised block 230..255 top row 10 ahead,
    // still left of trigger 256.
    teleport(600, 225.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Stand on forward pipe 228 (top row 8) before trigger 256: the
    // camera reaches the flying Cheep frenzy window (cols 221..234)
    // and the raised block 230..255 top row 10 is on screen.
    teleport(640, 228.0f * 16.0f + 10.0f, 8.0f * 16.0f),
    // Underwater room (room 1) arrival from pipe 228: deco pipe cols
    // 3..4 (rows 11..14) and the water start.
    teleport(740, 10.0f * 16.0f, 8.0f * 16.0f),
    // Open water: fire bar (20,7), Blooper (28,13), fire bar (31,10).
    teleport(770, 26.0f * 16.0f, 9.0f * 16.0f),
    // Remove the Bloopers before they reach the staged hero.
    clearEnemies(790),
    // Bloopers (51,12)/(53,8) and fire bars (40,6)/(56,8).
    addEnemy(800, rules::EnemyType::Blooper, 51, 12),
    addEnemy(800, rules::EnemyType::Blooper, 53, 8),
    teleport(800, 50.0f * 16.0f, 8.0f * 16.0f),
    // Clear the water enemies; fire bars stay as hazards.
    clearEnemies(815),
    // Just past the right edge trigger column (x + width >= mouthX-2)
    // and clear of the fire-bar 64 sweep for the warp tick; hold Right
    // (script) to warp back to main exit H at cols 259/260.
    teleport(835, 67.0f * 16.0f + 3.0f, 8.0f * 16.0f),
    // Back in the castle (right of trigger 256): warp pipe 266, floor
    // 268..276, lava pool 5 (277..281) with Podoboo 279 ahead.
    clearEnemies(900),
    teleport(900, 270.0f * 16.0f + 2.0f, 13.0f * 16.0f),
    // Raised block 282..287 top row 10: camera target col 276 arms
    // the Bowser flame stream at col 293; pool 5/Podoboo on screen.
    teleport(950, 282.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Further along the block: camera wakes real Bowser (col 295) and
    // disarms the flame stream; bridge 288..300 ahead.
    teleport(1000, 285.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Bowser bridge cols 288..300 row 10, real Bowser (295,10), chain
    // (300,9), axe (301,8), retainer 313.
    teleport(1015, 290.0f * 16.0f + 2.0f, 10.0f * 16.0f),
    // Touch the axe: bridge collapse, Bowser falls, 5-line Princess
    // ending (B on the last line returns to the title).
    grabAxe(1025),
};

struct HookScript {
    ScenarioId id;
    const HookStep* steps;
    int count;
};

template <size_t N>
constexpr HookScript script(ScenarioId id, const HookStep (&steps)[N]) {
    return HookScript{id, steps, static_cast<int>(N)};
}

constexpr HookScript kScripts[] = {
    script(ScenarioId::W21, kHooksW21),
    script(ScenarioId::W22, kHooksW22),
    script(ScenarioId::W23, kHooksW23),
    script(ScenarioId::W24, kHooksW24),
    script(ScenarioId::W31, kHooksW31),
    script(ScenarioId::W32, kHooksW32),
    script(ScenarioId::W33, kHooksW33),
    script(ScenarioId::W34, kHooksW34),
    script(ScenarioId::W41, kHooksW41),
    script(ScenarioId::W42, kHooksW42),
    script(ScenarioId::W43, kHooksW43),
    script(ScenarioId::W44, kHooksW44),
    script(ScenarioId::W51, kHooksW51),
    script(ScenarioId::W52, kHooksW52),
    script(ScenarioId::W53, kHooksW53),
    script(ScenarioId::W54, kHooksW54),
    script(ScenarioId::W61, kHooksW61),
    script(ScenarioId::W62, kHooksW62),
    script(ScenarioId::W63, kHooksW63),
    script(ScenarioId::W64, kHooksW64),
    script(ScenarioId::W71, kHooksW71),
    script(ScenarioId::W72, kHooksW72),
    script(ScenarioId::W73, kHooksW73),
    script(ScenarioId::W74, kHooksW74),
    script(ScenarioId::W81, kHooksW81),
    script(ScenarioId::W82, kHooksW82),
    script(ScenarioId::W83, kHooksW83),
    script(ScenarioId::W84, kHooksW84),
};

const HookScript* findScript(ScenarioId id) {
    for (const HookScript& s : kScripts) {
        if (s.id == id) return &s;
    }
    return nullptr;
}

void applyStep(const HookStep& step, SuperPixelrootScene& scene) {
    switch (step.op) {
    case HookOp::Teleport: scene.debugTeleportPlayer(step.x, step.y); break;
    case HookOp::StartRoom:
        scene.debugStartInRoom(step.level, static_cast<uint8_t>(step.room));
        break;
    case HookOp::StartLevel: scene.debugStartInLevel(step.level); break;
    case HookOp::ClearEnemies: scene.debugClearEnemies(); break;
    case HookOp::GrabAxe: scene.debugGrabAxe(); break;
    case HookOp::AddLava: scene.debugAddLava(step.a, step.b, step.c, step.d); break;
    case HookOp::AddEnemy: scene.debugAddEnemy(step.enemy, step.a, step.b); break;
    }
}

// Scenarios whose staging depends on runtime state or only flips one flag stay
// hand-written instead of using a step table.
void applySpecialMidRun(ScenarioId scenario, int frame, SuperPixelrootScene& scene) {
    switch (scenario) {
    case ScenarioId::Boss:
        if (frame == 140) scene.debugGrabAxe();
        break;
    case ScenarioId::Ending:
        if (frame == 50) scene.debugGrabAxe();
        break;
    case ScenarioId::Anim:
        if (frame == 120) scene.debugSetPlayerBig(true);
        if (frame == 215) {
            // Surround the big hero with lava so the dying animation draws the
            // small-bank Dead frame while still on screen (the camera never
            // scrolls back, so stage the hazard at the hero's current column).
            const int tx = static_cast<int>(scene.worldState().player.x / 16.0f);
            scene.debugAddLava(tx, 12, 3, 3);
        }
        break;
    case ScenarioId::Climb:
        if (frame == 260) scene.debugSetPlayerBig(true);
        break;
    default:
        break;
    }
}

}  // namespace

void applyMidRun(ScenarioId scenario, int frame, SuperPixelrootScene& scene) {
    applySpecialMidRun(scenario, frame, scene);
    const HookScript* script = findScript(scenario);
    if (script == nullptr) return;
    for (int i = 0; i < script->count; ++i) {
        const HookStep& step = script->steps[i];
        if (step.frame == frame) applyStep(step, scene);
    }
}

}  // namespace superpixelroot::platform::bench

#endif  // PLATFORM_BENCH
