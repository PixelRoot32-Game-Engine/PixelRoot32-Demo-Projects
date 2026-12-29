#ifdef PLATFORM_BENCH

#include "BenchScripts.h"

#include "rules/World.h"
#include "scenes/SuperPixelrootScene.h"

namespace superpixelroot::platform::bench {

namespace {

using superpixelroot::rules::Enemy;
using superpixelroot::rules::EnemyState;
using superpixelroot::rules::InputState;
using superpixelroot::rules::Phase;
using superpixelroot::rules::World;

// Default run script: run right and pulse jumps 12 of every 48 frames.
void runJump(InputState& in, int frame) {
    in.right = true;
    in.run = true;
    in.jump = (frame % 48) < 12;
}

// World 3-1/3-3/3-4/4-1/4-2/4-3: run the start area, then run into the
// flagpole once the mid-run hook has staged the end landmarks.
void scriptWorldRunAndPole(ScenarioId scenario, int frame, InputState& in) {
    if (frame < 100) {
        runJump(in, frame);
    } else if (scenario == ScenarioId::W41 && frame >= 1220) {
        // Run right into the flagpole at col 225.
        in.right = true;
        in.run = true;
    } else if (scenario == ScenarioId::W42 && frame >= 1580) {
        // Run right into the ending flagpole at col 22.
        in.right = true;
        in.run = true;
    } else if (scenario == ScenarioId::W43 && frame >= 1060) {
        // Run right into the flagpole at col 147.
        in.right = true;
        in.run = true;
    }
}

}  // namespace

void applyScript(ScenarioId scenario, int frame, InputState& in) {
    in = InputState{};
    switch (scenario) {
    case ScenarioId::Title:
        if (frame >= 10 && frame < 12) in.start = true;
        break;
    case ScenarioId::Trampoline:
        // Fresh A press during the compression (first frame of stage 2) for
        // the high bounce; release after the plate starts rebounding.
        in.jump = (frame >= 5 && frame < 9);
        break;
    case ScenarioId::Castle:
        break;  // hazards animate on their own
    case ScenarioId::Boss:
        break;  // boss cycles on its own; the axe is grabbed mid-run
    case ScenarioId::Ending:
        // B after the Princess ending unlocks the world select, then B on the
        // title cycles the selected world.
        in.run = (frame >= 360 && frame < 363) || (frame >= 400 && frame < 403);
        break;
    case ScenarioId::Underwater:
        // A pulse every 70 frames: one swim stroke, then the hero sinks; the
        // current pulls him toward its centre every other tick.
        in.jump = (frame % 70) < 4;
        break;
    case ScenarioId::Leaping:
        break;  // leaping red Cheep-cheeps arc on their own
    case ScenarioId::Buzzy:
        // Hard Mode 1-1: run right and pulse jumps to reach the Buzzies.
        runJump(in, frame);
        break;
    case ScenarioId::Hardmode:
        // Jump over the two Buzzy Beetles walking in from the right ground.
        in.jump = (frame >= 12 && frame < 24) || (frame >= 34 && frame < 46);
        break;
    case ScenarioId::Hammerbro:
        break;  // the Hammer Bro pair hops and throws on its own
    case ScenarioId::Lakitu:
        in.right = true;  // walk right so the cloud follows and drops eggs
        break;
    case ScenarioId::Bulletbill:
        break;  // the cannon fires on its own while the hero stands nearby
    case ScenarioId::Vine:
    case ScenarioId::Climb:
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
        break;
    case ScenarioId::Anim:
        // 1-1 start: run right to top speed then reverse to skid (small);
        // switch to the big hero and repeat; the death staging happens in
        // applyMidRun so the lava only appears under the hero at the end.
        if (frame >= 30 && frame < 80) { in.right = true; in.run = true; }
        if (frame >= 80 && frame < 104) { in.left = true; in.run = true; }
        if (frame >= 130 && frame < 180) { in.right = true; in.run = true; }
        if (frame >= 180 && frame < 204) { in.left = true; in.run = true; }
        break;
    case ScenarioId::Water:
        // Swimming foes (gray/red Cheep-cheeps, Blooper) move on their own;
        // the hero paddles every 70 frames and backs off left for the first
        // 40 frames so the fish approach without touching him in the capture.
        in.left = frame < 40;
        in.jump = (frame % 70) < 4;
        break;
    case ScenarioId::Pause:
        // Start pauses at frame 10 (inputs are still fed while paused to
        // prove the freeze); Start again at frame 50 resumes the run.
        if (frame == 10 || frame == 50) {
            in.start = true;
            break;
        }
        in.right = true;
        in.run = true;
        if (frame > 10 && frame < 50) in.jump = true;
        break;
    case ScenarioId::Idle:
        break;
    case ScenarioId::Walk:
        in.right = true;
        break;
    case ScenarioId::Pipe:
        // Stand on the 1-1 warp pipe and hold Down: the hero sinks into the
        // pipe while the foreground pipe layer clips him behind its art.
        if (frame >= 2) in.down = true;
        break;
    case ScenarioId::Viewer:
        // Drive the frozen viewer through its controls: pan 1-1 (fast), Down
        // to the bonus room, Start to 1-2, Down to the underground room.
        if (frame < 60) { in.right = true; in.run = true; }
        else if (frame == 60) in.down = true;
        else if (frame > 60 && frame < 100) { in.right = true; in.run = true; }
        else if (frame == 100) in.start = true;
        else if (frame > 100 && frame < 140) { in.right = true; in.run = true; }
        else if (frame == 140) in.down = true;
        else if (frame > 140) { in.right = true; in.run = true; }
        break;
    case ScenarioId::Bonus:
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
        break;
    case ScenarioId::Full:
        if (frame < 60) {
            break;
        }
        if (frame < 180) {
            in.right = true;
            break;
        }
        {
            const int f = frame - 180;
            in.right = true;
            in.run = true;
            in.jump = (f % 48) < 12;
        }
        break;
    case ScenarioId::Star:
        // Jump under the star brick (101,9), then walk right to chase the
        // bouncing Starman and pick it up.
        if (frame >= 2 && frame < 46) in.jump = true;
        if (frame >= 46) in.right = true;
        break;
    case ScenarioId::Fireworks:
        break;
    case ScenarioId::W24:
        if (frame < 110) {
            // Start room: run off the step and hop toward the first pool.
            runJump(in, frame);
        }
        // After frame 110 the mid-run hook stages the hero at each landmark;
        // hazard contact snapping / the axe grab are staged deterministically.
        break;
    case ScenarioId::W32:
        // Stand still before the first staging teleport: a 100-frame run
        // would meet the Koopa walking left from col 17.
        break;
    case ScenarioId::W31:
    case ScenarioId::W33:
    case ScenarioId::W34:
    case ScenarioId::W41:
    case ScenarioId::W42:
    case ScenarioId::W43:
        scriptWorldRunAndPole(scenario, frame, in);
        break;
    case ScenarioId::W44:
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
        break;
    case ScenarioId::W51:
        if (frame < 100) {
            // Stand still on the start ground; after frame 100 the mid-run
            // hook stages the hero at each landmark.
        } else if (frame >= 900) {
            // Run right into the flagpole at col 199.
            in.right = true;
            in.run = true;
        }
        break;
    case ScenarioId::W52:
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
        break;
    case ScenarioId::W53:
        if (frame < 100) {
            // Start ground: run right and hop; after frame 100 the mid-run
            // hook stages the hero at each landmark.
            runJump(in, frame);
        } else if (frame >= 1060) {
            // Run right into the flagpole at col 152.
            in.right = true;
            in.run = true;
        }
        break;
    case ScenarioId::W54:
        if (frame < 110) {
            // Start stairs: run right and hop; after frame 110 the mid-run
            // hook stages the hero at each landmark.
            runJump(in, frame);
        }
        break;
    case ScenarioId::W61:
        if (frame < 100) {
            // Stand still on the start ground; after frame 100 the mid-run
            // hook stages the hero at each landmark.
        } else if (frame >= 1060) {
            // Run right into the flagpole at col 186.
            in.right = true;
            in.run = true;
        }
        break;
    case ScenarioId::W62:
        if (frame < 100) {
            // Stand still on the start ground; the mid-run hook stages the
            // main-room landmarks and the four sub-rooms.
        } else if (frame >= 1300) {
            // Run right into the flagpole at col 216.
            in.right = true;
            in.run = true;
        }
        break;
    case ScenarioId::W63:
        if (frame < 100) {
            // Start ground: run right and hop; after frame 100 the mid-run
            // hook stages the hero at each landmark.
            runJump(in, frame);
        } else if (frame >= 1140) {
            // Run right into the flagpole at col 167.
            in.right = true;
            in.run = true;
        }
        break;
    case ScenarioId::W64:
        if (frame < 110) {
            // Start stairs: run right and hop; after frame 110 the mid-run
            // hook stages the hero at each landmark.
            runJump(in, frame);
        }
        break;
    case ScenarioId::W71:
        if (frame >= 900) {
            // Run right into the flagpole at col 179.
            in.right = true;
            in.run = true;
        }
        break;
    case ScenarioId::W72:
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
        break;
    case ScenarioId::W73:
        if (frame < 100) {
            // Start ground: run right and hop; after frame 100 the mid-run
            // hook stages the hero at each landmark.
            runJump(in, frame);
        } else if (frame >= 1140) {
            // Run right into the flagpole at col 225.
            in.right = true;
            in.run = true;
        }
        break;
    case ScenarioId::W74:
        if (frame < 110) {
            // Start stairs: run right and hop; after frame 110 the mid-run
            // hook stages the hero and walks across each loop check.
            runJump(in, frame);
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
        break;
    case ScenarioId::W81:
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
        break;
    case ScenarioId::W82:
        if (frame < 100) {
            // Start ground: run right and hop; the mid-run hook stages the
            // hero at each landmark.
            runJump(in, frame);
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
        break;
    case ScenarioId::W83:
        if (frame < 100) {
            // Start ground: run right and hop; the mid-run hook stages the
            // hero at each landmark.
            runJump(in, frame);
        } else if (frame >= 1020) {
            // Run right into the flagpole at col 214.
            in.right = true;
            in.run = true;
        }
        break;
    case ScenarioId::W84:
        if (frame < 100) {
            // Start stairs: run right and hop over the start stairs and the
            // first lava pool (the mid-run hook reloads the start view).
            runJump(in, frame);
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
        break;
    case ScenarioId::W23:
        if (frame < 120) {
            // Start ground, castle and first tree ledge: run and hop.
            runJump(in, frame);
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
        break;
    case ScenarioId::W21:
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
        break;
    case ScenarioId::W22:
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
        break;
    case ScenarioId::W12:
    case ScenarioId::W13:
    case ScenarioId::W14:
    case ScenarioId::Underground:
        // Run right and pulse jumps: crosses the start pipe warp into the
        // underground room (w12), the World 1-3 islands (w13) or the World
        // 1-4 castle stairs/lava (w14).
        runJump(in, frame);
        break;
    case ScenarioId::Runjump:
    default:
        // runjump (default)
        runJump(in, frame);
        break;
    }
}

// Closed-loop autoplay bot: holds Right+Run and jumps when the rules map shows
// a pit or a wall right ahead. Uses only the engine-free World state, so it
// exercises the same path a player does (input -> rules -> physics -> draw).
void applyAuto(const World& w, int& jumpFrames, InputState& in) {
    in = InputState{};
    if (w.phase == Phase::LevelComplete ||
        w.phase == Phase::GameOver ||
        w.phase == Phase::Title) {
        in.start = true;
        return;
    }
    if (w.phase == Phase::WorldCard) return;
    in.right = true;
    in.run = true;
    const auto& p = w.player;
    if (w.phase == Phase::Playing && p.onGround && jumpFrames == 0) {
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
            const Enemy& e = w.enemies[i];
            if (e.state != EnemyState::Walk &&
                e.state != EnemyState::ShellIdle &&
                e.state != EnemyState::ShellMoving) {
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
void applySlide(const World& w, bool crawl, InputState& in) {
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

void feedInput(ScenarioId scenario, int frame,
               superpixelroot::SuperPixelrootScene& scene,
               int& autoJumpFrames, InputState& input) {
    if (scenario == ScenarioId::Auto) {
        applyAuto(scene.worldState(), autoJumpFrames, input);
    } else if (scenario == ScenarioId::Slide || scenario == ScenarioId::Crawl) {
        applySlide(scene.worldState(), scenario == ScenarioId::Crawl, input);
    } else {
        applyScript(scenario, frame, input);
    }
}

}  // namespace superpixelroot::platform::bench

#endif  // PLATFORM_BENCH
