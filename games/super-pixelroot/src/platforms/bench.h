// Deterministic scripted benchmark / playtest driver for super-pixelroot.
//
// Build:  pio run -e bench          (same flags as native + -DPLATFORM_BENCH)
// Run:    .pio\build\bench\program.exe [scenario] [frames] [options]
//
// The tool drives SuperPixelrootScene without a human: it feeds scripted
// input through SuperPixelrootScene::setInputOverride(), steps the scene at a
// fixed 60 Hz frame delta and measures per-frame update and draw time with
// the renderer into the normal framebuffer. It runs headless (SDL dummy video
// driver, no audio device) unless --window is passed.
//
// Options:
//   scenario      idle | walk | runjump | pipe | viewer | bonus | full | auto | w12 | w13 | w14 | w21 | w22 | w23 | w24 | w31 | w32 | w33 | w34 | w41 | w42 | w43 | w44 | w51 | w52 | w53 | w54 | w61 | w62 | w63 | w64 | w71 | w72 | w73 | w74 | w81 | w82 | w83 | w84 | underground | slide | crawl | title | trampoline | castle | boss | ending | underwater | leaping | water | buzzy | hardmode | hammerbro | lakitu | bulletbill | vine | climb | anim | pause
//                 (default: runjump)
//   frames        frame count override
//   --level <id>  start in a level: 1-1 (or 11) | 1-2 (or 12) | 1-3 (or 13) | 1-4 (or 14) | 2-1 (or 21) | 2-2 (or 22) | 2-3 (or 23) | 2-4 (or 24) | 3-1 (or 31) | 3-2 (or 32) | 3-3 (or 33) | 3-4 (or 34) | 4-1 (or 41) | 4-2 (or 42) | 4-3 (or 43) | 4-4 (or 44) | 5-1 (or 51) | 5-2 (or 52) | 5-3 (or 53) | 5-4 (or 54) | 6-1 (or 61) | 6-2 (or 62) | 6-3 (or 63) | 6-4 (or 64) | 7-1 (or 71) | 7-2 (or 72) | 7-3 (or 73) | 7-4 (or 74) | 8-1 (or 81) | 8-2 (or 82) | 8-3 (or 83) | 8-4 (or 84); default 1-1
//   --room <n>    with --level, start in a room of that level (default 0)
//   --teleport <x>,<feetY>   teleport the player (room-local pixels) after start
//   --csv <path>  per-frame CSV (frame,update_us,draw_us,total_us,state...)
//   --shot <frame>=<path.ppm>   save the RGB framebuffer at that frame (repeatable)
//   --realtime    replicate the native loop pacing (SDL present + SDL_Delay(1))
//                 and measure wall-clock frame intervals instead of fixed dt
//   --window      do not force SDL dummy video (needed for --realtime vsync)
//   --focus       realtime only: re-assert the bench window as foreground
//   --present     in fixed mode, also present each frame (vsync)
//   --debug       debug invincibility (alias --invincible): enemy/hazard
//                 damage ignored; HUD shows DEBUG
//   --lives <n>   debug lives override: start every game/level reset with n
//                 lives instead of 3 (max 250)
//
// Scenarios (scripted buttons per frame):
//   idle      no input
//   walk      Right held
//   runjump   Right + Run (B) held, Jump (A) pulsed 12 of every 48 frames
//   pipe      start on the 1-1 down pipe (57,9) and press Down: the hero
//             sinks into the pipe (foreground pipe layer clips him)
//   viewer    frozen level viewer: pan 1-1, Down to the bonus room, Start
//             cycles to 1-2, Down to the underground room (captures)
//   bonus     start in the 1-1 bonus room, run onto the pipe, step into the
//             gap, exit pipe to the overworld, then run/jump
//   full      idle 60 -> walk 120 -> runjump for the rest
//   auto      closed-loop bot: reads World state each frame, jumps for pits,
//             walls and enemies ahead (soak test of the whole play loop)
//   w12       start in World 1-2: run right into the start pipe, then run/jump
//             through the underground room (warps, platforms, enemies)
//   w13       start in World 1-3: run/jump right across the sky islands
//   w14       start in World 1-4: run/jump right into the castle (stairs, lava)
//   w21       start in World 2-1: run the start/staircase, stage the pipes,
//             warp into the underground bonus room and exit to the main
//             return pipe, then drop into Coin Heaven and fall out at the
//             cloud exit (covers all three rooms of the level)
//   w22       start in World 2-2: auto-walk the intro pipe into the water
//             room, stage the start/coral/blocks, first whirlpool + Cheep
//             frenzy, the second/third currents and the exit water pipe into
//             the ending room's Piranha pipe + flagpole
//   w23       start in World 2-3: run/jump the start ground and tree ledge,
//             stage the first bridges, high bridge with the power-up ? block,
//             the airborne red Cheep-cheep frenzy over bridge/coins, the end
//             tree ledge and stop steps, then the staircase + flagpole
//   w24       start in World 2-4: start room, first lava pool with Podoboos
//             and the power-up ? block, corridor fire bars, pit with the two
//             rope lifts and fire bar 92, coin chamber + shallow lava pits,
//             bridge wall, then the boss bridge (Bowser + axe): grab the axe
//             and play the bridge collapse, retainer message and WORLD 3-1
//             card
//   w31       start in World 3-1: start blocks/pipes, bridge + water pool,
//             water pillar, brick/block rows with the Hammer Bros, trampoline
//             + vine brick, block columns, ten-coin brick + pillars, end
//             staircase, flagpole/castle, then the underground bonus room and
//             Coin Heaven (plants, warps, cloud platform)
//   w32       start in World 3-2: stone post + ? block, star/ten-coin bricks,
//             double pit + brick stack, coins + Piranha pipe, end staircase +
//             flagpole + short castle
//   w33       start in World 3-3: start castle/ground, first ledges, ? block
//             ledge, long ledge with towers, first pulley + balance lifts,
//             high ledge, long Koopa ledge, second pulley + flagpole/castle
//   w34       start in World 3-4: opening pits + fire-bar platforms, ? block
//             row + first lava pool, double fire-bar pillars, coins + pillars,
//             Podoboo platforms, triple lava pools, bridge wall, then the
//             boss bridge (Bowser + axe): grab the axe and play the bridge
//             collapse, retainer message and WORLD 4-1 card
//   w41       start in World 4-1: start wall/pipes + ? blocks, coins + holes,
//             ? row (64..66), qrow 90..93 + hidden 1-Up, pillar 103 + coins,
//             pipes 116/132 (warp), bonus room view, return pipe 163 + holes,
//             pillar 189, staircase 208..216, ten-coin 220 + flagpole/castle
//   w42       start in World 4-2: auto-walk the intro pipe into the
//             underground, gaps/blocks/lifts, warp pipes 84 + bonus room, the
//             raised exit pipe, warp zone ledges/pipes, bonus room, then the
//             ending room flagpole/castle
//   w43       start in World 4-3: start ledges, ? block ledge, first pulley +
//             balance pair, vertical lifts, middle ledges + pulleys 2-4,
//             coin ledges, final lift + flagpole/castle
//   w44       start in World 4-4: start stairs/pits, plateau loop 1 pass
//             (row-6), corridor loop 1 fail -> marker A, tunnel loop 2 pass
//             (row-13), walkway loop 2 fail -> marker B, boss bridge view,
//             grab the axe: bridge collapse, retainer message and WORLD 5-1
//             card
//   w51       start in World 5-1: start castle/pipes 44/51, StarBrick row
//             90..92, cannon 111 + hard 116, brick 149/150 + col 147, warp
//             pipe 156, bonus room (coins/ten-coin/exit), return pipe 164 +
//             cannon 170, staircase 182..186 + Paratroopa, flagpole 199/castle
//   w52       start in World 5-2: start/staircase + cannon 17, jumpspring 25
//             + bricks 29..34, staircase 44 + pipe 55, pillars 68..70 + ?
//             row 78..82 + vine 85, checkpoint 96 + cannon 107 + pipe 115,
//             Coin Heaven drop + pillar 129 + pipe 173, staircase 183 +
//             flagpole 200/castle, water room (coral, whirlpools + lifts,
//             exit pipe 62), Coin Heaven (coins, RightPlatform, cloud exit)
//   w53       start in World 5-3: start ground/castle, tree ledges (19,12),
//             (27,5), (36,8), (41,4), (60,13) + ? block, checkpoint 65,
//             ledge (78,6) + lift 86, ledge (99,11) + lift 94, ledge (106,7),
//             ledges (123,9) + lift 131, end ground 134, flagpole 152/tall
//             castle; Bullet Bills fly in from the right past col 18
//   w54       start in World 5-4: start stairs, stepping stones, corridor fire
//             bars, coin chamber + fast bar (103,11), shallow pools/Podoboos,
//             bridge wall, bridge (Bowser Lakitu); grab the axe: bridge
//             collapse, retainer message and WORLD 6-1 card
//   w61       start in World 6-1: night ground, start castle/wall, ? row 16/17,
//             stone steps + power brick 36, coins 62..64, checkpoint 96 + pipe
//             102, hidden 1-Up 90 / hidden coins 113, brick row over the
//             127..133 hole, staircase 169..173, flagpole 186/castle 192
//   w62       start in World 6-2: main room pipes/blocks/checkpoint 96/holes/
//             stairs/flagpole 216, then bonus1, water room (Bloopers,
//             whirlpools, lifts), Coin Heaven (cloud floor, RightPlatform),
//             bonus2, back to the main flagpole
//   w63       start in World 6-3: start ground/castle, tree ledges, vertical
//             and horizontal lifts, trampolines, balance pairs + pulleys,
//             coins, checkpoint 97, Bullet Bill frenzy 104..137, flimsy lifts,
//             end ground + flagpole 167/castle 172
//   w64       start in World 6-4: start stairs, first lava pool, corridor fire
//             bars, wider hall + hanging bars, hidden-block room floor,
//             bridge (Bloober Bowser); grab the axe: bridge collapse, retainer
//             message and the WORLD 7-1 card keeping power
//   w71       start in World 7-1: start castle/ground, cannon 19, bricks/query
//             rows 27..29 + 39..42, cannons 56/64/68, pipe 76 + Piranha, warp
//             pipe 93 -> underground bonus room (coins/exit pipe), return pipe
//             115, floating cannon 104, pipe 109, bricks 134..138 + Hammer
//             Bros, hard col 141, cannon 146, jump board 151, staircases
//             153..158 / 162..170 + Buzzy, flagpole 179 / end castle 183
//   w72       start in World 7-2 (same map as 2-2, 13 effective Bloopers in
//             secondary hard mode): auto-walk intro pipe into water, start
//             coral/blocks, first whirlpool 66..70, page 5 checkpoint 80 +
//             water Cheep frenzy, exit water pipe 189 -> ending room Piranha
//             pipe + flagpole 22/castle 26
//   w73       start in World 7-3: start castle/tree ledge/staircase, bridges,
//             green Koopa 39, jumping Paratroopa 52, red Koopas 79/95, high
//             bridge 100..104 + power ? 102,5, checkpoint 112 tree ledge 112..119
//             + Koopa 119, flying Paratroopa 140 over bridge 128..142, low
//             bridge 147..154 + flying Paratroopa 156 over the gap, short
//             bridges 171..192, stone steps 193..196 + tree ledge 192..204,
//             end ground 207..236 + flagpole 225/tall castle 230
//   w74       start in World 7-4 castle: start stairs, puzzle-1 marker A
//             (28,10) + checks 47/63/79, puzzle-2 checks 111/127/143, gap
//             teeth 160..191, fire-bar pit / flame stream 182, boss bridge
//             192..204 (Hammer Bro Bowser 199,10, Podoboo 196), axe (205,8):
//             bridge collapse, retainer message and title reset
//   w81       start in World 8-1: start castle/wall/ground, Goomba+Koopa
//             groups, Piranha pipes 35/76/82/94, hidden 1-Up (80,8), warp pipe
//             104 -> underground bonus room (coins/bricks/exit pipe), emerge
//             on pipe 115, Koopa/Paratroopa groups, brick rows + hidden coin
//             (158,9), staircase 275..280, narrow gap platform 293..294,
//             pillar run 359..367, flagpole 376 / end castle 380..384
//   w82       start in World 8-2: start castle/stairs, ? row 29..32, jump
//             board (44,11) + OneUpBrick (44,5), brick rows, cannons 85/93/
//             105/119/125, PowerBrick (100,9), TenCoinBrick (120,9), pipe 142
//             + gap islands, warp pipe 156 -> bonus room (coins/ceiling/exit
//             pipe), emerge on pipe 163/164, cannon 175, stairs 182..186 +
//             Goombas, pillars 203/206/207, flagpole 216 / short castle 220
//   w83       start in World 8-3: start wall/castle, cannon 18, wall 24..31,
//             cannon 34, wall 37..50, Piranha pipe 53, Hammer-Bro brick rows
//             60..67 / 115..122 (PowerBricks 66/116), staircase 71..74, holes
//             69..76, wall 79..84, cannon 86, pillars 95/109..110, Piranha
//             pipe 126, wall 132..165, TenCoinBrick (190,9), end pit 197..207
//             + floating hard blocks, flagpole 214 / tall castle 222
//   w84       start in World 8-4 castle: start stairs/pool 1, warp pipe 51,
//             HoriPlatform (70,13) over pool 2, warp pipe 81 -> exit C 116,
//             pipe 132, pipe 142, pipe 152 on bricks -> exit E 196, pipe 204,
//             pipe 212, pipe 228 -> underwater room (deco pipe/Bloopers/fire
//             bars, side exit -> H 260), pipe 266, Podoboo 279 / pool 5,
//             raised block 282..287 (flame stream, Bowser wake), bridge
//             288..300 + real Bowser, axe (301,8): bridge collapse and the
//             5-line Princess ending
//   underground  start directly in the 1-2 underground room (densest room)
//   slide     big hero runs at the 1-2 low brick overhang (cols 54..55, one-tile
//             gap), crouch-slides under it and stands up after; must pass x=896
//   crawl     same overhang, but Down is pressed only after stopping at the
//             wall (crouch-crawl fallback); must pass x=896 standing again
//   star      big hero at the 1-1 star brick (cols 100..101, row 9) jumps to
//             release the Starman and waits for it to bounce into him
//   fireworks big hero runs to the 1-1 flagpole with timer 393 (three bursts)
//   title     boots to the single-player title screen, presses Start, waits
//             through the WORLD 1-1 card and plays level 1-1
//   trampoline  starts on a jumping board placed at 1-1 (10,11) and presses A
//             during the compression, exercising the SMB1 high-bounce cycle
//   castle    starts in the 1-2 underground (black backdrop) with a lava pool,
//             a rotating fire bar, a Podoboo and a Bowser flame placed in view
//   boss      starts on a boss-room bridge over lava with Bowser at (61,11);
//             grabs the axe at frame 140 to collapse the bridge and drop him
//   ending    same boss room with world 8 (real Bowser): axe at frame 50, the
//             Princess ending message, B to unlock the world select, then B
//             on the title to cycle the selected world
//   underwater  1-2 underground room with swim mode forced on: coral reef at
//             (56,9), a current over cols 54..61, A pulsed every 70 frames
//   leaping  dry 1-1: four CheepRed entries; three red Cheep-cheeps leap at
//             once from below the screen (the fourth waits for a free slot)
//   water    1-2 room with swim mode on: gray Cheep at (61,8), red swimmer at
//             (61,5) and a Blooper at (63,9); the hero paddles every 70 frames
//   buzzy    Hard Mode 1-1 (Goombas load as Buzzy Beetles): run/jump right
//             into the first Buzzy to turn it into a shell
//   hardmode Hard Mode 1-2 underground at col 149: the narrow 32 px lift at
//             col 154 and two Buzzy Beetles the hero hops over (stomps one)
//   hammerbro 1-1 start: a Hammer Bro pair at cols 11 and 13 hops and throws
//             hammers left toward the idle hero at col 5
//   lakitu    1-1 start: the hero walks right while a Lakitu flies in from
//             the right and drops Spiny Eggs that hatch into Spinies
//   bulletbill  1-1 start: an idle hero at col 2 while a Turtle Cannon at
//             (14,12) fires Bullet Bills left at 1.5 px/tick (first one
//             before it reaches him; a second launches 80 ticks later)
//   vine      1-1 start: a vine block at (8,11) is bumped, grows a beanstalk
//             to the top, carried up to Coin Heaven, collects coins and
//             falls off the cloud gap back to the vine block
//   climb     same vine script as `vine`, switching to the big hero while on
//             the block so the big climb frames are drawn on the way up
//   anim      1-1 start: run right, reverse to skid (small), switch to the
//             big hero, run/reverse (big skid), then lava under the hero for
//             the dying pose
//   pause     1-1 start with the timer at 99 (hurry-up tempo path): runs
//             right, presses Start at frame 10 to pause with inputs held
//             (nothing moves), releases/unpauses with Start at frame 50 and
//             keeps running right

