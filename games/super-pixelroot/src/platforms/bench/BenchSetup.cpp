#ifdef PLATFORM_BENCH

#include "BenchSetup.h"

#include <cstdint>

#include "platforms/LevelArg.h"
#include "rules/Levels.h"
#include "scenes/SuperPixelrootScene.h"

namespace superpixelroot::platform::bench {

namespace {

using superpixelroot::rules::EnemyType;
using superpixelroot::rules::LevelId;

// World scenario ids (W12..W84) follow the LevelId order (World12..World84).
LevelId levelForWorldScenario(ScenarioId scenario) {
    static_assert(
        static_cast<int>(ScenarioId::W84) - static_cast<int>(ScenarioId::W12) == 30,
        "world scenario ids must follow the level order");
    return static_cast<LevelId>(
        static_cast<int>(scenario) - static_cast<int>(ScenarioId::W12) +
        static_cast<int>(LevelId::World12));
}

void startLevelFromArg(SuperPixelrootScene& scene, const std::string& levelArg,
                       int roomArg) {
    LevelId id;
    if (!parseLevelId(levelArg.c_str(), id)) {
        id = LevelId::World11;
    }
    if (roomArg >= 0) {
        scene.debugStartInRoom(id, static_cast<uint8_t>(roomArg));
    } else {
        scene.debugStartInLevel(id);
    }
}

}  // namespace

void configureScenarioBeforeInit(SuperPixelrootScene& scene, ScenarioId scenario,
                                 const std::string& levelArg) {
    if (scenario != ScenarioId::Viewer) return;
    scene.setViewerMode(true);
    LevelId id;
    if (parseLevelId(levelArg.c_str(), id)) {
        scene.setStartLevel(id);
    } else {
        scene.setStartLevel(LevelId::World11);
    }
}

void setupScenarioAfterInit(SuperPixelrootScene& scene, ScenarioId scenario,
                            const std::string& levelArg, int roomArg) {
    switch (scenario) {
    case ScenarioId::Viewer:
        // Viewer init already loaded and revealed the start room.
        break;
    case ScenarioId::Bonus:
        scene.debugStartInBonusRoom();
        break;
    case ScenarioId::Pipe:
        scene.debugStartInLevel(LevelId::World11);
        scene.debugClearEnemies();
        scene.debugTeleportPlayer(57.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        break;
    case ScenarioId::W12:
    case ScenarioId::W13:
    case ScenarioId::W14:
    case ScenarioId::W21:
    case ScenarioId::W22:
    case ScenarioId::W23:
    case ScenarioId::W24:
    case ScenarioId::W31:
    case ScenarioId::W32:
    case ScenarioId::W33:
    case ScenarioId::W34:
    case ScenarioId::W41:
    case ScenarioId::W42:
    case ScenarioId::W43:
    case ScenarioId::W44:
    case ScenarioId::W51:
    case ScenarioId::W52:
    case ScenarioId::W53:
    case ScenarioId::W54:
    case ScenarioId::W61:
    case ScenarioId::W62:
    case ScenarioId::W63:
    case ScenarioId::W64:
    case ScenarioId::W71:
    case ScenarioId::W72:
    case ScenarioId::W73:
    case ScenarioId::W74:
    case ScenarioId::W81:
    case ScenarioId::W82:
    case ScenarioId::W83:
    case ScenarioId::W84:
        scene.debugStartInLevel(levelForWorldScenario(scenario));
        break;
    case ScenarioId::Underground:
        scene.debugStartInRoom(LevelId::World12, 1);
        break;
    case ScenarioId::Slide:
    case ScenarioId::Crawl:
        scene.debugStartInRoom(LevelId::World12, 1);
        scene.debugClearEnemies();  // Goombas at cols 48/50 guard the run-up
        scene.debugTeleportPlayer(48.0f * 16.0f, 13.0f * 16.0f);
        scene.debugSetPlayerBig(true);
        break;
    case ScenarioId::Star:
        scene.debugStartInLevel(LevelId::World11);
        scene.debugClearEnemies();
        scene.debugTeleportPlayer(101.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        scene.debugSetPlayerBig(true);
        break;
    case ScenarioId::Fireworks:
        scene.debugStartInLevel(LevelId::World11);
        scene.debugSetTimeLeft(393);
        // Airborne just left of the pole (col 198), like the rules test.
        scene.debugTeleportPlayer(3160.0f, 165.0f);
        break;
    case ScenarioId::Trampoline:
        scene.debugStartInLevel(LevelId::World11);
        scene.debugClearEnemies();
        scene.debugAddTrampoline(10, 11);
        scene.debugTeleportPlayer(10.0f * 16.0f + 2.0f, 11.0f * 16.0f);
        break;
    case ScenarioId::Castle:
        scene.debugStartInRoom(LevelId::World12, 1);
        scene.debugClearEnemies();
        scene.debugTeleportPlayer(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        scene.debugAddLava(8, 10, 6, 5);
        scene.debugAddFireBar(11, 6, 1, 1, 0);
        scene.debugAddPodoboo(10, 10);
        scene.debugSpawnFlame(220.0f, 200.0f, 128);
        break;
    case ScenarioId::Boss:
        scene.debugStartInRoom(LevelId::World12, 1);
        scene.debugClearEnemies();
        scene.debugTeleportPlayer(57.0f * 16.0f + 2.0f, 11.0f * 16.0f);
        scene.debugAddLava(56, 12, 10, 3);
        scene.debugAddBossRoom(1, 61, 11, 64, 10, 56, 11, 10);
        break;
    case ScenarioId::Ending:
        scene.debugStartInRoom(LevelId::World12, 1);
        scene.debugClearEnemies();
        scene.debugTeleportPlayer(57.0f * 16.0f + 2.0f, 11.0f * 16.0f);
        scene.debugAddLava(56, 12, 10, 3);
        scene.debugAddBossRoom(8, 61, 11, 64, 10, 56, 11, 10);
        break;
    case ScenarioId::Underwater:
        // 1-2 underground room with swim physics forced on: coral reef below
        // the hero, a whirlpool current over columns 54..61 (centre 928).
        scene.debugStartInRoom(LevelId::World12, 1);
        scene.debugClearEnemies();
        scene.debugSetUnderwater(true);
        scene.debugAddCoral(56, 9, 2, 2);
        scene.debugAddCurrent(54, 8);
        scene.debugTeleportPlayer(57.0f * 16.0f + 2.0f, 8.0f * 16.0f);
        break;
    case ScenarioId::Leaping:
        // Dry 1-1: four red Cheep-cheep entries over the start area; three
        // leap at once from below the screen (even columns from the right,
        // odd from the left), the fourth waits for a free slot.
        scene.debugStartInLevel(LevelId::World11);
        scene.debugClearEnemies();
        scene.debugTeleportPlayer(20.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        scene.debugAddEnemy(EnemyType::CheepRed, 22, 0);
        scene.debugAddEnemy(EnemyType::CheepRed, 23, 0);
        scene.debugAddEnemy(EnemyType::CheepRed, 24, 0);
        scene.debugAddEnemy(EnemyType::CheepRed, 25, 0);
        break;
    case ScenarioId::Buzzy:
        // Hard Mode 1-1: every Goomba entry loads as a Buzzy Beetle; the hero
        // runs right and stomps the first one into its shell.
        scene.debugSetHardMode(true);
        scene.debugStartInLevel(LevelId::World11);
        break;
    case ScenarioId::Hardmode:
        // Hard Mode 1-2 underground room: the lift at col 154 is narrowed to
        // 32 px, the hero jumps over two Buzzy Beetles on the col 145 ground.
        scene.debugSetHardMode(true);
        scene.debugStartInRoom(LevelId::World12, 1);
        scene.debugClearEnemies();
        scene.debugTeleportPlayer(149.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        scene.debugAddEnemy(EnemyType::Buzzy, 151, 13);
        scene.debugAddEnemy(EnemyType::Buzzy, 152, 13);
        break;
    case ScenarioId::Hammerbro:
        // 1-1 start: a Hammer Bro pair on the ground hops and throws hammers
        // left; the hero stands idle at col 5.
        scene.debugStartInLevel(LevelId::World11);
        scene.debugClearEnemies();
        scene.debugTeleportPlayer(5.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        scene.debugAddEnemy(EnemyType::HammerBro, 11, 13);
        scene.debugAddEnemy(EnemyType::HammerBro, 13, 13);
        break;
    case ScenarioId::Lakitu:
        // 1-1 start: a Lakitu spawns at the right edge and follows the walking
        // hero, dropping Spiny Eggs that hatch into Spinies.
        scene.debugStartInLevel(LevelId::World11);
        scene.debugClearEnemies();
        scene.debugAddEnemy(EnemyType::Lakitu, 5, 4);
        break;
    case ScenarioId::Bulletbill:
        // 1-1 start: a Turtle Cannon sits on the ground at col 14, row 12;
        // the idle hero at col 2 is well outside the 40 px hold-fire window,
        // so Bullet Bills launch left across the screen.
        scene.debugStartInLevel(LevelId::World11);
        scene.debugClearEnemies();
        scene.debugAddCannon(14, 12, 1);
        break;
    case ScenarioId::Vine:
    case ScenarioId::Climb:
        // 1-1 start: a vine block at col 8, row 11 is reachable from the
        // ground; the hero bumps it, climbs the grown beanstalk to Coin
        // Heaven, collects coins and drops off the cloud gap back to the room.
        scene.debugStartInLevel(LevelId::World11);
        scene.debugClearEnemies();
        scene.debugAddVineBlock(8, 11);
        break;
    case ScenarioId::Anim:
        scene.debugStartInLevel(LevelId::World11);
        scene.debugClearEnemies();
        break;
    case ScenarioId::Water:
        // 1-2 underground room with swim mode on: gray and red swimming
        // Cheep-cheeps plus a Blooper in the open water around the hero.
        scene.debugStartInRoom(LevelId::World12, 1);
        scene.debugClearEnemies();
        scene.debugSetUnderwater(true);
        scene.debugTeleportPlayer(57.0f * 16.0f + 2.0f, 8.0f * 16.0f);
        scene.debugAddEnemy(EnemyType::CheepGray, 61, 8);
        scene.debugAddEnemy(EnemyType::CheepRed, 61, 5);
        scene.debugAddEnemy(EnemyType::Blooper, 63, 9);
        break;
    case ScenarioId::Pause:
        // 1-1 start with the timer at 99 so the scene runs the hurry-up
        // tempo path; the scripted Start toggles freeze movement 10..50.
        scene.debugStartInLevel(LevelId::World11);
        scene.debugClearEnemies();
        scene.debugSetTimeLeft(99);
        break;
    default:
        if (!levelArg.empty()) {
            startLevelFromArg(scene, levelArg, roomArg);
        } else if (scenario != ScenarioId::Title) {
            scene.debugStartInLevel(LevelId::World11);
        }
        break;
    }
}

}  // namespace superpixelroot::platform::bench

#endif  // PLATFORM_BENCH
