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
#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include <drivers/native/SDL2_AudioBackend.h>
#include <core/Engine.h>
#include <graphics/Renderer.h>
#include <platforms/EngineConfig.h>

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

namespace {

using superpixelroot::rules::InputState;

int64_t nowUs() {
    return std::chrono::duration_cast<std::chrono::microseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

// Mid-run tool hooks keyed on the scripted frame (deterministic scenarios).
void applyMidRun(const std::string& scenario, int frame,
                 superpixelroot::SuperPixelrootScene& scene) {
    if (scenario == "boss" && frame == 140) scene.debugGrabAxe();
    if (scenario == "ending" && frame == 50) scene.debugGrabAxe();
    if (scenario == "anim" && frame == 120) scene.debugSetPlayerBig(true);
    if (scenario == "anim" && frame == 215) {
        // Surround the big hero with lava so the dying animation draws the
        // small-bank Dead frame while still on screen (the camera never
        // scrolls back, so stage the hazard at the hero's current column).
        const int tx = static_cast<int>(
            scene.worldState().player.x / 16.0f);
        scene.debugAddLava(tx, 12, 3, 3);
    }
    if (scenario == "climb" && frame == 260) scene.debugSetPlayerBig(true);
    if (scenario == "w21") {
        if (frame == 240) {
            // Main room before the warp pipe at col 103 (shows the pipes).
            scene.debugTeleportPlayer(97.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 300) {
            // Underground bonus room: drop in at col 2 and land on the floor.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World21, 2);
        } else if (frame == 390) {
            // Place the hero in the drop gap (cols 11..12) on the floor in
            // front of the exit pipe mouth (col 13).
            scene.debugTeleportPlayer(11.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 560) {
            // Coin Heaven: drop in at col 2, jump the col 4 hole, run past
            // the coins/lift, then run off the col 62 cloud gap to take the
            // cloud exit.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World21, 1);
        } else if (frame == 800) {
            scene.debugTeleportPlayer(60.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w22") {
        if (frame == 160) {
            // Water room after the intro pipe: open start area (coral at 11,
            // floating block at 18).
            scene.debugTeleportPlayer(6.0f * 16.0f + 2.0f, 8.0f * 16.0f);
        } else if (frame == 300) {
            // First whirlpool pit (cols 66..70) with its pillar pairs and
            // coins.
            scene.debugTeleportPlayer(55.0f * 16.0f + 2.0f, 7.0f * 16.0f);
        } else if (frame == 440) {
            // Page 5: checkpoint + Cheep-cheep frenzy (camera >= col 80)
            // while the coral/block cluster at cols 82..84 is on screen.
            // Clear the room's Bloopers so the hero survives the spawn window
            // and the capture shows the incoming Cheep-cheeps alone.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(88.0f * 16.0f + 2.0f, 8.0f * 16.0f);
        } else if (frame == 760) {
            // Exit water pipe mouth at col 189, rows 7..8: swim right in.
            scene.debugTeleportPlayer(189.0f * 16.0f - 14.0f, 9.0f * 16.0f);
        } else if (frame == 800) {
            // Ending room: step off the arrival pipe so its Piranha can
            // emerge, with the pipe/staircase in view.
            scene.debugTeleportPlayer(8.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 850) {
            // Run from the staircase to the flagpole at col 22.
            scene.debugTeleportPlayer(17.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w24") {
        if (frame == 110) {
            // Left stepping stone in the first lava pool (Podoboo col 16).
            scene.debugTeleportPlayer(19.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 200) {
            // Right stepping stone: ? block at (23,3) and Podoboo col 30.
            scene.debugTeleportPlayer(28.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 280) {
            // Floor before the corridor fire bar at (49,9).
            scene.debugTeleportPlayer(44.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 360) {
            // Under the hanging fire bar at (55,5).
            scene.debugTeleportPlayer(58.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 440) {
            // Wall before the rope pit: fire bar (82,6) and both lifts.
            scene.debugTeleportPlayer(80.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 520) {
            // Edge of the rope pit: lifts on the ropes, fire bar (92,10).
            scene.debugTeleportPlayer(83.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 600) {
            // Coin chamber: two rows of three coins above the row-13 floor.
            scene.debugTeleportPlayer(99.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 680) {
            // Bridge wall before the shallow lava pits and the bridge.
            scene.debugTeleportPlayer(124.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 740) {
            // On the bridge: Bowser, the bridge and the axe pillar.
            scene.debugTeleportPlayer(132.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 746) {
            // Touch the axe: bridge collapse, Bowser fall, retainer message,
            // then back to the title (2-4 is the last implemented level).
            scene.debugGrabAxe();
        }
    }
    if (scenario == "w31") {
        if (frame == 100) {
            // Start blocks and the first fence/tree corridor. Clear the room's
            // walkers first so the staged teleports stay deterministic (the
            // enemy table is covered by the host tests and the first 100
            // scripted frames).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(14.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 180) {
            // Staircase (73..76) and the bridge over the water pool.
            scene.debugTeleportPlayer(72.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 270) {
            // Water pillar at (88,9) with the second pool and pillar pair.
            scene.debugTeleportPlayer(88.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 360) {
            // Brick row 111..121, ? blocks and the two Hammer Bros.
            scene.debugTeleportPlayer(108.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 460) {
            // Jumping board (126,11), steps 129..131 and the vine brick.
            scene.debugTeleportPlayer(124.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 560) {
            // Block columns at 150..157.
            scene.debugTeleportPlayer(150.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 650) {
            // Ten-coin brick (167,9) and the pillar pair 174..175: stand to
            // the right of the Paratroopa cluster (165..171) so they walk
            // away.
            scene.debugTeleportPlayer(173.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 740) {
            // End staircase 183..191 (capped at 8) and the Koopas: stand on
            // the ground just before the first step (col 183 is a solid
            // staircase column, not a floor tile).
            scene.debugTeleportPlayer(181.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 860) {
            // Flagpole (col 200) and the short end castle.
            scene.debugTeleportPlayer(197.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 940) {
            // Underground bonus room: drop in at col 2.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World31, 2);
        } else if (frame == 1020) {
            // Coin Heaven: drop in at col 2.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World31, 1);
        }
    }
    if (scenario == "w32") {
        if (frame == 110) {
            // Stone post (49,12), coins and the ? block on the pillar (60).
            // Clear the room's walkers so the staged teleports stay
            // deterministic (the enemy table is covered by the host tests
            // and the first 100 scripted frames).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(57.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 220) {
            // Star / ten-coin bricks at 77 with the posts 75 and 79, on the
            // ground right of the pit (cols 80..81) so the Goombas at 74 and
            // the Koopa at 78 stay behind the hero.
            scene.debugTeleportPlayer(84.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 330) {
            // Pit 123..124, brick (126,6) stack and pit 128..129: stand past
            // the pit on the ground right of the Goombas at 122 (the Koopa
            // at 134 walks away to the right).
            scene.debugTeleportPlayer(131.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 450) {
            // Four coins, the Piranha pipe and the Koopa pair.
            scene.debugTeleportPlayer(164.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 600) {
            // End staircase, flagpole (col 209) and short castle.
            scene.debugTeleportPlayer(190.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w33") {
        if (frame == 100) {
            // First tree ledge (22..27, row 7). Clear the room's walkers so the
            // staged teleports stay deterministic (the enemy table is covered
            // by the host tests and the first 100 scripted frames).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(22.0f * 16.0f + 2.0f, 7.0f * 16.0f);
        } else if (frame == 200) {
            // High ledge (55..58, row 3): the power-up ? block at (49,3),
            // the coin pair at (56..57, 2) and the ledges below are in view.
            scene.debugTeleportPlayer(56.0f * 16.0f + 2.0f, 3.0f * 16.0f);
        } else if (frame == 300) {
            // Long ledge (65..80, row 13): stand at the right end so the red
            // Koopa at 73 walks away, with the towers and the first pulley
            // in view.
            scene.debugTeleportPlayer(78.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 400) {
            // First pulley (82..89, row 2) and balance pair platforms: stand
            // on the left balance platform at (81,6).
            scene.debugTeleportPlayer(82.0f * 16.0f + 2.0f, 6.0f * 16.0f);
        } else if (frame == 500) {
            // High ledge (104..107, row 5) with the coin pair.
            scene.debugTeleportPlayer(105.0f * 16.0f + 2.0f, 5.0f * 16.0f);
        } else if (frame == 600) {
            // Long ledge (119..130, row 10): stand at the right end so the
            // two red Koopas walk away, with the second pulley in view.
            scene.debugTeleportPlayer(129.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 700) {
            // End ground: second pulley (137..141) and flagpole/castle view.
            scene.debugTeleportPlayer(145.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 800) {
            // Flagpole (col 151) and the tall end castle.
            scene.debugTeleportPlayer(148.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w34") {
        if (frame == 100) {
            // Opening platform (18..20, top row 10) with the fire bar at (19,11).
            scene.debugTeleportPlayer(18.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 200) {
            // Three ? blocks (42..44, row 9) and the first lava pool.
            scene.debugTeleportPlayer(36.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 300) {
            // Double fire-bar pillars at 54 and 64.
            scene.debugTeleportPlayer(50.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 400) {
            // Three coins (81..83, row 6) and the pillar at 80.
            scene.debugTeleportPlayer(82.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 500) {
            // Podoboo platform (90..95, top row 10) over the pools.
            scene.debugTeleportPlayer(92.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 600) {
            // Platform 99..101 between the triple lava pools.
            scene.debugTeleportPlayer(100.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 700) {
            // Bridge wall (118..127, top row 10) before the boss bridge.
            scene.debugTeleportPlayer(122.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 800) {
            // On the bridge: Bowser, the bridge, the lift and the axe pillar.
            scene.debugTeleportPlayer(132.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 806) {
            // Touch the axe: bridge collapse, Bowser fall, retainer message,
            // then back to the title (3-4 is the last implemented level).
            scene.debugGrabAxe();
        }
    }
    if (scenario == "w41") {
        if (frame == 100) {
            // Start wall/castle, pipe 21, ? at 25 and the first hole: clear
            // the room's enemies so the staged teleports stay deterministic
            // (the enemy table is covered by the host tests and the first
            // 100 scripted frames).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(24.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 180) {
            // Hole 32..33 and the coin group 41..44.
            scene.debugTeleportPlayer(36.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 260) {
            // ? rows at 64..66 (row 5 and row 9).
            scene.debugTeleportPlayer(62.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 340) {
            // qrow 90..93 and the hidden 1-Up block at (92,5).
            scene.debugTeleportPlayer(88.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 420) {
            // Pillar 103 and the coin row 105..108.
            scene.debugTeleportPlayer(98.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 500) {
            // Pipes 116 and the coin row 119..122.
            scene.debugTeleportPlayer(118.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 580) {
            // Warp pipe 132 and the coin row 135..138.
            scene.debugTeleportPlayer(128.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 660) {
            // ? rows 146..153 with the power-up ? at (148,9).
            scene.debugTeleportPlayer(140.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 740) {
            // Return pipe 163..164 and the holes 149..150 / 174..176.
            scene.debugTeleportPlayer(156.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 820) {
            // Underground bonus room (room 1): drop in at column 2.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World41, 1);
        } else if (frame == 900) {
            // Back in the main room on the return pipe.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World41, 0);
            scene.debugTeleportPlayer(166.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 980) {
            // Holes 180..181, pillar 189 and the gap 190..191.
            scene.debugTeleportPlayer(184.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1060) {
            // Staircase 208..216 (capped at 8).
            scene.debugTeleportPlayer(204.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1140) {
            // Ten-coin brick 220, flagpole 225 and castle 229..233.
            scene.debugTeleportPlayer(220.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1220) {
            // Run right into the flagpole.
            scene.debugTeleportPlayer(221.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w42") {
        if (frame == 200) {
            // The auto-walked intro pipe has dropped the hero in the main
            // underground room. Clear the room's enemies so the staged
            // teleports stay deterministic.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(4.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 260) {
            // Floor run 21..56, brick rows above and the first Goombas.
            scene.debugTeleportPlayer(23.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 320) {
            // Ten-coin brick 43 and the Goomba group at 46.
            scene.debugTeleportPlayer(40.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 380) {
            // Brick row 50..56, staircase and the gap 57..62 ahead.
            scene.debugTeleportPlayer(54.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 440) {
            // After the gap: vine brick (64,5), lifts and bricks.
            scene.debugTeleportPlayer(66.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 500) {
            // Pipes 72 (short) and 78 (tall).
            scene.debugTeleportPlayer(74.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 560) {
            // Warp pipe 84 and the Buzzy pair.
            scene.debugTeleportPlayer(82.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 620) {
            // Gaps 105..106 and 109..110, pipe 107.
            scene.debugTeleportPlayer(100.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 680) {
            // Brick row 119..122, gap 123..128 and the lifts 114/123.
            scene.debugTeleportPlayer(120.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 740) {
            // Pipes 131/138/142 and the gap 144..145.
            scene.debugTeleportPlayer(135.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 800) {
            // Staircase 152..154 and the gap 155..159.
            scene.debugTeleportPlayer(148.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 860) {
            // Brick row 162..171 with the coins, staircase 173..176.
            scene.debugTeleportPlayer(168.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 920) {
            // Pipe 180, gap 183..184 and the raised exit floor 185..190.
            scene.debugTeleportPlayer(178.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 980) {
            // Sideways exit pipe elbow (cols 187..190) on the raised floor.
            scene.debugTeleportPlayer(186.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 1040) {
            // Warp zone (room 2): drop in at column 2.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World42, 2);
        } else if (frame == 1100) {
            // Hole col 4 and the first warp pipe.
            scene.debugTeleportPlayer(8.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1160) {
            // Mushroom ledges 16/19/22/23.
            scene.debugTeleportPlayer(24.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1220) {
            // Ledge 30 and the staircase 40..48.
            scene.debugTeleportPlayer(36.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1280) {
            // Warp pipes 50/54 and the wall cols 62..63.
            scene.debugTeleportPlayer(52.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1340) {
            // The three warp pipes 50/54/58 and the wall cols 62..63.
            scene.debugTeleportPlayer(60.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1400) {
            // Bonus coin room (room 3): drop in at column 2.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World42, 3);
        } else if (frame == 1460) {
            // Bonus room bricks and the ten-coin brick (14,7).
            scene.debugTeleportPlayer(5.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1520) {
            // Ending room (room 4): arrival pipe and staircase.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World42, 4);
        } else if (frame == 1530) {
            scene.debugClearEnemies();
        } else if (frame == 1580) {
            // Ending flagpole (col 22) and castle (col 26); run right.
            scene.debugTeleportPlayer(14.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w43") {
        if (frame == 100) {
            // Start ground and the low ledges 16/19/23: clear the enemies
            // so the staged teleports stay deterministic.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(17.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 180) {
            // Ledge (19,5,5) with the coin row 20..22.
            scene.debugTeleportPlayer(21.0f * 16.0f + 2.0f, 5.0f * 16.0f);
        } else if (frame == 260) {
            // Ledge (32,4,3): ? block at (43,2) right, ledge 36,12.
            scene.debugTeleportPlayer(33.0f * 16.0f + 2.0f, 4.0f * 16.0f);
        } else if (frame == 340) {
            // Ledge (39,5,5), ? block (43,2) and the coins 38..40.
            scene.debugTeleportPlayer(41.0f * 16.0f + 2.0f, 5.0f * 16.0f);
        } else if (frame == 420) {
            // First pulley (49..56) and balance pair A (48,5)/B (55,8).
            scene.debugTeleportPlayer(49.0f * 16.0f + 2.0f, 5.0f * 16.0f);
        } else if (frame == 500) {
            // Upper ledge (70,3,3) over the vertical lifts 58/62.
            scene.debugTeleportPlayer(71.0f * 16.0f + 2.0f, 3.0f * 16.0f);
        } else if (frame == 580) {
            // Ledge (65,13,5) with ledges 67/70/72/74 above.
            scene.debugTeleportPlayer(68.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 660) {
            // Second pulley (81..89) and balance pair A (80,5)/B (88,9).
            scene.debugTeleportPlayer(82.0f * 16.0f + 2.0f, 5.0f * 16.0f);
        } else if (frame == 740) {
            // Third pulley (92..97) with pair A (91,5)/B (96,9).
            scene.debugTeleportPlayer(93.0f * 16.0f + 2.0f, 5.0f * 16.0f);
        } else if (frame == 820) {
            // Fourth pulley (103..109) with pair A (102,5)/B (108,9).
            scene.debugTeleportPlayer(103.0f * 16.0f + 2.0f, 5.0f * 16.0f);
        } else if (frame == 900) {
            // Ledge (113,9,5) with the coin row 113..117.
            scene.debugTeleportPlayer(115.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 980) {
            // Ledge (130,10,5), the vertical lift 136 and flagpole 147.
            scene.debugTeleportPlayer(132.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 1060) {
            // End ground: flagpole 147 and the end castle/wall.
            scene.debugTeleportPlayer(143.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w44") {
        if (frame == 100) {
            // Loop 1 pass: stand on the row-6 plateau past the fire bars at
            // col 72 (running right crosses the col-74 trigger while
            // standing on row 6).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(72.0f * 16.0f + 2.0f, 6.0f * 16.0f);
        } else if (frame == 180) {
            // Loop 1 fail: the lower corridor at ground row 13; the trigger
            // sends the hero back to the marker A block (col 14, row 10).
            scene.debugTeleportPlayer(70.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 250) {
            // Re-cross loop 1 on the plateau to re-arm / disarm it.
            scene.debugTeleportPlayer(73.0f * 16.0f + 2.0f, 6.0f * 16.0f);
        } else if (frame == 360) {
            // Loop 2 pass: the tunnel floor at ground row 13, heading right
            // along cols 96..143.
            scene.debugTeleportPlayer(139.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 440) {
            // Re-arm loop 2 by stepping back left of the col-142 trigger on
            // the middle walkway (row 10).
            scene.debugTeleportPlayer(140.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 446) {
            // Loop 2 fail: the middle walkway at row 10; the trigger sends
            // the hero back to the marker B ground (col 81, row 13).
            scene.debugTeleportPlayer(142.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 500) {
            // Re-cross loop 2 on the tunnel floor.
            scene.debugTeleportPlayer(142.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 560) {
            // Boss room: the block (158..159, row 10) before the bridge.
            scene.debugTeleportPlayer(158.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 660) {
            // Touch the axe: bridge collapse, Bowser fall, retainer message,
            // then WORLD 5-1 card.
            scene.debugGrabAxe();
        }
    }
    if (scenario == "w51") {
        if (frame == 100) {
            // Start view: short castle, pipes 44/51 ahead. Clear the room's
            // enemies so the staged teleports stay deterministic.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 180) {
            // Pipes 44 with Piranha, hole 49..50 and the second pipe 51.
            scene.debugTeleportPlayer(47.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 260) {
            // Brick row 90..92 (StarBrick 91), hard row 89..93 + pillar 89,
            // hole 92..95.
            scene.debugTeleportPlayer(84.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 340) {
            // Cannon 111, hole 114..115, hard column 116.
            scene.debugTeleportPlayer(108.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 420) {
            // Hard column 147, bricks 149/150, hole 152..154.
            scene.debugTeleportPlayer(145.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 500) {
            // Warp pipe 156 (row 7) over the hard shelf 156..157 row 9,
            // cannon 159.
            scene.debugTeleportPlayer(151.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 580) {
            // Bonus room (room 1): coins rows 5..6, bricks, ten-coin 14,7,
            // exit pipe.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World51, 1);
        } else if (frame == 660) {
            // Back in the main room: return pipe 163..164 and cannon 170.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World51, 0);
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(166.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 740) {
            // Stairs 182..186, Paratroopa 182 (feet row 9), pillar 189..190.
            scene.debugTeleportPlayer(187.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 820) {
            // Floating pillar 189..190 and flagpole 199.
            scene.debugTeleportPlayer(192.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 900) {
            // Run right into the flagpole at col 199.
            scene.debugTeleportPlayer(195.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w52") {
        if (frame == 100) {
            // Start/short castle/staircase 12..15 + cannon 17: clear the
            // room's enemies so the staged teleports stay deterministic.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 160) {
            // Bricks 29..34, jumpspring 25, hole 26..28.
            scene.debugTeleportPlayer(22.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 220) {
            scene.debugTeleportPlayer(30.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 280) {
            // Staircase 44..47 and pillar pair 48..49.
            scene.debugTeleportPlayer(42.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 340) {
            // Pipe 55 (warp pipe), staircase 62..65, hole 66..67 and pillars
            // 68..70 at the right edge.
            scene.debugTeleportPlayer(61.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 400) {
            // Checkpoint 96 and cannon 107.
            scene.debugTeleportPlayer(100.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 460) {
            // Coin Heaven drop col 128, hole 127..128 and pillar 129.
            scene.debugTeleportPlayer(130.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 520) {
            // Staircase 183..184, hole 185 and pillars 186..190.
            scene.debugTeleportPlayer(181.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 580) {
            // Run right into the flagpole at col 200.
            scene.debugTeleportPlayer(196.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 660) {
            // Water room (room 1): drop in at col 2; clear the 3 Bloopers.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World52, 1);
            scene.debugClearEnemies();
        } else if (frame == 720) {
            // Coral / water blocks around cols 12..20.
            scene.debugTeleportPlayer(17.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 780) {
            // Whirlpool 21..25 + LargeLiftDown lift A at cols 22..25, pillar
            // 26..27 and lift B at cols 28..31.
            scene.debugTeleportPlayer(21.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 840) {
            scene.debugTeleportPlayer(34.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 900) {
            // Coins and water blocks at cols 48..53.
            scene.debugTeleportPlayer(48.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 960) {
            // Exit pipe body at col 62 rows 7..8 and the coin blocks behind.
            scene.debugTeleportPlayer(56.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1020) {
            // Exit water pipe mouth (col 62, rows 7..8): swim right in.
            scene.debugTeleportPlayer(62.0f * 16.0f - 14.0f, 9.0f * 16.0f);
        } else if (frame == 1100) {
            // Coin Heaven (room 2): drop in at col 2.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World52, 2);
        } else if (frame == 1160) {
            // Cloud floor after the col 4 hole; coins rows 5..6 above.
            scene.debugTeleportPlayer(6.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1220) {
            // RightPlatform at (16..18, row 10), coin row 6 cols 15..30.
            scene.debugTeleportPlayer(18.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1280) {
            // Coin row 5 cols 36..51.
            scene.debugTeleportPlayer(36.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1340) {
            // Cloud end cols 56..61; coins row 5 end + row 12 cols 69..71.
            scene.debugTeleportPlayer(56.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1400) {
            // Run right off the col 62 cloud gap into the main-room exit.
            scene.debugTeleportPlayer(56.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w53") {
        if (frame == 100) {
            // Start ground (cols 0..15), short castle, gap at 16; clear the
            // room's enemies so the staged teleports stay deterministic.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(12.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 180) {
            // Ledge (18..21, row 12).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(19.0f * 16.0f + 2.0f, 12.0f * 16.0f);
        } else if (frame == 260) {
            // Ledge (26..30, row 5) above (24..31, row 9), coins 27..29 row 4.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(27.0f * 16.0f + 2.0f, 5.0f * 16.0f);
        } else if (frame == 340) {
            // Ledge (35..39, row 8), coins 37/38 row 2, ledge (32..34, 12).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(36.0f * 16.0f + 2.0f, 8.0f * 16.0f);
        } else if (frame == 420) {
            // Tall ledge (40..46, row 4), coins 50/51 row 6.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(41.0f * 16.0f + 2.0f, 4.0f * 16.0f);
        } else if (frame == 500) {
            // Ledge (59..63, 13), ? block (59,10), ledge (60..63, 5), coins
            // 60..63 row 4, lift 55..56.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(60.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 580) {
            // Checkpoint col 65, ledge (65..69, 13), ledges (70..72, 9),
            // (76..81, 6).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(66.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 660) {
            // Ledge (76..81, 6); camera reaches the second $17 page; lift 86.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(78.0f * 16.0f + 2.0f, 6.0f * 16.0f);
        } else if (frame == 740) {
            // Ledge (98..101, 11); lift (94,9), coins (93..98, 4).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(99.0f * 16.0f + 2.0f, 11.0f * 16.0f);
        } else if (frame == 820) {
            // Ledge (104..111, 7), red Koopa 110, Paratroopa 114, ledge
            // (113..115, 13), coins row 12.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(106.0f * 16.0f + 2.0f, 7.0f * 16.0f);
        } else if (frame == 900) {
            // Ledges (116..119, 9) and (122..125, 9), coins 120/121 row 5,
            // lift (131, 6).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(123.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 980) {
            // End ground (129..163), red Koopa 133, staircase 138..143.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(134.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1060) {
            // Flagpole 152, tall castle 157..161, wall 155..163.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(149.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w54") {
        if (frame == 110) {
            // Left stepping stone in the first lava pool (Podoboos 16/20/30,
            // long bar at (23,7) starts four columns right).
            scene.debugTeleportPlayer(19.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 200) {
            // Right stepping stone (23,3 ? block, long bar behind).
            scene.debugTeleportPlayer(28.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 280) {
            // Corridor platform before the bar at (49,9).
            scene.debugTeleportPlayer(44.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 360) {
            // Below the hanging bar (55,5); bar (55,13) below the platform.
            scene.debugTeleportPlayer(58.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 440) {
            // Wall before the rope pit: bar (82,6) and both lifts.
            scene.debugTeleportPlayer(80.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 520) {
            // Pit edge: lifts 85/88, bar (92,10).
            scene.debugTeleportPlayer(83.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 600) {
            // Coin chamber: fast bar (103,11) overlaps coin (103,12).
            scene.debugTeleportPlayer(99.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 680) {
            // Shallow pools 109..110 and 113..114 with their Podoboos and
            // the wall block 111..112.
            scene.debugTeleportPlayer(106.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 740) {
            // On the bridge: Bowser (Lakitu), bridge, lift (138,6) and the
            // axe at (141,8).
            scene.debugTeleportPlayer(133.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 746) {
            // Touch the axe: bridge collapse, Bowser fall, retainer message,
            // then the title (session unlock kept).
            scene.debugGrabAxe();
        }
    }
    if (scenario == "w61") {
        if (frame == 100) {
            // Start view: tall castle, foreground wall 5/6, ground 0..19.
            // Clear the room's enemies so the staged teleports stay
            // deterministic.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 180) {
            // ? blocks 16/17 row 9, hard stone steps 26..37, hole 20..21
            // behind.
            scene.debugTeleportPlayer(24.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 260) {
            // Power brick (36,5) + brick (37,5), bricks 41/42 + TenCoin 43.
            scene.debugTeleportPlayer(37.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 340) {
            // Big hill 48..52, hole 57..58 ahead.
            scene.debugTeleportPlayer(47.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 420) {
            // Coins 62..64 row 9, staircase 69..73.
            scene.debugTeleportPlayer(62.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 500) {
            // Columns 84..89, brick rows 90..92,6 / 92..94,10, hidden 1-Up
            // (90,8), hole 93..95.
            scene.debugTeleportPlayer(79.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 580) {
            // Checkpoint 96, pipe 102 with Piranha, coins 105..107 row 8.
            scene.debugTeleportPlayer(97.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 660) {
            // Second Lakitu entry 112, hidden coin blocks (113,5)/(113,9),
            // small hill 112..114, staircase 122..126.
            scene.debugTeleportPlayer(112.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 740) {
            // Landing 134..135, hole 127..133 with bricks 127..134,
            // staircase 143..148.
            scene.debugTeleportPlayer(135.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 820) {
            // Small hill 160..162, hole 164..166.
            scene.debugTeleportPlayer(158.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 900) {
            // Staircase 169..173, hole 174..175.
            scene.debugTeleportPlayer(167.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 980) {
            // Pillars 176..177, flagpole 186, end castle 192..196.
            scene.debugTeleportPlayer(180.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1060) {
            // Run right into the flagpole at col 186.
            scene.debugTeleportPlayer(183.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w62") {
        if (frame == 100) {
            // Main room start: short castle, bricks 10..12, pipe 19 (Piranha).
            // Clear the room's enemies so the staged teleports stay
            // deterministic.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 180) {
            // Pipes 28/32/35/37, floating pipe 32 on the hard row 8.
            scene.debugTeleportPlayer(30.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 260) {
            // Pipe 46, brick 51 + PowerBrick 52, warp pipe 56.
            scene.debugTeleportPlayer(44.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 340) {
            // Pipe 62 on the hard row 9, bricks 67..71, pipes 67/74.
            scene.debugTeleportPlayer(60.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 420) {
            // Bricks 77..81 + VineBrick 81, hidden coin 82, pipes 80/84/87.
            scene.debugTeleportPlayer(84.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 500) {
            // Checkpoint 96 + CHECK POINT hill, pipes 94/102/105.
            scene.debugTeleportPlayer(96.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 580) {
            // Return pipe 115, bricks 119..127, hole 123..128.
            scene.debugTeleportPlayer(116.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 660) {
            // Pipes 131/135, bricks 138/139 + StarBrick 140, holes 141/143.
            scene.debugTeleportPlayer(132.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 740) {
            // Bricks 144..146, stairs 149..151, hole 152, warp pipe 153.
            scene.debugTeleportPlayer(146.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 820) {
            // Hard 156/157, bricks 160..162, pipes 167/174, return pipe 179.
            scene.debugTeleportPlayer(156.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 900) {
            // Pipes 181/183, stairs 199/200, pipe 201, stone 203..207.
            scene.debugTeleportPlayer(184.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 980) {
            // Flagpole 216, end castle 220..224.
            scene.debugTeleportPlayer(208.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1060) {
            // Bonus1 (room 1): bricks, ten-coin 14,7, exit pipe mouth.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World62, 1);
        } else if (frame == 1120) {
            // Water room (room 2): 3 Bloopers cleared, whirlpools + lifts.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World62, 2);
            scene.debugClearEnemies();
        } else if (frame == 1180) {
            // Coin Heaven (room 3): cloud floor, coins, RightPlatform.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World62, 3);
        } else if (frame == 1240) {
            // Bonus2 (room 4): bricks, PowerBrick 13,9, coins, exit pipe.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World62, 4);
        } else if (frame == 1300) {
            // Back to the main room near the flagpole at col 216.
            scene.debugStartInLevel(superpixelroot::rules::LevelId::World62);
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(210.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w63") {
        if (frame == 100) {
            // Start ground cols 0..15, short castle, gap at 16. Clear the
            // room's enemies (none placed; Bullet Bills come later).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(12.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 180) {
            // Ledge (18..20, 13); elevated ledge (21..23, 9) ahead.
            scene.debugTeleportPlayer(19.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 260) {
            // Ledge (21..23, 9); vertical lift (28,13) starts up.
            scene.debugTeleportPlayer(22.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 340) {
            // Ledge (31..34, 9); trampoline (38,11); lift (43,5).
            scene.debugTeleportPlayer(32.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 420) {
            // Ledge (37..39, 13), trampoline (38,11), lift (43,5).
            scene.debugTeleportPlayer(37.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 500) {
            // Ledge (49..52, 11); lifts (43,5)/(48,7)/(55,6); ? block (55,3).
            scene.debugTeleportPlayer(50.0f * 16.0f + 2.0f, 11.0f * 16.0f);
        } else if (frame == 580) {
            // Ledge (65..69, 9); pulley (71..75,2); balance (70,5)<->(74,9).
            scene.debugTeleportPlayer(66.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 660) {
            // Ledge (85..89, 10); ledge (85..87, 3); pulley (79..82,2) +
            // balance (78,5)<->(81,9).
            scene.debugTeleportPlayer(86.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 740) {
            // Ledge (90..92, 8); ledge (93..95, 13) ahead.
            scene.debugTeleportPlayer(91.0f * 16.0f + 2.0f, 8.0f * 16.0f);
        } else if (frame == 820) {
            // Ledge (97..100, 13) + CHECK POINT; checkpoint 97; frenzy start
            // col 104 ahead.
            scene.debugTeleportPlayer(98.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 900) {
            // Ledge (107..111, 9); trampoline (116,11); lift (121,5).
            scene.debugTeleportPlayer(108.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 980) {
            // Ledge (113..117, 13), trampoline (116,11), lift (121,5),
            // balance (126,6)<->(129,9).
            scene.debugTeleportPlayer(115.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1060) {
            // Ledge (132..135, 13), flimsy lifts (141,7)..(153,7), Stop
            // frenzy col 137.
            scene.debugTeleportPlayer(133.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1140) {
            // End ground 160..178, wall 170..178, castle 172, flagpole 167.
            scene.debugTeleportPlayer(161.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w64") {
        if (frame == 110) {
            // Floor after the first lava pool (13..14), before the hanging
            // column/bar (23,6).
            scene.debugTeleportPlayer(17.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 200) {
            // Pillar before the bars (? block (30,6), hard (30,10)).
            scene.debugTeleportPlayer(29.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 280) {
            // Raised corridor before bar (49,6).
            scene.debugTeleportPlayer(44.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 360) {
            // Corridor between bars (60,6) and (67,6).
            scene.debugTeleportPlayer(64.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 440) {
            // Hall floor before hanging bars (80,4)/(88,4) and bar (76,9).
            scene.debugTeleportPlayer(78.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 520) {
            // Hall floor between bars 84/88 and 92.
            scene.debugTeleportPlayer(90.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 600) {
            // Step before the hidden-block room.
            scene.debugTeleportPlayer(100.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 680) {
            // Hidden-block room floor (106..113 hidden blocks rows 5/9).
            scene.debugTeleportPlayer(107.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 740) {
            // On the bridge (left of the col-131 Podoboo): Bloober Bowser
            // (135,10), bridge, lift (138,6), axe at (141,8).
            scene.debugTeleportPlayer(129.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 746) {
            // Touch the axe: bridge collapse, Bowser fall, retainer message,
            // then the WORLD 7-1 card.
            scene.debugGrabAxe();
        }
    }
    if (scenario == "w71") {
        if (frame == 100) {
            // Start view: tall castle, foreground wall cols 5/6, ground 0..72.
            // Clear the room's enemies so the staged teleports stay
            // deterministic.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 180) {
            // Cannon 19 (h2), bricks/query 27..29 with PowerBrick (27,5),
            // cannons 28 (double stack), qrow 39..42, cannon 36, hole 73 ahead.
            scene.debugTeleportPlayer(19.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 260) {
            // Pipe 76 + Piranha, bricks 62/63/66, hard (64,9), TenCoinBrick
            // (65,9), floating cannon 64, cannons 56 (double stack), cannon 68.
            scene.debugTeleportPlayer(47.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 340) {
            // Hammer Bros on bricks 82..88 rows 5/9, warp pipe 93 + Piranha,
            // hidden 1-Up (93,5).
            scene.debugTeleportPlayer(82.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 420) {
            // Underground bonus room (room 1): drop in at col 2; 19 coins in
            // rows 5/7/9 and the exit pipe cols 13..15 rows 11..12.
            scene.debugStartInRoom(superpixelroot::rules::LevelId::World71, 1);
        } else if (frame == 500) {
            // Back in the main room: pipe 109 + Piranha, cannon 104, return
            // pipe 115, cannon 122, bricks 134..138 rows 5/9 + Hammer Bros,
            // hard col 141.
            scene.debugStartInLevel(superpixelroot::rules::LevelId::World71);
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(105.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 580) {
            // Pipe 128 + Piranha, cannons 122/146 (double stack), bricks
            // 134..138, col 141, bricks (149,150,8), staircase 153..158.
            scene.debugTeleportPlayer(125.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 660) {
            // Jump board (151,11) -> PowerBrick (151,2), hole 152, bricks
            // (153,154,6), staircase 153..158.
            scene.debugTeleportPlayer(150.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 740) {
            // Second staircase 162..170 (heights 1..8,8), Buzzy (169,4),
            // flagpole 179 ahead.
            scene.debugTeleportPlayer(162.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 820) {
            // Flagpole 179 and end castle 183..187; hold right to clear.
            scene.debugTeleportPlayer(175.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w72") {
        if (frame == 160) {
            // Water room after the intro pipe: clear the 13 Bloopers and stage
            // the open start area (coral col 11, block row at 18).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(6.0f * 16.0f + 2.0f, 8.0f * 16.0f);
        } else if (frame == 300) {
            // First whirlpool pit (cols 66..70), solid columns 64/65/71/72
            // and the coins.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(55.0f * 16.0f + 2.0f, 7.0f * 16.0f);
        } else if (frame == 440) {
            // Page 5: checkpoint col 80 + water Cheep frenzy (cap 4) with the
            // coral/block cluster at cols 82..84 on screen.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(88.0f * 16.0f + 2.0f, 8.0f * 16.0f);
        } else if (frame == 760) {
            // Exit water pipe mouth at col 189, rows 7..8: swim right in.
            scene.debugTeleportPlayer(189.0f * 16.0f - 14.0f, 9.0f * 16.0f);
        } else if (frame == 800) {
            // Ending room: step off the arrival pipe for its Piranha.
            scene.debugTeleportPlayer(8.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 850) {
            // Run from the staircase to the flagpole at col 22.
            scene.debugTeleportPlayer(17.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w73") {
        if (frame == 100) {
            // Start view: short castle, ground 0..6, tree ledge 8..15, start
            // staircase 10..12. Clear placed enemies so the staged teleports
            // stay deterministic (enemies are re-added before their landmarks).
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(3.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 180) {
            // First tree ledge (8..15, row 13), start staircase 10..12.
            scene.debugTeleportPlayer(9.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 260) {
            // Mid bridge 15..30 deck row 10; rails non-solid row 9; pillar 31.
            scene.debugTeleportPlayer(16.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 340) {
            // Bridge 32..46 deck row 10; green Koopa at 39; coins 36..39.
            scene.debugAddEnemy(superpixelroot::rules::EnemyType::Koopa, 39, 10);
            scene.debugTeleportPlayer(32.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 420) {
            // Bridge 48..63 deck row 10; jumping green Paratroopa at 52;
            // coins 55..59 rows 5/6; pillars 63/68 ahead.
            scene.debugAddEnemy(superpixelroot::rules::EnemyType::ParatroopaGreen,
                                52, 10);
            scene.debugTeleportPlayer(53.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 500) {
            // Bridge 69..78 deck row 10; coins 72..75; pillar 79 + red Koopa.
            scene.debugAddEnemy(superpixelroot::rules::EnemyType::RedKoopa, 79, 10);
            scene.debugTeleportPlayer(72.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 580) {
            // Bridge 85..94 deck row 10; red Koopa at 95; coins 97..99; high
            // bridge 100..104 row 9 + ? block (102,5) ahead; pillars 99/105.
            scene.debugAddEnemy(superpixelroot::rules::EnemyType::RedKoopa, 95, 10);
            scene.debugTeleportPlayer(86.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 660) {
            // High bridge 100..104 deck row 9; ? block (102,5); coins 97..99
            // and 108..110; pillar 105; tree ledge 112..119 ahead.
            scene.debugTeleportPlayer(101.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 740) {
            // Tree ledge 112..119 row 13 (checkpoint 112); red Koopa at 119;
            // bridges 122..124 / 128..142 and coins 133..138 ahead.
            scene.debugAddEnemy(superpixelroot::rules::EnemyType::RedKoopa, 119, 13);
            scene.debugTeleportPlayer(113.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 820) {
            // Bridge 128..142 deck row 10; coins 133..138; flying green
            // Paratroopa ($10) at 140; pillar 143; low bridge 147..154 ahead.
            scene.debugAddEnemy(
                superpixelroot::rules::EnemyType::ParatroopaGreenFly, 140, 8);
            scene.debugTeleportPlayer(130.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 900) {
            // Low bridge 147..154 deck row 12; pillars 146/155; flying green
            // Paratroopa ($10) at 156 over the gap; bridge 160..167 ahead.
            scene.debugAddEnemy(
                superpixelroot::rules::EnemyType::ParatroopaGreenFly, 156, 10);
            scene.debugTeleportPlayer(148.0f * 16.0f + 2.0f, 12.0f * 16.0f);
        } else if (frame == 980) {
            // Bridge 160..167 deck row 10; pillar 168; short bridges
            // 171..172 / 175..176 / 179..180; coins 173..178; bridge 184..192.
            scene.debugTeleportPlayer(161.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 1060) {
            // Stone steps row_solid 193..196 row 12; pillars 193..195; tree
            // ledge 192..204 row 13; Stop_Frenzy col 197; staircase 208..216.
            scene.debugTeleportPlayer(194.0f * 16.0f + 2.0f, 12.0f * 16.0f);
        } else if (frame == 1140) {
            // End ground 207..236, foreground wall 228..236, tall castle
            // 230..234, flagpole 225; hold right into the flagpole.
            scene.debugTeleportPlayer(217.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w74") {
        if (frame == 110) {
            // Puzzle-1 marker A / pillar top (cols 27..31 row 10).
            scene.debugTeleportPlayer(28.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 160) {
            // Bottom corridor under the band; the run crosses check 1 at col
            // 47 on feet row 13 (pass).
            scene.debugTeleportPlayer(45.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 220) {
            // Row-10 walkway; the run crosses check 2 at col 63 (feet 10).
            scene.debugTeleportPlayer(60.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 280) {
            // Band top 70..91; the run crosses check 3 at col 79 (feet 6).
            scene.debugTeleportPlayer(75.0f * 16.0f + 2.0f, 6.0f * 16.0f);
        } else if (frame == 340) {
            // Band top 110..115; the run crosses check 4 at col 111 (feet 6).
            scene.debugTeleportPlayer(110.0f * 16.0f + 2.0f, 6.0f * 16.0f);
        } else if (frame == 400) {
            // Row-10 platform 124..130; the run crosses check 5 at col 127.
            scene.debugTeleportPlayer(124.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 460) {
            // Row-6 walkway 137..152; the run crosses check 6 at col 143.
            scene.debugTeleportPlayer(139.0f * 16.0f + 2.0f, 6.0f * 16.0f);
        } else if (frame == 520) {
            // First row-13 dip of the "teeth" section (cols 160..162).
            scene.debugTeleportPlayer(160.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 600) {
            // Row-10 block 163..165 before the gap teeth and flame stream.
            scene.debugTeleportPlayer(164.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 680) {
            // Row-10 block 168..175: camera reaches col 164 so the secondary
            // hard flame stream arms at col 182.
            scene.debugTeleportPlayer(170.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 760) {
            // Row-10 block before the boss pool: camera reaches col 181 so
            // Bowser (Hammer Bro) wakes and the flame stream disarms.
            scene.debugTeleportPlayer(187.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 840) {
            // On the bridge (cols 192..204 row 10), Podoboo 196 below,
            // Hammer Bro Bowser at (199,10), axe at (205,8).
            scene.debugTeleportPlayer(195.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 846) {
            // Touch the axe: bridge collapse, retainer message, then the
            // title reset (session unlock kept).
            scene.debugGrabAxe();
        }
    }
    if (scenario == "w81") {
        if (frame == 100) {
            // Start view: tall castle, foreground wall cols 5/6, ground 0..45.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 180) {
            // Reload the enemy table, then stage the Buzzy 18, the Goomba
            // groups 26/33 and the Piranha pipe 35.
            scene.debugStartInLevel(superpixelroot::rules::LevelId::World81);
            scene.debugTeleportPlayer(26.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 260) {
            // Gaps 46/48/51/54/57, Koopa group 46, coin (64,8).
            scene.debugTeleportPlayer(42.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 330) {
            // Pipes 76/82 + Piranhas, hidden 1-Up (80,8), Buzzy 81.
            scene.debugTeleportPlayer(74.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 400) {
            // Pipe 94 + Piranha, coin (98,8), warp pipe 104 ahead.
            scene.debugTeleportPlayer(92.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 460) {
            // Warp pipe 104 + guide and Piranha: dwell so the plant finishes
            // its 80-tick hide + 24-tick emerge before the warp.
            scene.debugTeleportPlayer(97.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 600) {
            // Enter the warp pipe 104 (Down held by the script): drop into the
            // underground bonus room (room 1) at col 2. Clear the main room's
            // enemies first so the pipe plants do not disturb the warp.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(104.0f * 16.0f + 10.0f, 9.0f * 16.0f);
        } else if (frame == 660) {
            // Underground bonus room: 17 coins, brick wall/row, TenCoinBrick
            // (12,9) and the exit pipe mouth cols 13..15.
            scene.debugTeleportPlayer(5.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 720) {
            // Walk right into the bonus exit mouth (Right held by the script)
            // and emerge from the main pipe 115/116.
            scene.debugTeleportPlayer(11.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 820) {
            // Reload the main room for the right half: return pipe 115, Koopa
            // group 127, Koopa 133 and pipe 140 ahead.
            scene.debugStartInLevel(superpixelroot::rules::LevelId::World81);
            scene.debugTeleportPlayer(130.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 900) {
            // Pillars 153/163, bricks row 5 154..161 (TenCoinBrick 158),
            // hidden coin (158,9), Paratroopa 161.
            scene.debugTeleportPlayer(152.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 980) {
            // Pillar 163, holes 169/171/174/176, Paratroopas 172/177,
            // brick row 184..191 ahead.
            scene.debugTeleportPlayer(164.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1060) {
            // Holes 174/176/179, brick row 184..191 (StarBrick 186),
            // gaps 197..201 ahead.
            scene.debugTeleportPlayer(178.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1140) {
            // Gaps 197/199/201, pillar 210, Koopa group 210, gaps 221..226.
            scene.debugTeleportPlayer(203.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1160) {
            // Keep the later environment stages deterministic.
            scene.debugClearEnemies();
        } else if (frame == 1220) {
            // Gaps 221..226 with coins 223/224, hole 237, pipe 238 ahead.
            scene.debugTeleportPlayer(216.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1300) {
            // Pipes 238/242/246, Goomba groups 235/260, Buzzy 254.
            scene.debugTeleportPlayer(230.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1380) {
            // Pipes 242/246 (h5), Goomba groups 260/267, staircase 275..280
            // ahead, narrow gap platform 293..294.
            scene.debugTeleportPlayer(248.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1460) {
            // Staircase 275..280, gaps 290..297 + coin platform 293..294,
            // pillars 303/307 ahead.
            scene.debugTeleportPlayer(262.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1540) {
            // Staircase 275..280 behind, gaps 290..292/295..297 + narrow
            // platform 293..294 with coins 291/296, pillars 303/307.
            scene.debugTeleportPlayer(286.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1620) {
            // Pillars 303/307, holes 314..318 + coins 316/317, holes 320..323.
            scene.debugTeleportPlayer(305.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1700) {
            // Pipes 344/355, pillar run 359..367 ahead (beyond col 255).
            scene.debugTeleportPlayer(338.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1780) {
            // Pillar run 359..367, flagpole 376, end castle 380..384.
            scene.debugTeleportPlayer(368.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1860) {
            // Flagpole 376 and end castle 380..384 with trailing ground
            // 385..388 (script holds Right from frame 1920 to clear).
            scene.debugTeleportPlayer(372.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w82") {
        if (frame == 100) {
            // Start view: short castle cols 0..4, start ground, staircase
            // 17..20 and wall 22..25. Reload the level for the full enemy set.
            scene.debugStartInLevel(superpixelroot::rules::LevelId::World82);
            scene.debugTeleportPlayer(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 170) {
            // Wall 22..25, ? row 29..32 on row 9, hole 36 ahead.
            scene.debugTeleportPlayer(27.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 220) {
            // Jump board (44,11), OneUpBrick (44,5), row-5 brick row 43..75.
            scene.debugTeleportPlayer(43.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 290) {
            // Bricks over the hole 78..79, cannons 85/93 ahead, row 5 bricks.
            scene.debugTeleportPlayer(70.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 360) {
            // Stacked cannons 93 (rows 10/12), PowerBrick (100,9), cannon 105,
            // Buzzy 111 ahead.
            scene.debugTeleportPlayer(99.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 430) {
            // Floating cannon (119,8), hard (119,9), TenCoinBrick (120,9),
            // Buzzy 111/121/123, cannon 125.
            scene.debugTeleportPlayer(116.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 500) {
            // Piranha pipe 142, gap 144..153 with islands 145/147, warp pipe
            // 156 ahead: dwell so the Piranha emerges before the warp.
            scene.debugTeleportPlayer(140.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 640) {
            // Enter the warp pipe 156 (Down held by the script): drop into
            // the underground bonus room (room 1) at col 2.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(156.0f * 16.0f + 10.0f, 9.0f * 16.0f);
        } else if (frame == 700) {
            // Bonus room (page 8): ceiling row 2 cols 4..10, coins rows 5/6,
            // 25 bricks + TenCoinBrick (14,7), exit pipe cols 13..15.
            scene.debugTeleportPlayer(5.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 740) {
            // Walk right into the bonus exit mouth (Right held by the script)
            // and emerge on the main pipe 163/164.
            scene.debugTeleportPlayer(11.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 820) {
            // Return pipe 163/164 behind, cannon 175, holes 174/176..178.
            scene.debugTeleportPlayer(168.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 880) {
            // Staircase 182..186 with Goombas (184,10)/(186,8), cannon stacks
            // 191, staircase 199..201 ahead.
            scene.debugTeleportPlayer(180.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 940) {
            // Cannon stacks 191 (rows 10/12), staircase 199..201, holes
            // 202/204..205.
            scene.debugTeleportPlayer(197.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 1000) {
            // Hard pillars 206/207, flagpole 216, short end castle 220..224.
            scene.debugTeleportPlayer(210.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w83") {
        if (frame == 100) {
            // Start view: short castle cols 0..4, start ground, foreground
            // wall ahead. Reload the level for the full enemy table.
            scene.debugStartInLevel(superpixelroot::rules::LevelId::World83);
            scene.debugTeleportPlayer(3.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 160) {
            // Cannon 18 (h2), Paratroopa 30 ahead, wall 24..31 on screen.
            scene.debugTeleportPlayer(20.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 220) {
            // Wall 24..31/37..50, cannon 34 (h3), pipe 53 ahead.
            scene.debugTeleportPlayer(35.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 280) {
            // Piranha pipe 53 (cols 53..54 rows 9..12), Hammer-Bro bricks
            // 60..67 rows 5/9 ahead: dwell for the Piranha emergence.
            scene.debugTeleportPlayer(52.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 410) {
            // Hammer-Bro brick rows 60..67 (PowerBrick 66,5), Hammer Bros
            // 63 (ground) and 65 (row 9), Piranha pipe 53 behind.
            scene.debugTeleportPlayer(60.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 470) {
            // Hard steps 71..74, holes 69..70/75..76, wall 79..84, cannon 86.
            scene.debugTeleportPlayer(78.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 530) {
            // Cannon 86, wall 88..93, Paratroopa 93, pillar 95, brick rows
            // 115..122 ahead.
            scene.debugTeleportPlayer(91.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 590) {
            // Pillars 109/110, Hammer-Bro rows 115..122 (PowerBrick 116,5),
            // Hammer Bros 117 (row 9) and 119, holes 124..125 ahead.
            scene.debugTeleportPlayer(113.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 650) {
            // Hole 128..129, wall 132..165, Koopa 137, Hammer Bro 146,
            // Piranha pipe 168 ahead.
            scene.debugTeleportPlayer(140.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 710) {
            // Hammer Bro 159, wall 172..191, Piranha pipe 168 (rows 10..12),
            // Hammer Bro 177 ahead: dwell for the Piranha emergence.
            scene.debugTeleportPlayer(165.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 830) {
            scene.debugClearEnemies();
        } else if (frame == 860) {
            // TenCoinBrick (190,9), end pit cols 197..207 with floating hard
            // blocks (198,11),(200,9),(202,7),(204..205,5).
            scene.debugTeleportPlayer(196.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 930) {
            // Floating blocks, end ground 208..228, flagpole 214, tall castle
            // 222..226 (script holds Right from frame 1020 to clear).
            scene.debugTeleportPlayer(209.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
    if (scenario == "w84") {
        if (frame == 100) {
            // Start view after the first pool: floor 11..18, lava pool 1
            // (cols 6..10) and pipe A (19..20). Reload the level for a fresh
            // camera and object table, then clear the main-room enemies.
            scene.debugStartInLevel(superpixelroot::rules::LevelId::World84);
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(12.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 150) {
            // Floor 21..50: warp pipe 51 (+ guide B) and lava pool 2 ahead.
            scene.debugTeleportPlayer(44.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 200) {
            // Raised block 62..65 top row 10: HoriPlatform (70,13) over pool 2
            // cols 66..74, pipe 81 ahead.
            scene.debugTeleportPlayer(63.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 250) {
            // Raised block 75..80 top row 10 and warp pipe 81 (rows 8..14)
            // before trigger 96.
            scene.debugTeleportPlayer(76.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 290) {
            // Stand on pipe 81 top and press Down (script): warp to exit C at
            // cols 115/116 (enterRoom disarms loop 96).
            scene.debugTeleportPlayer(81.0f * 16.0f + 10.0f, 8.0f * 16.0f);
        } else if (frame == 350) {
            // Exit C 115/116 behind, floor 117..121, pipe 122, warp pipe 132.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(118.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 400) {
            // Warp pipe 132 and deco pipe 142 (rows 10..14), floor 134..141.
            scene.debugTeleportPlayer(135.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 450) {
            // Warp pipe 152 on the row-9 bricks (cols 152..153, top row 6)
            // before trigger 176.
            scene.debugTeleportPlayer(157.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 500) {
            // Stand on pipe 152 top and press Down (script): warp to exit E at
            // cols 195/196 (enterRoom also disarms loop 176).
            scene.debugTeleportPlayer(152.0f * 16.0f + 10.0f, 6.0f * 16.0f);
        } else if (frame == 560) {
            // Raised block 206..211 top row 10: hard column 203, deco pipe
            // 204, warp pipe 212 (rows 7..14) and the next raised blocks.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(209.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 600) {
            // Raised block 224..227 top row 10 before warp pipe 228; pool 4
            // (cols 220..223) and raised block 230..255 top row 10 ahead,
            // still left of trigger 256.
            scene.debugTeleportPlayer(225.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 640) {
            // Stand on forward pipe 228 (top row 8) before trigger 256: the
            // camera reaches the flying Cheep frenzy window (cols 221..234)
            // and the raised block 230..255 top row 10 is on screen.
            scene.debugTeleportPlayer(228.0f * 16.0f + 10.0f, 8.0f * 16.0f);
        } else if (frame == 740) {
            // Underwater room (room 1) arrival from pipe 228: deco pipe cols
            // 3..4 (rows 11..14) and the water start.
            scene.debugTeleportPlayer(10.0f * 16.0f, 8.0f * 16.0f);
        } else if (frame == 770) {
            // Open water: fire bar (20,7), Blooper (28,13), fire bar (31,10).
            scene.debugTeleportPlayer(26.0f * 16.0f, 9.0f * 16.0f);
        } else if (frame == 790) {
            // Remove the Bloopers before they reach the staged hero.
            scene.debugClearEnemies();
        } else if (frame == 800) {
            // Bloopers (51,12)/(53,8) and fire bars (40,6)/(56,8).
            scene.debugAddEnemy(superpixelroot::rules::EnemyType::Blooper, 51, 12);
            scene.debugAddEnemy(superpixelroot::rules::EnemyType::Blooper, 53, 8);
            scene.debugTeleportPlayer(50.0f * 16.0f, 8.0f * 16.0f);
        } else if (frame == 815) {
            // Clear the water enemies; fire bars stay as hazards.
            scene.debugClearEnemies();
        } else if (frame == 835) {
            // Just past the right edge trigger column (x + width >= mouthX-2)
            // and clear of the fire-bar 64 sweep for the warp tick; hold Right
            // (script) to warp back to main exit H at cols 259/260.
            scene.debugTeleportPlayer(67.0f * 16.0f + 3.0f, 8.0f * 16.0f);
        } else if (frame == 900) {
            // Back in the castle (right of trigger 256): warp pipe 266, floor
            // 268..276, lava pool 5 (277..281) with Podoboo 279 ahead.
            scene.debugClearEnemies();
            scene.debugTeleportPlayer(270.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 950) {
            // Raised block 282..287 top row 10: camera target col 276 arms
            // the Bowser flame stream at col 293; pool 5/Podoboo on screen.
            scene.debugTeleportPlayer(282.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 1000) {
            // Further along the block: camera wakes real Bowser (col 295) and
            // disarms the flame stream; bridge 288..300 ahead.
            scene.debugTeleportPlayer(285.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 1015) {
            // Bowser bridge cols 288..300 row 10, real Bowser (295,10), chain
            // (300,9), axe (301,8), retainer 313.
            scene.debugTeleportPlayer(290.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 1025) {
            // Touch the axe: bridge collapse, Bowser falls, 5-line Princess
            // ending (B on the last line returns to the title).
            scene.debugGrabAxe();
        }
    }
    if (scenario == "w23") {
        if (frame == 120) {
            // First bridge (cols 15..30) on the solid deck row 10.
            scene.debugTeleportPlayer(20.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 220) {
            // Bridge at cols 85..94 with the pillar pair and coins 97..99.
            scene.debugTeleportPlayer(88.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 300) {
            // High bridge (cols 100..104, deck row 9) with the power-up ?
            // block at (102,5) and its coins on screen.
            scene.debugTeleportPlayer(99.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        } else if (frame == 360) {
            // Fresh run on the bridge at cols 128..142: the airborne red
            // Cheep-cheep frenzy has been active since the col 26 page.
            scene.debugStartInLevel(superpixelroot::rules::LevelId::World23);
            scene.debugTeleportPlayer(137.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        } else if (frame == 560) {
            // End tree ledge (cols 192..204): camera passes the col 197 stop
            // object so the frenzy ends before the stone steps.
            scene.debugTeleportPlayer(204.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        } else if (frame == 620) {
            // End ground after the staircase, before the flagpole (col 225).
            scene.debugTeleportPlayer(218.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        }
    }
}

void applyScript(const std::string& scenario, int frame, InputState& in) {
    in = InputState{};
    if (scenario == "title") {
        if (frame >= 10 && frame < 12) in.start = true;
        return;
    }
    if (scenario == "trampoline") {
        // Fresh A press during the compression (first frame of stage 2) for
        // the high bounce; release after the plate starts rebounding.
        in.jump = (frame >= 5 && frame < 9);
        return;
    }
    if (scenario == "castle") {
        return;  // hazards animate on their own
    }
    if (scenario == "boss") {
        return;  // boss cycles on its own; the axe is grabbed mid-run
    }
    if (scenario == "ending") {
        // B after the Princess ending unlocks the world select, then B on the
        // title cycles the selected world.
        in.run = (frame >= 360 && frame < 363) || (frame >= 400 && frame < 403);
        return;
    }
    if (scenario == "underwater") {
        // A pulse every 70 frames: one swim stroke, then the hero sinks; the
        // current pulls him toward its centre every other tick.
        in.jump = (frame % 70) < 4;
        return;
    }
    if (scenario == "leaping") {
        return;  // leaping red Cheep-cheeps arc on their own
    }
    if (scenario == "buzzy") {
        // Hard Mode 1-1: run right and pulse jumps to reach the Buzzies.
        in.right = true;
        in.run = true;
        in.jump = (frame % 48) < 12;
        return;
    }
    if (scenario == "hardmode") {
        // Jump over the two Buzzy Beetles walking in from the right ground.
        in.jump = (frame >= 12 && frame < 24) || (frame >= 34 && frame < 46);
        return;
    }
    if (scenario == "hammerbro") {
        return;  // the Hammer Bro pair hops and throws on its own
    }
    if (scenario == "lakitu") {
        in.right = true;  // walk right so the cloud follows and drops eggs
        return;
    }
    if (scenario == "bulletbill") {
        return;  // the cannon fires on its own while the hero stands nearby
    }
    if (scenario == "vine" || scenario == "climb") {
        // Walk under the vine block at col 8, bump it, step left, jump onto
        // the block top and hold Up to climb as the beanstalk grows; once in
        // Coin Heaven walk right over the coins and off the cloud gap.
        if (frame < 69) in.right = true;
        if (frame >= 100 && frame < 108) in.jump = true;
        if (frame >= 130 && frame < 155) in.left = true;
        if (frame >= 185 && frame < 260) in.jump = true;
        if (frame >= 190 && frame < 202) in.right = true;
        if (frame >= 270 && frame < 600) in.up = true;
        if (frame >= 620) in.right = true;
        return;
    }
    if (scenario == "anim") {
        // 1-1 start: run right to top speed then reverse to skid (small);
        // switch to the big hero and repeat; the death staging happens in
        // applyMidRun so the lava only appears under the hero at the end.
        if (frame >= 30 && frame < 80) { in.right = true; in.run = true; }
        if (frame >= 80 && frame < 104) { in.left = true; in.run = true; }
        if (frame >= 130 && frame < 180) { in.right = true; in.run = true; }
        if (frame >= 180 && frame < 204) { in.left = true; in.run = true; }
        return;
    }
    if (scenario == "water") {
        // Swimming foes (gray/red Cheep-cheeps, Blooper) move on their own;
        // the hero paddles every 70 frames and backs off left for the first
        // 40 frames so the fish approach without touching him in the capture.
        in.left = frame < 40;
        in.jump = (frame % 70) < 4;
        return;
    }
    if (scenario == "pause") {
        // Start pauses at frame 10 (inputs are still fed while paused to
        // prove the freeze); Start again at frame 50 resumes the run.
        if (frame == 10 || frame == 50) {
            in.start = true;
            return;
        }
        in.right = true;
        in.run = true;
        if (frame > 10 && frame < 50) in.jump = true;
        return;
    }
    if (scenario == "idle") {
        return;
    }
    if (scenario == "walk") {
        in.right = true;
        return;
    }
    if (scenario == "pipe") {
        // Stand on the 1-1 warp pipe and hold Down: the hero sinks into the
        // pipe while the foreground pipe layer clips him behind its art.
        if (frame >= 2) in.down = true;
        return;
    }
    if (scenario == "viewer") {
        // Drive the frozen viewer through its controls: pan 1-1 (fast), Down
        // to the bonus room, Start to 1-2, Down to the underground room.
        if (frame < 60) { in.right = true; in.run = true; }
        else if (frame == 60) in.down = true;
        else if (frame > 60 && frame < 100) { in.right = true; in.run = true; }
        else if (frame == 100) in.start = true;
        else if (frame > 100 && frame < 140) { in.right = true; in.run = true; }
        else if (frame == 140) in.down = true;
        else if (frame > 140) { in.right = true; in.run = true; }
        return;
    }
    if (scenario == "bonus") {
        // Start in the bonus room: run right onto the brick block and the
        // exit pipe, step left off the pipe into the gap (falls to the
        // floor), run right into the pipe mouth (exit warp to overworld),
        // then run/jump through the overworld.
        if (frame < 100) {
            in.right = true;
            in.run = true;
        } else if (frame < 135) {
            in.left = true;
        } else {
            in.right = true;
            in.run = true;
            if (frame >= 240) in.jump = ((frame - 240) % 48) < 12;
        }
        return;
    }
    if (scenario == "full") {
        if (frame < 60) {
            return;
        }
        if (frame < 180) {
            in.right = true;
            return;
        }
        const int f = frame - 180;
        in.right = true;
        in.run = true;
        in.jump = (f % 48) < 12;
        return;
    }
    if (scenario == "star") {
        // Jump under the star brick (101,9), then walk right to chase the
        // bouncing Starman and pick it up.
        if (frame >= 2 && frame < 46) in.jump = true;
        if (frame >= 46) in.right = true;
        return;
    }
    if (scenario == "fireworks") {
        return;
    }
    if (scenario == "w24") {
        if (frame < 110) {
            // Start room: run off the step and hop toward the first pool.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        }
        // After frame 110 the mid-run hook stages the hero at each landmark;
        // hazard contact snapping / the axe grab are staged deterministically.
        return;
    }
    if (scenario == "w32") {
        // Stand still before the first staging teleport: a 100-frame run
        // would meet the Koopa walking left from col 17.
        return;
    }
    if (scenario == "w31" || scenario == "w33" || scenario == "w34" ||
        scenario == "w41" || scenario == "w42" || scenario == "w43") {
        if (frame < 100) {
            // Start area: run right and hop; after frame 100 the mid-run
            // hook stages the hero at each landmark.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        } else if (scenario == "w41" && frame >= 1220) {
            // Run right into the flagpole at col 225.
            in.right = true;
            in.run = true;
        } else if (scenario == "w42" && frame >= 1580) {
            // Run right into the ending flagpole at col 22.
            in.right = true;
            in.run = true;
        } else if (scenario == "w43" && frame >= 1060) {
            // Run right into the flagpole at col 147.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w44") {
        if (frame < 100) {
            // Idle on the start stair (the opening pits are covered by the
            // first frames of the host layout test); after frame 100 the
            // mid-run hook stages the loop checks.
        } else if (frame >= 100 && frame < 135) {
            // Loop 1 pass: walk the row-6 plateau across the col-74 trigger.
            in.right = true;
            in.run = true;
        } else if (frame >= 180 && frame < 220) {
            // Loop 1 fail: run the corridor (ground row 13) across col 74.
            in.right = true;
            in.run = true;
        } else if (frame >= 250 && frame < 285) {
            // Loop 1 re-pass on the plateau.
            in.right = true;
            in.run = true;
        } else if (frame >= 360 && frame < 400) {
            // Loop 2 pass: run the tunnel floor across col 142.
            in.right = true;
            in.run = true;
        } else if (frame >= 446 && frame < 456) {
            // Loop 2 fail: stand on the middle walkway at col 142.
            in.right = true;
            in.run = true;
        } else if (frame >= 500 && frame < 510) {
            // Loop 2 re-pass on the tunnel floor.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w51") {
        if (frame < 100) {
            // Stand still on the start ground; after frame 100 the mid-run
            // hook stages the hero at each landmark.
        } else if (frame >= 900) {
            // Run right into the flagpole at col 199.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w52") {
        if (frame < 100) {
            // Stand still on the start ground; the mid-run hook stages the
            // landmarks from frame 100 on.
        } else if (frame >= 580 && frame < 640) {
            // Run right into the flagpole at col 200.
            in.right = true;
            in.run = true;
        } else if (frame >= 1020 && frame < 1100) {
            // Swim right into the water exit pipe mouth at col 62.
            in.right = true;
            in.jump = ((frame - 1020) % 30) < 4;
        } else if (frame >= 1400) {
            // Run right off the col 62 cloud gap into the main-room exit.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w53") {
        if (frame < 100) {
            // Start ground: run right and hop; after frame 100 the mid-run
            // hook stages the hero at each landmark.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        } else if (frame >= 1060) {
            // Run right into the flagpole at col 152.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w54") {
        if (frame < 110) {
            // Start stairs: run right and hop; after frame 110 the mid-run
            // hook stages the hero at each landmark.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        }
        return;
    }
    if (scenario == "w61") {
        if (frame < 100) {
            // Stand still on the start ground; after frame 100 the mid-run
            // hook stages the hero at each landmark.
        } else if (frame >= 1060) {
            // Run right into the flagpole at col 186.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w62") {
        if (frame < 100) {
            // Stand still on the start ground; the mid-run hook stages the
            // main-room landmarks and the four sub-rooms.
        } else if (frame >= 1300) {
            // Run right into the flagpole at col 216.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w63") {
        if (frame < 100) {
            // Start ground: run right and hop; after frame 100 the mid-run
            // hook stages the hero at each landmark.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        } else if (frame >= 1140) {
            // Run right into the flagpole at col 167.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w64") {
        if (frame < 110) {
            // Start stairs: run right and hop; after frame 110 the mid-run
            // hook stages the hero at each landmark.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        }
        return;
    }
    if (scenario == "w71") {
        if (frame >= 900) {
            // Run right into the flagpole at col 179.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w72") {
        if (frame < 160) {
            // Intro room: the pipe walk is autonomous.
        } else if (frame < 300) {
            // Swim right across the opening water stretch.
            in.right = true;
            in.jump = ((frame - 160) % 50) < 6;
        } else if (frame < 440) {
            // Swim past the first whirlpool/pillar pair.
            in.right = true;
            in.jump = ((frame - 300) % 50) < 6;
        } else if (frame < 760) {
            // Hover around page 5 while the Cheep-cheep frenzy spawns.
            in.jump = ((frame - 440) % 60) < 6;
        } else if (frame < 790) {
            // Swim right into the exit pipe mouth (rows 7..8).
            in.right = true;
        } else if (frame < 850) {
            // End room arrival on the pipe, then step off for the Piranha.
        } else {
            // Run at the flagpole; a jump near the base clears the solid base.
            in.right = true;
            in.run = true;
            in.jump = ((frame - 850) % 40) < 12;
        }
        return;
    }
    if (scenario == "w73") {
        if (frame < 100) {
            // Start ground: run right and hop; after frame 100 the mid-run
            // hook stages the hero at each landmark.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        } else if (frame >= 1140) {
            // Run right into the flagpole at col 225.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w74") {
        if (frame < 110) {
            // Start stairs: run right and hop; after frame 110 the mid-run
            // hook stages the hero and walks across each loop check.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        } else if (frame < 160) {
            in.right = true;
            in.run = true;
        } else if (frame >= 160 && frame < 216) {
            in.right = true;
            in.run = true;
        } else if (frame >= 220 && frame < 272) {
            in.right = true;
            in.run = true;
        } else if (frame >= 280 && frame < 338) {
            in.right = true;
            in.run = true;
        } else if (frame >= 340 && frame < 376) {
            in.right = true;
            in.run = true;
        } else if (frame >= 400 && frame < 456) {
            in.right = true;
            in.run = true;
        } else if (frame >= 460 && frame < 512) {
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w81") {
        if (frame < 100) {
            // Stand still on the start ground; the mid-run hook stages the
            // hero at each landmark.
        } else if (frame >= 600 && frame < 636) {
            // Hold Down on the warp pipe 104 top: sink in and drop into the
            // underground bonus room (room 1) at col 2.
            in.down = true;
        } else if (frame >= 720 && frame < 762) {
            // Walk right into the bonus exit mouth (local col 13, rows
            // 11..12) and emerge on the main return pipe 115/116.
            in.right = true;
        } else if (frame >= 1920) {
            // Run right into the flagpole at col 376.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w82") {
        if (frame < 100) {
            // Start ground: run right and hop; the mid-run hook stages the
            // hero at each landmark.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        } else if (frame >= 640 && frame < 676) {
            // Hold Down on the warp pipe 156 top: drop into the underground
            // bonus room (room 1) at col 2.
            in.down = true;
        } else if (frame >= 740 && frame < 790) {
            // Walk right into the bonus exit mouth and emerge on pipe 163/164.
            in.right = true;
        } else if (frame >= 1060) {
            // Run right into the flagpole at col 216.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w83") {
        if (frame < 100) {
            // Start ground: run right and hop; the mid-run hook stages the
            // hero at each landmark.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        } else if (frame >= 1020) {
            // Run right into the flagpole at col 214.
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w84") {
        if (frame < 100) {
            // Start stairs: run right and hop over the start stairs and the
            // first lava pool (the mid-run hook reloads the start view).
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        } else if (frame >= 290 && frame < 326) {
            // Hold Down on pipe 81 top: forward warp to exit C (cols 115/116).
            in.down = true;
        } else if (frame >= 500 && frame < 536) {
            // Hold Down on pipe 152 top: forward warp to exit E (cols 195/196).
            in.down = true;
        } else if (frame >= 670 && frame < 706) {
            // Hold Down on forward pipe 228 (still left of trigger 256):
            // warp into the underwater room (room 1).
            in.down = true;
        } else if (frame >= 835 && frame < 880) {
            // Swim right into the water side exit mouth at local x=68 rows
            // 7..8; emerge on main pipe H at cols 259/260 (right of 256).
            in.right = true;
        }
        return;
    }
    if (scenario == "w23") {
        if (frame < 120) {
            // Start ground, castle and first tree ledge: run and hop.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        } else if (frame < 190) {
            // First bridge across cols 20..30.
            in.right = true;
            in.run = true;
        } else if (frame < 220) {
            // Rest on the bridge before the next stage.
        } else if (frame < 260) {
            // Bridge at cols 88..94.
            in.right = true;
            in.run = true;
        } else if (frame < 300) {
            // Rest before the high bridge.
        } else if (frame < 330) {
            // High bridge from the col 99 pillar toward the col 102 ? block.
            in.right = true;
            in.run = true;
        } else if (frame < 620) {
            // Idle on the bridge/tree ledge while Cheep-cheeps leap past.
        } else {
            // Run and jump to the flagpole base at col 225.
            in.right = true;
            in.run = true;
            in.jump = ((frame - 620) % 40) < 12;
        }
        return;
    }
    if (scenario == "w21") {
        if (frame < 300) {
            // Start room: run right and jump up the col 20..24 staircase,
            // past the first pipes, then from col 97 over the warp pipe 103.
            in.right = true;
            in.run = true;
            in.jump = (frame % 44) < 12;
        } else if (frame < 390) {
            // Underground bonus room: drop in at col 2 and stand on the floor.
        } else if (frame < 460) {
            // Run right along the floor into the exit pipe mouth (no
            // jumping so the hero stays on the ground and warps).
            in.right = true;
            in.run = true;
        } else if (frame < 560) {
            // Emerged on the main pipe at 115; run/jump right past the pipes
            // at 122/126/130.
            in.right = true;
            in.run = true;
            in.jump = (frame % 48) < 12;
        } else if (frame < 640) {
            // Coin Heaven: drop in at col 2 and land on the cloud floor.
        } else if (frame < 656) {
            // Build up run speed toward the col 4 hole.
            in.right = true;
            in.run = true;
        } else if (frame < 800) {
            // Jump the col 4 hole and run right past the coins and the lift.
            in.right = true;
            in.run = true;
            in.jump = (frame < 668);
        } else if (frame < 900) {
            // At 800 the mid-run hook places the hero at col 60; run off the
            // col 62 gap into the cloud exit (returns to main room page 10).
            in.right = true;
            in.run = true;
        }
        return;
    }
    if (scenario == "w22") {
        if (frame < 160) {
            // Intro room: the pipe walk is autonomous.
        } else if (frame < 300) {
            // Swim right across the opening water stretch.
            in.right = true;
            in.jump = ((frame - 160) % 50) < 6;
        } else if (frame < 440) {
            // Swim past the first whirlpool/pillar pair.
            in.right = true;
            in.jump = ((frame - 300) % 50) < 6;
        } else if (frame < 760) {
            // Hover around page 5 while the Cheep-cheep frenzy spawns.
            in.jump = ((frame - 440) % 60) < 6;
        } else if (frame < 790) {
            // Swim right into the exit pipe mouth (rows 7..8).
            in.right = true;
        } else if (frame < 850) {
            // End room arrival on the pipe, then step off for the Piranha.
        } else {
            // Run at the flagpole; a jump near the base clears the solid base
            // block so the pole grab triggers.
            in.right = true;
            in.run = true;
            in.jump = ((frame - 850) % 40) < 12;
        }
        return;
    }
    if (scenario == "w12" || scenario == "w13" || scenario == "w14" ||
        scenario == "underground") {
        // Run right and pulse jumps: crosses the start pipe warp into the
        // underground room (w12), the World 1-3 islands (w13) or the World
        // 1-4 castle stairs/lava (w14).
        in.right = true;
        in.run = true;
        in.jump = (frame % 48) < 12;
        return;
    }
    // runjump (default)
    in.right = true;
    in.run = true;
    in.jump = (frame % 48) < 12;
}

int defaultFrames(const std::string& scenario) {
    if (scenario == "idle") return 300;
    if (scenario == "walk") return 300;
    if (scenario == "pipe") return 45;
    if (scenario == "viewer") return 160;
    if (scenario == "bonus") return 600;
    if (scenario == "full") return 1200;
    if (scenario == "auto") return 3600;
    if (scenario == "w12") return 1200;
    if (scenario == "w13") return 900;
    if (scenario == "w14") return 900;
    if (scenario == "w21") return 960;
    if (scenario == "w22") return 1150;
    if (scenario == "w23") return 1000;
    if (scenario == "w24") return 1050;
    if (scenario == "w31") return 1100;
    if (scenario == "w32") return 760;
    if (scenario == "w33") return 1000;
    if (scenario == "w34") return 1100;
    if (scenario == "w41") return 1320;
    if (scenario == "w42") return 1900;
    if (scenario == "w43") return 1200;
    if (scenario == "w44") return 1000;
    if (scenario == "w51") return 1240;
    if (scenario == "w52") return 1500;
    if (scenario == "w53") return 1200;
    if (scenario == "w54") return 1100;
    if (scenario == "w61") return 1240;
    if (scenario == "w62") return 1400;
    if (scenario == "w63") return 1240;
    if (scenario == "w64") return 1100;
    if (scenario == "w71") return 1240;
    if (scenario == "w72") return 1150;
    if (scenario == "w73") return 1260;
    if (scenario == "w74") return 1400;
    if (scenario == "w81") return 2500;
    if (scenario == "w82") return 1300;
    if (scenario == "w83") return 1300;
    if (scenario == "w84") return 1500;
    if (scenario == "underground") return 900;
    if (scenario == "slide") return 240;
    if (scenario == "crawl") return 300;
    if (scenario == "star") return 260;
    if (scenario == "fireworks") return 900;
    if (scenario == "title") return 300;
    if (scenario == "trampoline") return 90;
    if (scenario == "castle") return 90;
    if (scenario == "boss") return 320;
    if (scenario == "ending") return 420;
    if (scenario == "underwater") return 200;
    if (scenario == "leaping") return 220;
    if (scenario == "water") return 70;
    if (scenario == "buzzy") return 200;
    if (scenario == "hardmode") return 120;
    if (scenario == "hammerbro") return 100;
    if (scenario == "lakitu") return 280;
    if (scenario == "bulletbill") return 110;
    if (scenario == "vine") return 820;
    if (scenario == "climb") return 430;
    if (scenario == "anim") return 280;
    if (scenario == "pause") return 80;
    return 900;
}

// Closed-loop autoplay bot: holds Right+Run and jumps when the rules map shows
// a pit or a wall right ahead. Uses only the engine-free World state, so it
// exercises the same path a player does (input -> rules -> physics -> draw).
void applyAuto(const superpixelroot::rules::World& w, int& jumpFrames, InputState& in) {
    in = InputState{};
    if (w.phase == superpixelroot::rules::Phase::LevelComplete ||
        w.phase == superpixelroot::rules::Phase::GameOver ||
        w.phase == superpixelroot::rules::Phase::Title) {
        in.start = true;
        return;
    }
    if (w.phase == superpixelroot::rules::Phase::WorldCard) return;
    in.right = true;
    in.run = true;
    const auto& p = w.player;
    if (w.phase == superpixelroot::rules::Phase::Playing && p.onGround && jumpFrames == 0) {
        const int col = static_cast<int>((p.x + static_cast<float>(p.width) * 0.5f) / 16.0f);
        const int floorRow = static_cast<int>((p.y + static_cast<float>(p.height) + 0.5f) / 16.0f);
        const int bodyTopRow = static_cast<int>((p.y + 1.0f) / 16.0f);
        const int bodyBottomRow = static_cast<int>((p.y + static_cast<float>(p.height) - 2.0f) / 16.0f);
        bool pit = false;
        for (int dx = 1; dx <= 2; ++dx) {
            if (!w.isCellSolid(col + dx, floorRow)) pit = true;
        }
        bool wall = w.isCellSolid(col + 1, bodyTopRow) ||
                    w.isCellSolid(col + 1, bodyBottomRow);
        // Jump early over an enemy walking ahead at the same ground level.
        bool enemyAhead = false;
        const float feet = p.y + static_cast<float>(p.height);
        for (int i = 0; i < w.enemyCount; ++i) {
            const superpixelroot::rules::Enemy& e = w.enemies[i];
            if (e.state != superpixelroot::rules::EnemyState::Walk &&
                e.state != superpixelroot::rules::EnemyState::ShellIdle &&
                e.state != superpixelroot::rules::EnemyState::ShellMoving) {
                continue;
            }
            const float eFeet = e.y + static_cast<float>(e.h);
            if (e.x + static_cast<float>(e.w) > p.x + 2.0f &&
                e.x < p.x + 84.0f &&
                eFeet > feet - 32.0f && eFeet < feet + 32.0f) {
                enemyAhead = true;
            }
        }
        if (pit || wall || enemyAhead) jumpFrames = 26;
    }
    if (jumpFrames > 0) {
        in.jump = true;
        --jumpFrames;
    }
}

// Crouch-slide harness: big hero runs right along the 1-2 underground floor
// toward the low brick overhang at cols 54..55 (row 11 solid, row 12 free =
// one-tile-high gap). `slide` crouches before the overhang and releases Down
// mid-gap (the hero must stay crouched while the brick is above him); `crawl`
// presses Down only after stopping at the wall (crawl fallback).
void applySlide(const superpixelroot::rules::World& w, bool crawl, InputState& in) {
    in = InputState{};
    in.right = true;
    in.run = true;
    const float x = w.player.x;
    if (crawl) {
        if (x > 851.5f && x < 56.0f * 16.0f + 12.0f) in.down = true;
    } else if (x > 54.0f * 16.0f - 44.0f && x < 54.0f * 16.0f + 8.0f) {
        in.down = true;
    }
}

struct Stats {
    double mean = 0.0;
    double p50 = 0.0;
    double p95 = 0.0;
    double p99 = 0.0;
    double max = 0.0;
};

Stats summarize(std::vector<double> v) {
    Stats s;
    if (v.empty()) return s;
    double sum = 0.0;
    for (double x : v) sum += x;
    s.mean = sum / static_cast<double>(v.size());
    std::sort(v.begin(), v.end());
    auto pct = [&](double p) {
        const size_t idx = static_cast<size_t>(p * static_cast<double>(v.size() - 1) + 0.5);
        return v[std::min(idx, v.size() - 1)];
    };
    s.p50 = pct(0.50);
    s.p95 = pct(0.95);
    s.p99 = pct(0.99);
    s.max = v.back();
    return s;
}

bool writePpm(const std::string& path, const uint16_t* fb, int w, int h) {
    if (fb == nullptr) return false;
    FILE* f = std::fopen(path.c_str(), "wb");
    if (f == nullptr) return false;
    std::fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; ++i) {
        const uint16_t c = fb[i];
        const uint8_t rgb[3] = {
            static_cast<uint8_t>(((c >> 11) & 0x1F) * 255 / 31),
            static_cast<uint8_t>(((c >> 5) & 0x3F) * 255 / 63),
            static_cast<uint8_t>((c & 0x1F) * 255 / 31),
        };
        std::fwrite(rgb, 1, 3, f);
    }
    std::fclose(f);
    return true;
}

}  // namespace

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
    if (frames <= 0) frames = defaultFrames(scenario);

    if (!window) {
        SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
        SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    }

    if (scenario == "viewer") {
        superPixelrootScene.setViewerMode(true);
        const bool world84 = (levelArg == "8-4" || levelArg == "84");
        const bool world83 = (levelArg == "8-3" || levelArg == "83");
        const bool world82 = (levelArg == "8-2" || levelArg == "82");
        const bool world81 = (levelArg == "8-1" || levelArg == "81");
        const bool world74 = (levelArg == "7-4" || levelArg == "74");
        const bool world73 = (levelArg == "7-3" || levelArg == "73");
        const bool world72 = (levelArg == "7-2" || levelArg == "72");
        const bool world71 = (levelArg == "7-1" || levelArg == "71");
        const bool world64 = (levelArg == "6-4" || levelArg == "64");
        const bool world63 = (levelArg == "6-3" || levelArg == "63");
        const bool world62 = (levelArg == "6-2" || levelArg == "62");
        const bool world61 = (levelArg == "6-1" || levelArg == "61");
        const bool world54 = (levelArg == "5-4" || levelArg == "54");
        const bool world53 = (levelArg == "5-3" || levelArg == "53");
        const bool world52 = (levelArg == "5-2" || levelArg == "52");
        const bool world51 = (levelArg == "5-1" || levelArg == "51");
        const bool world44 = (levelArg == "4-4" || levelArg == "44");
        const bool world43 = (levelArg == "4-3" || levelArg == "43");
        const bool world42 = (levelArg == "4-2" || levelArg == "42");
        const bool world41 = (levelArg == "4-1" || levelArg == "41");
        const bool world34 = (levelArg == "3-4" || levelArg == "34");
        const bool world33 = (levelArg == "3-3" || levelArg == "33");
        const bool world32 = (levelArg == "3-2" || levelArg == "32");
        const bool world31 = (levelArg == "3-1" || levelArg == "31");
        const bool world24 = (levelArg == "2-4" || levelArg == "24");
        const bool world23 = (levelArg == "2-3" || levelArg == "23");
        const bool world22 = (levelArg == "2-2" || levelArg == "22");
        const bool world21 = (levelArg == "2-1" || levelArg == "21");
        const bool world14 = (levelArg == "1-4" || levelArg == "14" ||
                              levelArg == "4");
        const bool world13 = (levelArg == "1-3" || levelArg == "13" ||
                              levelArg == "3");
        const bool world12 = (levelArg == "1-2" || levelArg == "12" ||
                              levelArg == "2");
        superPixelrootScene.setStartLevel(
            world84 ? superpixelroot::rules::LevelId::World84
            : world83 ? superpixelroot::rules::LevelId::World83
            : world82 ? superpixelroot::rules::LevelId::World82
            : world81 ? superpixelroot::rules::LevelId::World81
            : world74 ? superpixelroot::rules::LevelId::World74
            : world73 ? superpixelroot::rules::LevelId::World73
            : world72 ? superpixelroot::rules::LevelId::World72
            : world71 ? superpixelroot::rules::LevelId::World71
            : world64 ? superpixelroot::rules::LevelId::World64
            : world63 ? superpixelroot::rules::LevelId::World63
            : world62 ? superpixelroot::rules::LevelId::World62
            : world61 ? superpixelroot::rules::LevelId::World61
            : world54 ? superpixelroot::rules::LevelId::World54
            : world53 ? superpixelroot::rules::LevelId::World53
            : world52 ? superpixelroot::rules::LevelId::World52
            : world51 ? superpixelroot::rules::LevelId::World51
            : world44 ? superpixelroot::rules::LevelId::World44
            : world43 ? superpixelroot::rules::LevelId::World43
            : world42 ? superpixelroot::rules::LevelId::World42
            : world41 ? superpixelroot::rules::LevelId::World41
            : world34 ? superpixelroot::rules::LevelId::World34
            : world33 ? superpixelroot::rules::LevelId::World33
            : world32 ? superpixelroot::rules::LevelId::World32
            : world31 ? superpixelroot::rules::LevelId::World31
            : world24 ? superpixelroot::rules::LevelId::World24
            : world23 ? superpixelroot::rules::LevelId::World23
            : world22 ? superpixelroot::rules::LevelId::World22
            : world21 ? superpixelroot::rules::LevelId::World21
            : world14 ? superpixelroot::rules::LevelId::World14
            : world13 ? superpixelroot::rules::LevelId::World13
            : world12 ? superpixelroot::rules::LevelId::World12
                      : superpixelroot::rules::LevelId::World11);
    }
    if (debugInvincible) {
        superPixelrootScene.setDebugInvincible(true);
    }
    if (startLives > 0) {
        const int clamped = startLives > 250 ? 250 : startLives;
        superPixelrootScene.setDebugLives(static_cast<uint8_t>(clamped));
    }
    engine.init();
    engine.setScene(&superPixelrootScene);
    if (scenario == "viewer") {
        // Viewer init already loaded and revealed the start room.
    } else if (scenario == "bonus") {
        superPixelrootScene.debugStartInBonusRoom();
    } else if (scenario == "pipe") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugTeleportPlayer(57.0f * 16.0f + 2.0f,
                                                9.0f * 16.0f);
    } else if (scenario == "w12") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World12);
    } else if (scenario == "w13") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World13);
    } else if (scenario == "w14") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World14);
    } else if (scenario == "w21") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World21);
    } else if (scenario == "w22") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World22);
    } else if (scenario == "w23") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World23);
    } else if (scenario == "w24") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World24);
    } else if (scenario == "w31") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World31);
    } else if (scenario == "w32") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World32);
    } else if (scenario == "w33") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World33);
    } else if (scenario == "w34") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World34);
    } else if (scenario == "w41") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World41);
    } else if (scenario == "w42") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World42);
    } else if (scenario == "w43") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World43);
    } else if (scenario == "w44") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World44);
    } else if (scenario == "w51") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World51);
    } else if (scenario == "w52") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World52);
    } else if (scenario == "w53") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World53);
    } else if (scenario == "w54") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World54);
    } else if (scenario == "w61") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World61);
    } else if (scenario == "w62") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World62);
    } else if (scenario == "w63") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World63);
    } else if (scenario == "w64") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World64);
    } else if (scenario == "w71") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World71);
    } else if (scenario == "w72") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World72);
    } else if (scenario == "w73") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World73);
    } else if (scenario == "w74") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World74);
    } else if (scenario == "w81") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World81);
    } else if (scenario == "w82") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World82);
    } else if (scenario == "w83") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World83);
    } else if (scenario == "w84") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World84);
    } else if (scenario == "underground") {
        superPixelrootScene.debugStartInRoom(superpixelroot::rules::LevelId::World12, 1);
    } else if (scenario == "slide" || scenario == "crawl") {
        superPixelrootScene.debugStartInRoom(superpixelroot::rules::LevelId::World12, 1);
        superPixelrootScene.debugClearEnemies();  // Goombas at cols 48/50 guard the run-up
        superPixelrootScene.debugTeleportPlayer(48.0f * 16.0f, 13.0f * 16.0f);
        superPixelrootScene.debugSetPlayerBig(true);
    } else if (scenario == "star") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugTeleportPlayer(101.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        superPixelrootScene.debugSetPlayerBig(true);
    } else if (scenario == "fireworks") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
        superPixelrootScene.debugSetTimeLeft(393);
        // Airborne just left of the pole (col 198), like the rules test.
        superPixelrootScene.debugTeleportPlayer(3160.0f, 165.0f);
    } else if (scenario == "trampoline") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugAddTrampoline(10, 11);
        superPixelrootScene.debugTeleportPlayer(10.0f * 16.0f + 2.0f, 11.0f * 16.0f);
    } else if (scenario == "castle") {
        superPixelrootScene.debugStartInRoom(superpixelroot::rules::LevelId::World12, 1);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugTeleportPlayer(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        superPixelrootScene.debugAddLava(8, 10, 6, 5);
        superPixelrootScene.debugAddFireBar(11, 6, 1, 1, 0);
        superPixelrootScene.debugAddPodoboo(10, 10);
        superPixelrootScene.debugSpawnFlame(220.0f, 200.0f, 128);
    } else if (scenario == "boss") {
        superPixelrootScene.debugStartInRoom(superpixelroot::rules::LevelId::World12, 1);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugTeleportPlayer(57.0f * 16.0f + 2.0f, 11.0f * 16.0f);
        superPixelrootScene.debugAddLava(56, 12, 10, 3);
        superPixelrootScene.debugAddBossRoom(1, 61, 11, 64, 10, 56, 11, 10);
    } else if (scenario == "ending") {
        superPixelrootScene.debugStartInRoom(superpixelroot::rules::LevelId::World12, 1);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugTeleportPlayer(57.0f * 16.0f + 2.0f, 11.0f * 16.0f);
        superPixelrootScene.debugAddLava(56, 12, 10, 3);
        superPixelrootScene.debugAddBossRoom(8, 61, 11, 64, 10, 56, 11, 10);
    } else if (scenario == "underwater") {
        // 1-2 underground room with swim physics forced on: coral reef below
        // the hero, a whirlpool current over columns 54..61 (centre 928).
        superPixelrootScene.debugStartInRoom(superpixelroot::rules::LevelId::World12, 1);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugSetUnderwater(true);
        superPixelrootScene.debugAddCoral(56, 9, 2, 2);
        superPixelrootScene.debugAddCurrent(54, 8);
        superPixelrootScene.debugTeleportPlayer(57.0f * 16.0f + 2.0f, 8.0f * 16.0f);
    } else if (scenario == "leaping") {
        // Dry 1-1: four red Cheep-cheep entries over the start area; three
        // leap at once from below the screen (even columns from the right,
        // odd from the left), the fourth waits for a free slot.
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugTeleportPlayer(20.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::CheepRed, 22, 0);
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::CheepRed, 23, 0);
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::CheepRed, 24, 0);
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::CheepRed, 25, 0);
    } else if (scenario == "buzzy") {
        // Hard Mode 1-1: every Goomba entry loads as a Buzzy Beetle; the hero
        // runs right and stomps the first one into its shell.
        superPixelrootScene.debugSetHardMode(true);
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
    } else if (scenario == "hardmode") {
        // Hard Mode 1-2 underground room: the lift at col 154 is narrowed to
        // 32 px, the hero jumps over two Buzzy Beetles on the col 145 ground.
        superPixelrootScene.debugSetHardMode(true);
        superPixelrootScene.debugStartInRoom(superpixelroot::rules::LevelId::World12, 1);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugTeleportPlayer(149.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::Buzzy, 151, 13);
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::Buzzy, 152, 13);
    } else if (scenario == "hammerbro") {
        // 1-1 start: a Hammer Bro pair on the ground hops and throws hammers
        // left; the hero stands idle at col 5.
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugTeleportPlayer(5.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::HammerBro, 11, 13);
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::HammerBro, 13, 13);
    } else if (scenario == "lakitu") {
        // 1-1 start: a Lakitu spawns at the right edge and follows the walking
        // hero, dropping Spiny Eggs that hatch into Spinies.
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::Lakitu, 5, 4);
    } else if (scenario == "bulletbill") {
        // 1-1 start: a Turtle Cannon sits on the ground at col 14, row 12;
        // the idle hero at col 2 is well outside the 40 px hold-fire window,
        // so Bullet Bills launch left across the screen.
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugAddCannon(14, 12, 1);
    } else if (scenario == "vine" || scenario == "climb") {
        // 1-1 start: a vine block at col 8, row 11 is reachable from the
        // ground; the hero bumps it, climbs the grown beanstalk to Coin
        // Heaven, collects coins and drops off the cloud gap back to the room.
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugAddVineBlock(8, 11);
    } else if (scenario == "anim") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
        superPixelrootScene.debugClearEnemies();
    } else if (scenario == "water") {
        // 1-2 underground room with swim mode on: gray and red swimming
        // Cheep-cheeps plus a Blooper in the open water around the hero.
        superPixelrootScene.debugStartInRoom(superpixelroot::rules::LevelId::World12, 1);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugSetUnderwater(true);
        superPixelrootScene.debugTeleportPlayer(57.0f * 16.0f + 2.0f, 8.0f * 16.0f);
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::CheepGray, 61, 8);
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::CheepRed, 61, 5);
        superPixelrootScene.debugAddEnemy(
            superpixelroot::rules::EnemyType::Blooper, 63, 9);
    } else if (scenario == "pause") {
        // 1-1 start with the timer at 99 so the scene runs the hurry-up
        // tempo path; the scripted Start toggles freeze movement 10..50.
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
        superPixelrootScene.debugClearEnemies();
        superPixelrootScene.debugSetTimeLeft(99);
    } else if (!levelArg.empty()) {
        const bool world84 = (levelArg == "8-4" || levelArg == "84");
        const bool world83 = (levelArg == "8-3" || levelArg == "83");
        const bool world82 = (levelArg == "8-2" || levelArg == "82");
        const bool world81 = (levelArg == "8-1" || levelArg == "81");
        const bool world74 = (levelArg == "7-4" || levelArg == "74");
        const bool world73 = (levelArg == "7-3" || levelArg == "73");
        const bool world72 = (levelArg == "7-2" || levelArg == "72");
        const bool world71 = (levelArg == "7-1" || levelArg == "71");
        const bool world64 = (levelArg == "6-4" || levelArg == "64");
        const bool world63 = (levelArg == "6-3" || levelArg == "63");
        const bool world62 = (levelArg == "6-2" || levelArg == "62");
        const bool world61 = (levelArg == "6-1" || levelArg == "61");
        const bool world54 = (levelArg == "5-4" || levelArg == "54");
        const bool world53 = (levelArg == "5-3" || levelArg == "53");
        const bool world52 = (levelArg == "5-2" || levelArg == "52");
        const bool world51 = (levelArg == "5-1" || levelArg == "51");
        const bool world44 = (levelArg == "4-4" || levelArg == "44");
        const bool world43 = (levelArg == "4-3" || levelArg == "43");
        const bool world42 = (levelArg == "4-2" || levelArg == "42");
        const bool world41 = (levelArg == "4-1" || levelArg == "41");
        const bool world34 = (levelArg == "3-4" || levelArg == "34");
        const bool world33 = (levelArg == "3-3" || levelArg == "33");
        const bool world32 = (levelArg == "3-2" || levelArg == "32");
        const bool world31 = (levelArg == "3-1" || levelArg == "31");
        const bool world23 = (levelArg == "2-3" || levelArg == "23");
        const bool world22 = (levelArg == "2-2" || levelArg == "22");
        const bool world21 = (levelArg == "2-1" || levelArg == "21");
        const bool world14 = (levelArg == "1-4" || levelArg == "14" || levelArg == "4");
        const bool world13 = (levelArg == "1-3" || levelArg == "13" || levelArg == "3");
        const bool world12 = (levelArg == "1-2" || levelArg == "12" || levelArg == "2");
        const auto id = world84 ? superpixelroot::rules::LevelId::World84
                      : world83 ? superpixelroot::rules::LevelId::World83
                      : world82 ? superpixelroot::rules::LevelId::World82
                      : world81 ? superpixelroot::rules::LevelId::World81
                      : world74 ? superpixelroot::rules::LevelId::World74
                      : world73 ? superpixelroot::rules::LevelId::World73
                      : world72 ? superpixelroot::rules::LevelId::World72
                      : world71 ? superpixelroot::rules::LevelId::World71
                      : world64 ? superpixelroot::rules::LevelId::World64
                      : world63 ? superpixelroot::rules::LevelId::World63
                      : world62 ? superpixelroot::rules::LevelId::World62
                      : world61 ? superpixelroot::rules::LevelId::World61
                      : world54 ? superpixelroot::rules::LevelId::World54
                      : world53 ? superpixelroot::rules::LevelId::World53
                      : world52 ? superpixelroot::rules::LevelId::World52
                      : world51 ? superpixelroot::rules::LevelId::World51
                      : world44 ? superpixelroot::rules::LevelId::World44
                      : world43 ? superpixelroot::rules::LevelId::World43
                      : world42 ? superpixelroot::rules::LevelId::World42
                      : world41 ? superpixelroot::rules::LevelId::World41
                      : world34 ? superpixelroot::rules::LevelId::World34
                      : world33 ? superpixelroot::rules::LevelId::World33
                      : world32 ? superpixelroot::rules::LevelId::World32
                      : world31 ? superpixelroot::rules::LevelId::World31
                      : world23 ? superpixelroot::rules::LevelId::World23
                      : world22 ? superpixelroot::rules::LevelId::World22
                      : world21 ? superpixelroot::rules::LevelId::World21
                      : world14 ? superpixelroot::rules::LevelId::World14
                      : world13 ? superpixelroot::rules::LevelId::World13
                      : world12 ? superpixelroot::rules::LevelId::World12
                                : superpixelroot::rules::LevelId::World11;
        if (roomArg >= 0) {
            superPixelrootScene.debugStartInRoom(id, static_cast<uint8_t>(roomArg));
        } else {
            superPixelrootScene.debugStartInLevel(id);
        }
    } else if (scenario != "title") {
        superPixelrootScene.debugStartInLevel(superpixelroot::rules::LevelId::World11);
    }
    if (hasTeleport) {
        superPixelrootScene.debugTeleportPlayer(teleportX, teleportFeetY);
    }

    auto& renderer = engine.getRenderer();
    auto& surface = renderer.getDrawSurface();
    InputState input;
    int autoJumpFrames = 0;
    superPixelrootScene.setInputOverride(&input);

    FILE* csv = csvPath.empty() ? nullptr : std::fopen(csvPath.c_str(), "wb");
    if (csv != nullptr) {
        std::fprintf(csv, realtime
            ? "frame,interval_us,update_us,draw_us,present_us,delay_us,level,px,py,score,coins\n"
            : "frame,update_us,draw_us,total_us,level,px,py,score,coins\n");
    }

    std::vector<double> vUpdate, vDraw, vTotal, vInterval;
    int over16 = 0;
    int over33 = 0;
#ifdef SUPER_PIXELROOT_PROFILE
    double sumTick = 0.0, sumPhysics = 0.0, sumDrawProf = 0.0, sumSky = 0.0;
    double sumTilemap = 0.0, sumBlocks = 0.0, sumEnemies = 0.0, sumItems = 0.0;
    double sumPopups = 0.0, sumPlayer = 0.0, sumHud = 0.0;
#endif

    const int fbW = renderer.getLogicalWidth();
    const int fbH = renderer.getLogicalHeight();

    if (realtime) {
        // Replicates the native Engine::run loop: update, draw, present
        // (SDL_RenderPresent, vsync), SDL_Delay(1); wall-clock intervals.
        uint32_t prevTicks = SDL_GetTicks();
        int64_t prevStart = nowUs();
        for (int frame = 0; frame < frames; ++frame) {
            if (scenario == "auto") {
                applyAuto(superPixelrootScene.worldState(), autoJumpFrames, input);
            } else if (scenario == "slide" || scenario == "crawl") {
                applySlide(superPixelrootScene.worldState(), scenario == "crawl", input);
            } else {
                applyScript(scenario, frame, input);
            }
            applyMidRun(scenario, frame, superPixelrootScene);
            surface.processEvents();
#ifdef _WIN32
            if (focus && (frame % 30) == 0) {
                if (HWND hwnd = FindWindowA(nullptr, "PixelRoot32 Engine")) {
                    SetForegroundWindow(hwnd);
                    BringWindowToTop(hwnd);
                }
            }
#endif
            const int64_t t0 = nowUs();
            const uint32_t curTicks = SDL_GetTicks();
            const uint32_t dt = curTicks - prevTicks;
            prevTicks = curTicks;

            superPixelrootScene.update(dt);
            const int64_t t1 = nowUs();
            renderer.beginFrame();
            superPixelrootScene.draw(renderer);
            const int64_t t2 = nowUs();
            surface.present();
            const int64_t t3 = nowUs();
            SDL_Delay(1);
            const int64_t t4 = nowUs();
            const int64_t interval = t4 - prevStart;
            prevStart = t4;

            const double upd = static_cast<double>(t1 - t0);
            const double drw = static_cast<double>(t2 - t1);
            const double prs = static_cast<double>(t3 - t2);
            const double dly = static_cast<double>(t4 - t3);
            vUpdate.push_back(upd);
            vDraw.push_back(drw);
            vInterval.push_back(static_cast<double>(interval));
            if (interval > 16700) ++over16;
            if (interval > 33300) ++over33;

            const auto& w = superPixelrootScene.worldState();
            if (csv != nullptr) {
                std::fprintf(csv, "%d,%lld,%.0f,%.0f,%.0f,%.0f,%d,%.2f,%.2f,%u,%u\n",
                             frame, static_cast<long long>(interval), upd, drw, prs, dly,
                             static_cast<int>(w.level), w.player.x, w.player.y,
                             static_cast<unsigned>(w.score),
                             static_cast<unsigned>(w.coinsCollected));
            }
            for (const auto& shot : shots) {
                if (shot.first == frame) {
                    writePpm(shot.second, surface.getPixelBuffer(), fbW, fbH);
                }
            }
        }
    } else {
        for (int frame = 0; frame < frames; ++frame) {
            if (scenario == "auto") {
                applyAuto(superPixelrootScene.worldState(), autoJumpFrames, input);
            } else if (scenario == "slide" || scenario == "crawl") {
                applySlide(superPixelrootScene.worldState(), scenario == "crawl", input);
            } else {
                applyScript(scenario, frame, input);
            }
            applyMidRun(scenario, frame, superPixelrootScene);
            // 17 ms: one 60 Hz tick every frame (an extra tick every ~50).
            const uint32_t dt = 17u;
#ifdef SUPER_PIXELROOT_PROFILE
            superPixelrootScene.resetProfile();
#endif
            const int64_t t0 = nowUs();
            superPixelrootScene.update(dt);
            const int64_t t1 = nowUs();
            renderer.beginFrame();
            superPixelrootScene.draw(renderer);
            const int64_t t2 = nowUs();
            if (present) {
                surface.present();
            }
            const int64_t t3 = nowUs();

            const double upd = static_cast<double>(t1 - t0);
            const double drw = static_cast<double>(t2 - t1);
            const double total = present ? static_cast<double>(t3 - t0)
                                         : static_cast<double>(t2 - t0);
#ifdef SUPER_PIXELROOT_PROFILE
            {
                const auto& pr = superPixelrootScene.profile;
                sumTick += pr.tickUs;
                sumPhysics += pr.physicsUs;
                sumDrawProf += pr.drawUs;
                sumSky += pr.skyUs;
                sumTilemap += pr.tilemapUs;
                sumBlocks += pr.blocksUs;
                sumEnemies += pr.enemiesUs;
                sumItems += pr.itemsUs;
                sumPopups += pr.popupsUs;
                sumPlayer += pr.playerUs;
                sumHud += pr.hudUs;
            }
#endif
            vUpdate.push_back(upd);
            vDraw.push_back(drw);
            vTotal.push_back(total);
            if (total > 16667.0) ++over16;
            if (total > 33333.0) ++over33;

            const auto& w = superPixelrootScene.worldState();
            if (csv != nullptr) {
                std::fprintf(csv, "%d,%.0f,%.0f,%.0f,%d,%.2f,%.2f,%u,%u\n",
                             frame, upd, drw, total, static_cast<int>(w.level),
                             w.player.x, w.player.y,
                             static_cast<unsigned>(w.score),
                             static_cast<unsigned>(w.coinsCollected));
            }
            for (const auto& shot : shots) {
                if (shot.first == frame) {
                    writePpm(shot.second, surface.getPixelBuffer(), fbW, fbH);
                }
            }
        }
    }
    if (csv != nullptr) std::fclose(csv);

    const auto su = summarize(vUpdate);
    const auto sd = summarize(vDraw);
    const auto st = summarize(vTotal);
    const auto si = summarize(vInterval);
    std::printf("bench scenario=%s frames=%d mode=%s\n", scenario.c_str(), frames,
                realtime ? "realtime" : "fixed");
    std::printf("update_us   mean=%.0f p50=%.0f p95=%.0f p99=%.0f max=%.0f\n",
                su.mean, su.p50, su.p95, su.p99, su.max);
    std::printf("draw_us     mean=%.0f p50=%.0f p95=%.0f p99=%.0f max=%.0f\n",
                sd.mean, sd.p50, sd.p95, sd.p99, sd.max);
    if (realtime) {
        std::printf("interval_us mean=%.0f p50=%.0f p95=%.0f p99=%.0f max=%.0f\n",
                    si.mean, si.p50, si.p95, si.p99, si.max);
    } else {
        std::printf("frame_us    mean=%.0f p50=%.0f p95=%.0f p99=%.0f max=%.0f\n",
                    st.mean, st.p50, st.p95, st.p99, st.max);
    }
    std::printf("over_16_7ms=%d over_33_3ms=%d\n", over16, over33);
    std::printf("ram_bytes World=%u SceneBase=%u CollisionSystem=%u SpatialGrid=%u StaticActor=%u SceneTotal=%u\n",
                static_cast<unsigned>(sizeof(superpixelroot::rules::World)),
                static_cast<unsigned>(sizeof(pr32::core::Scene)),
                static_cast<unsigned>(sizeof(pr32::physics::CollisionSystem)),
                static_cast<unsigned>(sizeof(pr32::physics::SpatialGrid)),
                static_cast<unsigned>(sizeof(pr32::physics::StaticActor)),
                static_cast<unsigned>(sizeof(superpixelroot::SuperPixelrootScene)));
    std::printf("entities=%d tileBodies=%d\n",
                superPixelrootScene.entityCountForTools(),
                superPixelrootScene.tileBodyCountForTools());
#ifdef SUPER_PIXELROOT_PROFILE
    {
        const double n = static_cast<double>(frames);
        std::printf("sections_us tick=%.0f physics=%.0f | draw=%.0f sky=%.0f tilemap=%.0f blocks=%.0f enemies=%.0f items=%.0f popups=%.0f player=%.0f hud=%.0f\n",
                    sumTick / n, sumPhysics / n, sumDrawProf / n, sumSky / n,
                    sumTilemap / n, sumBlocks / n, sumEnemies / n, sumItems / n,
                    sumPopups / n, sumPlayer / n, sumHud / n);
    }
#endif
    const auto& w = superPixelrootScene.worldState();
    std::printf("final level=%d room=%u px=%.2f py=%.2f h=%d big=%d crouch=%d score=%u coins=%u\n",
                static_cast<int>(w.level), static_cast<unsigned>(w.room),
                w.player.x, w.player.y, w.player.height, (int)w.player.big,
                (int)w.player.crouching,
                static_cast<unsigned>(w.score), static_cast<unsigned>(w.coinsCollected));
    return 0;
}

#endif  // PLATFORM_BENCH