#ifdef PLATFORM_BENCH

#include <SDL2/SDL.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include <drivers/native/SDL2_AudioBackend.h>
#include <core/Engine.h>
#include <graphics/Renderer.h>
#include <platforms/EngineConfig.h>

#include "platforms/bench/BenchHooks.h"
#include "platforms/bench/BenchLoop.h"
#include "platforms/bench/BenchReport.h"
#include "platforms/bench/BenchScenario.h"
#include "platforms/bench/BenchScripts.h"
#include "platforms/bench/BenchSetup.h"
#include "scenes/SuperPixelrootScene.h"

namespace pr32 = pixelroot32;

pr32::graphics::DisplayConfig benchDisplay(
    pr32::graphics::DisplayType::NONE,
    DISPLAY_ROTATION,
    PHYSICAL_DISPLAY_WIDTH,
    PHYSICAL_DISPLAY_HEIGHT,
    LOGICAL_WIDTH,
    LOGICAL_HEIGHT,
    X_OFF_SET,
    Y_OFF_SET);

// Same SDL2 audio backend and buffer as platforms/native.h so the bench sees
// the real audio thread load; SDL_AUDIODRIVER=dummy keeps it device-free when
// the dummy video driver is selected.
pr32::drivers::native::SDL2_AudioBackend benchAudioBackend(22050, 1024);
pr32::audio::AudioConfig benchAudio(&benchAudioBackend, benchAudioBackend.getSampleRate());

pr32::input::InputConfig benchInput(
    SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT,
    SDL_SCANCODE_Z, SDL_SCANCODE_X,
    SDL_SCANCODE_RETURN, SDL_SCANCODE_RSHIFT);

pr32::core::Engine engine(benchDisplay, benchInput, benchAudio);

superpixelroot::SuperPixelrootScene superPixelrootScene;

using superpixelroot::rules::InputState;
using superpixelroot::platform::bench::BenchLoopHooks;
using superpixelroot::platform::bench::BenchLoopOptions;
using superpixelroot::platform::bench::BenchRun;
using superpixelroot::platform::bench::ReportInput;
using superpixelroot::platform::bench::ScenarioId;
using superpixelroot::platform::bench::applyMidRun;
using superpixelroot::platform::bench::configureScenarioBeforeInit;
using superpixelroot::platform::bench::defaultFrames;
using superpixelroot::platform::bench::feedInput;
using superpixelroot::platform::bench::findScenario;
using superpixelroot::platform::bench::printReport;
using superpixelroot::platform::bench::runBenchLoop;
using superpixelroot::platform::bench::setupScenarioAfterInit;
using superpixelroot::platform::bench::writeCsvHeader;

int main(int argc, char* argv[]) {
    std::string scenario = "runjump";
    int frames = -1;
    std::string csvPath;
    std::vector<std::pair<int, std::string>> shots;
    bool realtime = false;
    bool present = false;
    bool window = false;
    bool focus = false;
    bool debugInvincible = false;
    int startLives = 0;
    std::string levelArg;
    int roomArg = -1;
    bool hasTeleport = false;
    float teleportX = 0.0f;
    float teleportFeetY = 0.0f;

    int argi = 1;
    while (argi < argc) {
        const std::string a = argv[argi];
        if (a == "--csv" && argi + 1 < argc) {
            csvPath = argv[++argi];
        } else if (a == "--shot" && argi + 1 < argc) {
            const std::string spec = argv[++argi];
            const size_t eq = spec.find('=');
            if (eq != std::string::npos) {
                shots.emplace_back(std::atoi(spec.substr(0, eq).c_str()), spec.substr(eq + 1));
            }
        } else if (a == "--level" && argi + 1 < argc) {
            levelArg = argv[++argi];
        } else if (a == "--room" && argi + 1 < argc) {
            roomArg = std::atoi(argv[++argi]);
        } else if (a == "--teleport" && argi + 1 < argc) {
            const std::string v = argv[++argi];
            const size_t comma = v.find(',');
            if (comma != std::string::npos) {
                teleportX = static_cast<float>(std::atof(v.substr(0, comma).c_str()));
                teleportFeetY = static_cast<float>(std::atof(v.substr(comma + 1).c_str()));
                hasTeleport = true;
            }
        } else if (a == "--realtime") {
            realtime = true;
        } else if (a == "--present") {
            present = true;
        } else if (a == "--window") {
            window = true;
        } else if (a == "--focus") {
            focus = true;
        } else if (a == "--debug" || a == "--invincible") {
            debugInvincible = true;
        } else if (a == "--lives" && argi + 1 < argc) {
            startLives = std::atoi(argv[++argi]);
        } else if (!a.empty() && a[0] != '-' && scenario == "runjump" && argi == 1) {
            scenario = a;
        } else if (!a.empty() && a[0] != '-' && frames < 0) {
            frames = std::atoi(a.c_str());
        } else {
            std::fprintf(stderr, "unknown argument: %s\n", a.c_str());
            return 2;
        }
        ++argi;
    }
    ScenarioId scenarioId = ScenarioId::Runjump;
    if (!findScenario(scenario, scenarioId)) {
        scenarioId = ScenarioId::Runjump;  // unknown names fall back to runjump
    }
    if (frames <= 0) frames = defaultFrames(scenarioId);

    if (!window) {
        SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
        SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    }

    configureScenarioBeforeInit(superPixelrootScene, scenarioId, levelArg);
    if (debugInvincible) {
        superPixelrootScene.setDebugInvincible(true);
    }
    if (startLives > 0) {
        const int clamped = startLives > 250 ? 250 : startLives;
        superPixelrootScene.setDebugLives(static_cast<uint8_t>(clamped));
    }
    engine.init();
    engine.setScene(&superPixelrootScene);
    setupScenarioAfterInit(superPixelrootScene, scenarioId, levelArg, roomArg);
    if (hasTeleport) {
        superPixelrootScene.debugTeleportPlayer(teleportX, teleportFeetY);
    }

    InputState input;
    superPixelrootScene.setInputOverride(&input);

    FILE* csv = csvPath.empty() ? nullptr : std::fopen(csvPath.c_str(), "wb");
    writeCsvHeader(csv, realtime);

    BenchLoopOptions loopOptions;
    loopOptions.frames = frames;
    loopOptions.realtime = realtime;
    loopOptions.present = present;
    loopOptions.focus = focus;
    const BenchLoopHooks hooks{&feedInput, &applyMidRun};
    const BenchRun run = runBenchLoop(engine, superPixelrootScene, input,
                                      scenarioId, loopOptions, csv, shots, hooks);
    if (csv != nullptr) std::fclose(csv);

    ReportInput report;
    report.scenario = scenario;
    report.frames = frames;
    report.realtime = realtime;
    report.run = &run;
    report.world = &superPixelrootScene.worldState();
    report.entities = superPixelrootScene.entityCountForTools();
    report.tileBodies = superPixelrootScene.tileBodyCountForTools();
    printReport(report);
    return 0;
}

#endif  // PLATFORM_BENCH
