// Host suite: World 1-1 rules (map, blocks, items, enemies, progression).
#include <unity.h>

#include <cmath>

#include "assets/level_data.h"
#include "rules/World.h"

using namespace superpixelroot::rules;

namespace {

bool hasSfx(const World& w, Sfx s) {
    for (uint8_t i = 0; i < w.sfxCount; ++i) {
        if (w.sfxEvents[i] == s) return true;
    }
    return false;
}

int activeItems(const World& w) {
    int n = 0;
    for (const auto& it : w.items) {
        if (it.active) ++n;
    }
    return n;
}

int activeDebris(const World& w) {
    int n = 0;
    for (const auto& d : w.debris) {
        if (d.active) ++n;
    }
    return n;
}

int popupsWithValue(const World& w, uint16_t v) {
    int n = 0;
    for (const auto& p : w.popups) {
        if (p.active && !p.oneUp && p.value == v) ++n;
    }
    return n;
}

bool hasOneUpPopup(const World& w) {
    for (const auto& p : w.popups) {
        if (p.active && p.oneUp) return true;
    }
    return false;
}

void stepN(World& w, int n, const InputState& in = InputState{}) {
    for (int i = 0; i < n; ++i) w.debugStep(in);
}

// Stand on a vertical pipe top and press Down; runs PipeDown to arrival.
void holdDownOnPipe(World& w, int x, int topY) {
    w.teleportPlayerFeet(static_cast<float>(x) * 16.0f + 10.0f,
                         static_cast<float>(topY) * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    for (int i = 0; i < World::kPipeTicks + 2 && w.phase == Phase::PipeDown; ++i) {
        w.debugStep(InputState{});
    }
}

// Walk right into the 8-4 water room's side exit pipe (local x=68, rows 7..8).
void exitWaterToMain(World& w) {
    w.enemyCount = 0;
    w.fireBarCount = 0;
    w.teleportPlayerFeet(68.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         8.0f * 16.0f);
    w.player.onGround = false;
    InputState right;
    right.right = true;
    w.debugStep(right);
    for (int i = 0; i < World::kPipeTicks + 2 && w.phase == Phase::PipeWarp; ++i) {
        w.debugStep(InputState{});
    }
}

}  // namespace

void test_new_game_state(void) {
    World w;
    w.newGame();
    TEST_ASSERT_EQUAL_UINT8(3, w.lives);
    TEST_ASSERT_EQUAL_UINT32(0, w.score);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_TRUE(w.level == LevelId::World11);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 34.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_EQUAL_INT(44, w.blockCount);      // 13 ? + 30 bricks + hidden 1-Up
    TEST_ASSERT_EQUAL_INT(1, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(17, w.enemyCount);      // 16 Goombas + 1 Koopa
    TEST_ASSERT_EQUAL_INT(19, w.coinCount);       // bonus room coins
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
}

void test_map_solidity_queries(void) {
    World w;
    w.newGame();
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));       // ground
    TEST_ASSERT_TRUE(w.isCellSolid(0, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(0, 0));       // sky
    TEST_ASSERT_TRUE(w.isCellSolid(16, 9));       // question block
    TEST_ASSERT_TRUE(w.isCellSolid(20, 9));       // brick
    TEST_ASSERT_TRUE(w.isCellSolid(64, 8));       // hidden 1-Up block
    TEST_ASSERT_TRUE(w.isCellSolid(-1, 5));       // left wall
    TEST_ASSERT_FALSE(w.isCellSolid(30, 15));     // below the map = pit
    const int bi = w.findBlock(16, 9);
    TEST_ASSERT_TRUE(bi >= 0);
    TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::QuestionCoin);
    const int pi = w.findBlock(21, 9);
    TEST_ASSERT_TRUE(pi >= 0);
    TEST_ASSERT_TRUE(w.blocks[pi].kind == BlockKind::QuestionPower);
    const int ci = w.findBlock(22, 5);
    TEST_ASSERT_TRUE(ci >= 0);
    TEST_ASSERT_TRUE(w.blocks[ci].kind == BlockKind::QuestionCoin);
}

void test_world11_block_contents_match_original(void) {
    World w;
    w.newGame();
    int questions = 0, power = 0, coins = 0, bricks = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        switch (w.blocks[i].kind) {
            case BlockKind::QuestionPower: ++questions; ++power; break;
            case BlockKind::QuestionCoin: ++questions; ++coins; break;
            case BlockKind::Brick: ++bricks; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(13, questions);
    TEST_ASSERT_EQUAL_INT(3, power);
    TEST_ASSERT_EQUAL_INT(10, coins);
    TEST_ASSERT_EQUAL_INT(28, bricks);
    // Power-up ?s: left ? of the first row, ? past the first pit, high ? of
    // the ? triangle.
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(21, 9)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(78, 9)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(109, 5)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(16, 9)].kind == BlockKind::QuestionCoin);
    // Special bricks: ten-coin under the ? at (94,5); the star brick is the
    // second of the two bricks at (100,9) and (101,9).
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(100, 9)].kind == BlockKind::Brick);
    const int ti = w.findBlock(94, 9);
    TEST_ASSERT_TRUE(ti >= 0);
    TEST_ASSERT_TRUE(w.blocks[ti].kind == BlockKind::TenCoinBrick);
    const int si = w.findBlock(101, 9);
    TEST_ASSERT_TRUE(si >= 0);
    TEST_ASSERT_TRUE(w.blocks[si].kind == BlockKind::StarBrick);
}

void test_question_coin_block_bump(void) {
    World w;
    w.newGame();
    const int bi = w.findBlock(22, 5);
    w.bumpBlockAt(22, 5);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Used);
    TEST_ASSERT_EQUAL_UINT16(1, w.coinsCollected);
    TEST_ASSERT_EQUAL_UINT32(200, w.score);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Coin));
    TEST_ASSERT_EQUAL_INT(1, popupsWithValue(w, 200));
    TEST_ASSERT_TRUE(w.isCellSolid(22, 5));       // used block stays solid

    // A second hit only bumps and makes no new coin.
    w.bumpBlockAt(22, 5);
    TEST_ASSERT_EQUAL_UINT16(1, w.coinsCollected);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Bump));
}

void test_small_bumps_brick_big_breaks_brick(void) {
    World w;
    w.newGame();
    const int bi = w.findBlock(20, 9);
    TEST_ASSERT_TRUE(bi >= 0);
    TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::Brick);

    w.bumpBlockAt(20, 9);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Active);
    TEST_ASSERT_TRUE(w.blocks[bi].bumpTimer > 0);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Bump));

    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    w.bumpBlockAt(20, 9);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Broken);
    TEST_ASSERT_EQUAL_UINT32(50, w.score);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::BrickBreak));
    TEST_ASSERT_EQUAL_INT(4, activeDebris(w));
    TEST_ASSERT_FALSE(w.isCellSolid(20, 9));
}

void test_broken_brick_does_not_swallow_corner_bump(void) {
    World w;
    w.newGame();
    w.debugStartInRoom(LevelId::World12, 1);
    w.enemyCount = 0;
    w.player.big = true;
    w.player.height = kPlayerBigHeight;

    // The lower-left brick of the 2-row block (col 84, row 8) is broken
    // first. The hero then stands under the left corner of the remaining
    // lower row: the 12 px box spans col 84 (empty) and col 85 (brick).
    w.bumpBlockAt(84, 8);
    const int lower = w.findBlock(84, 8);
    TEST_ASSERT_TRUE(lower >= 0);
    TEST_ASSERT_TRUE(w.blocks[lower].state == BlockState::Broken);
    const int corner = w.findBlock(85, 8);
    TEST_ASSERT_TRUE(corner >= 0);
    TEST_ASSERT_TRUE(w.blocks[corner].state == BlockState::Active);
    const uint32_t scoreBefore = w.score;

    w.afterPlayerMove(1352.0f, 144.0f, false, true, false);

    TEST_ASSERT_TRUE(w.blocks[corner].state == BlockState::Broken);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::BrickBreak));
    TEST_ASSERT_EQUAL_UINT32(scoreBefore + 50, w.score);
}

void test_powerup_block_spawns_mushroom_and_grows(void) {
    World w;
    w.newGame();
    w.bumpBlockAt(21, 9);
    TEST_ASSERT_EQUAL_INT(1, activeItems(w));
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::PowerupAppear));

    Item* item = nullptr;
    for (auto& it : w.items) {
        if (it.active) item = &it;
    }
    TEST_ASSERT_TRUE(item != nullptr);
    TEST_ASSERT_TRUE(item->type == ItemType::Mushroom);
    TEST_ASSERT_TRUE(item->emerge > 0);

    // Emerges onto the block top (rises item->h pixels).
    stepN(w, 20);
    TEST_ASSERT_EQUAL_UINT8(0, item->emerge);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 9.0f * 16.0f - 14.0f, item->y);

    // Walk into it: grow animation freezes the world for kGrowTicks.
    w.teleportPlayerFeet(item->x, item->y + 14.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::Growing);
    stepN(w, World::kGrowTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.player.big);
    TEST_ASSERT_EQUAL_INT(kPlayerBigHeight, w.player.height);
    TEST_ASSERT_TRUE(w.score >= 1000);
}

void test_powerup_block_gives_fire_flower_when_big(void) {
    World w;
    w.newGame();
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    w.bumpBlockAt(78, 9);
    TEST_ASSERT_EQUAL_INT(1, activeItems(w));
    for (const auto& it : w.items) {
        if (it.active) TEST_ASSERT_TRUE(it.type == ItemType::FireFlower);
    }
}

void test_hidden_one_up_block(void) {
    World w;
    w.newGame();
    w.bumpBlockAt(64, 8);
    TEST_ASSERT_EQUAL_INT(1, activeItems(w));
    Item* item = nullptr;
    for (auto& it : w.items) {
        if (it.active) item = &it;
    }
    TEST_ASSERT_TRUE(item != nullptr);
    TEST_ASSERT_TRUE(item->type == ItemType::OneUp);
    stepN(w, 20);
    w.teleportPlayerFeet(item->x, item->y + 14.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(4, w.lives);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::OneUp));
    TEST_ASSERT_TRUE(hasOneUpPopup(w));
}

void test_ten_coin_brick(void) {
    World w;
    w.newGame();
    const int bi = w.findBlock(94, 9);
    TEST_ASSERT_TRUE(bi >= 0);
    TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::TenCoinBrick);
    for (int i = 0; i < 10; ++i) {
        w.bumpBlockAt(94, 9);
    }
    TEST_ASSERT_EQUAL_UINT16(10, w.coinsCollected);
    TEST_ASSERT_EQUAL_UINT32(2000, w.score);
    TEST_ASSERT_EQUAL_UINT8(0, w.blocks[bi].coinsLeft);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Used);
    w.bumpBlockAt(94, 9);
    TEST_ASSERT_EQUAL_UINT16(10, w.coinsCollected);
}

void test_star_brick_releases_starman_and_invincibility(void) {
    World w;
    w.newGame();
    const int bi = w.findBlock(101, 9);
    TEST_ASSERT_TRUE(bi >= 0);
    TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::StarBrick);
    // An item brick never breaks: a big hero's hit turns it into a used block.
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    w.bumpBlockAt(101, 9);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Used);
    TEST_ASSERT_EQUAL_INT(1, activeItems(w));
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::PowerupAppear));

    Item* item = nullptr;
    for (auto& it : w.items) {
        if (it.active) item = &it;
    }
    TEST_ASSERT_TRUE(item != nullptr);
    TEST_ASSERT_TRUE(item->type == ItemType::Star);
    TEST_ASSERT_TRUE(item->moving);

    // Move the camera next to the brick so the star is not culled, let it
    // emerge and bounce for a few ticks, then touch it.
    w.teleportPlayerFeet(103.0f * 16.0f + 8.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    stepN(w, 20);
    TEST_ASSERT_TRUE(item->active);
    TEST_ASSERT_TRUE(item->vy != 0.0f);           // bouncing (not resting)
    w.player.x = item->x;
    w.player.y = item->y + static_cast<float>(item->h) - static_cast<float>(w.player.height);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_FALSE(item->active);
    TEST_ASSERT_EQUAL_UINT16(World::kStarTicks, w.player.starTicks);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Star);
    TEST_ASSERT_TRUE(w.score >= 1000);

    // Invincible: enemy contact kills it and the hero takes no damage.
    w.teleportPlayerFeet(40.0f * 16.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    Enemy& g = w.enemies[0];
    g.spawned = true;
    g.state = EnemyState::Walk;
    g.type = EnemyType::Goomba;
    g.w = 14;
    g.h = 14;
    g.x = w.player.x;
    g.y = 13.0f * 16.0f - 14.0f;
    g.dir = -1;
    g.vy = 0.0f;
    const uint32_t scoreBefore = w.score;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(g.state == EnemyState::Dead);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.score > scoreBefore);
    w.hurtPlayerForTest();
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);

    // When the star wears off the room theme resumes.
    w.consumeMusicCue();
    w.teleportPlayerFeet(8.0f * 16.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.player.starTicks = 3;
    stepN(w, 3);
    TEST_ASSERT_EQUAL_UINT16(0, w.player.starTicks);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
}

void test_world11_enemy_table_matches_original(void) {
    World w;
    w.newGame();
    TEST_ASSERT_EQUAL_INT(17, w.enemyCount);
    int goombas = 0, koopas = 0;
    bool high80 = false, high82 = false, koopa107 = false;
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        if (e.type == EnemyType::Koopa) {
            ++koopas;
            if (e.spawnX == 107 && e.spawnFeetRow == 13) koopa107 = true;
        } else {
            ++goombas;
            if (e.spawnX == 80 && e.spawnFeetRow == 5) high80 = true;
            if (e.spawnX == 82 && e.spawnFeetRow == 5) high82 = true;
        }
    }
    TEST_ASSERT_EQUAL_INT(16, goombas);
    TEST_ASSERT_EQUAL_INT(1, koopas);
    TEST_ASSERT_TRUE(high80);
    TEST_ASSERT_TRUE(high82);
    TEST_ASSERT_TRUE(koopa107);
    // Six pairs keyed at 54, 100, 117, 127, 131 and 177.
    const int keys[6] = {54, 100, 117, 127, 131, 177};
    for (int k : keys) {
        int members = 0;
        for (int i = 0; i < w.enemyCount; ++i) {
            if (w.enemies[i].spawnX == k && w.enemies[i].spawnGroup > 0) ++members;
        }
        TEST_ASSERT_EQUAL_INT(2, members);
    }

    // A pair spawns at the screen's right edge, 24 px apart, once screen
    // right + 48 px reaches its key column (54 * 16 = 864).
    World p;
    p.newGame();
    p.teleportPlayerFeet(698.0f, 13.0f * 16.0f);  // camera settles at 600
    p.player.onGround = true;
    p.cameraX = 600.0f;
    stepN(p, 1);
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 600.0f, p.cameraX);
    bool first = false, second = false;
    for (int i = 0; i < p.enemyCount; ++i) {
        const Enemy& e = p.enemies[i];
        if (e.spawnX != 54 || e.spawnGroup == 0) continue;
        TEST_ASSERT_TRUE(e.spawned);
        const float expected = 600.0f + 240.0f + 24.0f * static_cast<float>(e.spawnGroup - 1);
        TEST_ASSERT_FLOAT_WITHIN(1.5f, expected, e.x);
        if (e.spawnGroup == 1) first = true;
        if (e.spawnGroup == 2) second = true;
    }
    TEST_ASSERT_TRUE(first);
    TEST_ASSERT_TRUE(second);

    // The two Goombas on the high brick row spawn on top of it (row 5).
    World h;
    h.newGame();
    h.teleportPlayerFeet(78.0f * 16.0f, 13.0f * 16.0f);  // camera past col 80
    h.player.onGround = true;
    stepN(h, 1);   // tick 1 updates the camera, tick 2 spawns past col 80
    stepN(h, 1);
    int onRow = 0;
    for (int i = 0; i < h.enemyCount; ++i) {
        const Enemy& e = h.enemies[i];
        if (e.spawnX == 80 || e.spawnX == 82) {
            if (e.spawnX == 82 && !e.spawned) continue;
            TEST_ASSERT_TRUE(e.spawned);
            TEST_ASSERT_FLOAT_WITHIN(0.5f, 5.0f * 16.0f - 14.0f, e.y);
            ++onRow;
        }
    }
    TEST_ASSERT_EQUAL_INT(2, onRow);
}

void test_bonus_room_bricks_are_blocks(void) {
    World w;
    w.newGame();
    w.teleportPlayerFeet(57.0f * 16.0f + 16.0f - static_cast<float>(w.player.width) * 0.5f,
                         9.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_EQUAL_INT(39, w.blockCount);
    const int bi = w.findBlock(4, 2);
    TEST_ASSERT_TRUE(bi >= 0);
    TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.isCellSolid(4, 2));
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    w.bumpBlockAt(4, 2);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Broken);
    TEST_ASSERT_FALSE(w.isCellSolid(4, 2));
}

void test_clear_fireworks_follow_timer_digit(void) {
    // Last digit 1: one burst (+500). Digit 3: three bursts (+1500).
    {
        World w;
        w.newGame();
        w.timeLeft = 391;
        w.player.x = 3164.0f;
        w.player.y = 150.0f;
        w.player.onGround = false;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::FlagSlide);
        int bursts = 0;
        for (int guard = 0; guard < 1200 && w.phase != Phase::LevelComplete; ++guard) {
            w.debugStep(InputState{});
            if (hasSfx(w, Sfx::Firework)) ++bursts;
        }
        TEST_ASSERT_TRUE(w.phase == Phase::LevelComplete);
        TEST_ASSERT_EQUAL_INT(1, bursts);
        TEST_ASSERT_EQUAL_UINT32(400u + 391u * 50u + 500u, w.score);
    }
    {
        World w;
        w.newGame();
        w.timeLeft = 393;
        w.player.x = 3164.0f;
        w.player.y = 150.0f;
        w.player.onGround = false;
        w.debugStep(InputState{});
        int bursts = 0;
        for (int guard = 0; guard < 1200 && w.phase != Phase::LevelComplete; ++guard) {
            w.debugStep(InputState{});
            if (hasSfx(w, Sfx::Firework)) ++bursts;
        }
        TEST_ASSERT_EQUAL_INT(3, bursts);
        TEST_ASSERT_EQUAL_UINT32(400u + 393u * 50u + 1500u, w.score);
    }
    // Any other last digit (here 2) fires none.
    {
        World w;
        w.newGame();
        w.timeLeft = 392;
        w.player.x = 3164.0f;
        w.player.y = 150.0f;
        w.player.onGround = false;
        w.debugStep(InputState{});
        int bursts = 0;
        for (int guard = 0; guard < 1200 && w.phase != Phase::LevelComplete; ++guard) {
            w.debugStep(InputState{});
            if (hasSfx(w, Sfx::Firework)) ++bursts;
        }
        TEST_ASSERT_EQUAL_INT(0, bursts);
        TEST_ASSERT_EQUAL_UINT32(400u + 392u * 50u, w.score);
    }
}

void test_goomba_stomp_bounces_and_scores(void) {
    World w;
    w.newGame();
    Enemy& g = w.enemies[0];
    g.spawned = true;
    g.state = EnemyState::Walk;
    g.type = EnemyType::Goomba;
    g.w = 14;
    g.h = 14;
    g.x = 100.0f;
    g.y = 13.0f * 16.0f - 14.0f;
    g.dir = -1;
    g.vy = 0.0f;
    w.player.x = g.x;
    w.player.y = g.y - static_cast<float>(w.player.height) + 8.0f;
    w.player.vy = 1.0f;
    w.player.onGround = false;

    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(g.state == EnemyState::Squashed);
    TEST_ASSERT_EQUAL_UINT32(100, w.score);
    TEST_ASSERT_TRUE(w.player.vy < 0.0f);        // bounce
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Stomp));
    TEST_ASSERT_EQUAL_INT(1, popupsWithValue(w, 100));

    stepN(w, World::kSquashTicks + 2);
    TEST_ASSERT_TRUE(g.state == EnemyState::Dead);
}

void test_side_hit_kills_small_and_shrinks_big(void) {
    World w;
    w.newGame();
    Enemy& g = w.enemies[0];
    g.spawned = true;
    g.state = EnemyState::Walk;
    g.w = 14;
    g.h = 14;
    g.x = 100.0f;
    g.y = 13.0f * 16.0f - 14.0f;
    g.dir = 1;
    w.teleportPlayerFeet(100.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::Dying);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Death);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Death));

    World b;
    b.newGame();
    b.player.big = true;
    b.player.height = kPlayerBigHeight;
    Enemy& g2 = b.enemies[0];
    g2.spawned = true;
    g2.state = EnemyState::Walk;
    g2.w = 14;
    g2.h = 14;
    g2.x = 100.0f;
    g2.y = 13.0f * 16.0f - 14.0f;
    g2.dir = 1;
    b.teleportPlayerFeet(100.0f, 13.0f * 16.0f);
    b.player.onGround = true;
    b.debugStep(InputState{});
    TEST_ASSERT_TRUE(b.phase == Phase::Shrinking);
    stepN(b, World::kShrinkTicks);
    TEST_ASSERT_TRUE(b.phase == Phase::Playing);
    TEST_ASSERT_FALSE(b.player.big);
    TEST_ASSERT_FALSE(b.player.fire);
    TEST_ASSERT_TRUE(b.player.invulnerable);
    TEST_ASSERT_EQUAL_INT(kPlayerSmallHeight, b.player.height);
}

void test_death_costs_a_life_and_respawns(void) {
    World w;
    w.newGame();
    w.hurtPlayerForTest();
    TEST_ASSERT_TRUE(w.phase == Phase::Dying);
    for (int i = 0; i < 260 && w.phase == Phase::Dying; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
}

void test_koopa_stomp_to_shell_kick_and_shell_kills(void) {
    World w;
    w.newGame();
    Enemy& k = w.enemies[0];
    k.spawned = true;
    k.state = EnemyState::Walk;
    k.type = EnemyType::Koopa;
    k.w = 14;
    k.h = 24;
    k.x = 200.0f;
    k.y = 13.0f * 16.0f - 24.0f;
    k.dir = -1;
    k.vy = 0.0f;
    w.player.x = k.x;
    w.player.y = k.y - static_cast<float>(w.player.height) + 12.0f;
    w.player.vy = 1.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(k.state == EnemyState::ShellIdle);
    TEST_ASSERT_EQUAL_INT(14, k.h);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f - 14.0f, k.y);

    // Touching the still shell from the left kicks it to the right.
    w.player.x = k.x - 6.0f;
    w.player.y = 13.0f * 16.0f - static_cast<float>(w.player.height);
    w.player.vy = 0.0f;
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(k.state == EnemyState::ShellMoving);
    TEST_ASSERT_EQUAL_INT(1, k.dir);

    // A Goomba in the shell's path is knocked out.
    Enemy& g = w.enemies[1];
    g.spawned = true;
    g.state = EnemyState::Walk;
    g.type = EnemyType::Goomba;
    g.w = 14;
    g.h = 14;
    g.x = k.x + 30.0f;
    g.y = 13.0f * 16.0f - 14.0f;
    g.dir = -1;
    // Keep the player out of the way.
    w.teleportPlayerFeet(50.0f, 13.0f * 16.0f);
    bool killed = false;
    for (int i = 0; i < 30 && !killed; ++i) {
        w.debugStep(InputState{});
        killed = (g.state == EnemyState::Dead);
    }
    TEST_ASSERT_TRUE(killed);
}

void test_pipe_warp_to_bonus_and_back(void) {
    World w;
    w.newGame();
    const uint8_t rev0 = w.levelRevision;

    // Stand on the enterable pipe (tiles 57-58, top at row 9 => y = 144).
    w.teleportPlayerFeet(57.0f * 16.0f + 16.0f - static_cast<float>(w.player.width) * 0.5f,
                         9.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeDown);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));

    stepN(w, World::kPipeTicks);
    TEST_ASSERT_TRUE(w.level == LevelId::World11);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);           // bonus room
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.levelRevision != rev0);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underground);
    TEST_ASSERT_EQUAL_INT(19, w.coinCount);

    // Collect a bonus coin.
    const Coin& c = w.coins[0];
    w.teleportPlayerFeet(static_cast<float>(c.tx) * 16.0f, 13.0f * 16.0f);
    w.player.y = static_cast<float>(c.ty) * 16.0f + 2.0f;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.coins[0].collected);
    TEST_ASSERT_EQUAL_UINT16(1, w.coinsCollected);

    // Walk right into the exit pipe mouth (col 13, rows 11-12).
    const uint8_t rev1 = w.levelRevision;
    w.teleportPlayerFeet(13.0f * 16.0f - static_cast<float>(w.player.width) - 0.5f,
                         13.0f * 16.0f);
    w.player.x = 13.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f;
    w.player.onGround = true;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);

    stepN(w, World::kPipeTicks);
    TEST_ASSERT_TRUE(w.level == LevelId::World11);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);           // back in the overworld
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.levelRevision != rev1);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
}

void test_flagpole_slide_walk_and_clear_bonus(void) {
    World w;
    w.newGame();
    w.player.x = 3164.0f;
    w.player.y = 150.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::FlagSlide);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Flagpole));
    TEST_ASSERT_EQUAL_UINT32(400, w.score);   // 208 - 165 = 43 px above ground
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Stop);

    // The slide ends with the hero standing on the ground row, then the walk
    // to the castle door stays on the ground.
    int guard = 0;
    while (w.phase == Phase::FlagSlide && guard++ < 900) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::FlagWalk);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));

    while (w.phase != Phase::LevelComplete && guard++ < 900) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::LevelComplete);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FALSE(w.player.visible);
    TEST_ASSERT_EQUAL_UINT16(0, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT32(400 + 400u * 50u, w.score);

    // Start shows the WORLD card for the next level (World 1-2) keeping the
    // run state, then the level begins.
    InputState start;
    start.start = true;
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World12);
    TEST_ASSERT_TRUE(w.level == LevelId::World11);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World12);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_UINT32(400 + 400u * 50u, w.score);
    TEST_ASSERT_EQUAL_UINT8(3, w.lives);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
}

void test_level_timer_counts_down(void) {
    World w;
    w.newGame();
    stepN(w, 24);
    TEST_ASSERT_EQUAL_UINT16(399, w.timeLeft);
    stepN(w, 24);
    TEST_ASSERT_EQUAL_UINT16(398, w.timeLeft);
}

void test_player_animation_distance_tracks_ground_travel(void) {
    // Idle: the walk/run distance stays at 0 (idle is time-based via animTicks).
    World idle;
    idle.debugStartInLevel(LevelId::World11);
    idle.enemyCount = 0;
    stepN(idle, 30);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, idle.player.animDistance);

    // Walking right accumulates the hero's ground travel in pixels.
    World walk;
    walk.debugStartInLevel(LevelId::World11);
    walk.enemyCount = 0;
    walk.player.onGround = true;   // host debugStep skips engine collision
    InputState right;
    right.right = true;
    stepN(walk, 30, right);
    const float walked = walk.player.animDistance;
    TEST_ASSERT_TRUE(walked > 0.0f);
    TEST_ASSERT_TRUE(walked <= 30.0f * kMaxWalkSpeed + 0.01f);
    stepN(walk, 30, right);
    TEST_ASSERT_TRUE(walk.player.animDistance > walked);

    // Running covers more ground (and therefore advances frames further).
    World run;
    run.debugStartInLevel(LevelId::World11);
    run.enemyCount = 0;
    run.player.onGround = true;
    InputState runRight = right;
    runRight.run = true;
    stepN(run, 30, runRight);
    TEST_ASSERT_TRUE(run.player.animDistance > walked);
    TEST_ASSERT_TRUE(run.player.animDistance <= 30.0f * kMaxRunSpeed + 0.01f);

    // Starting a level resets the distance (walk cycle starts on frame 0).
    walk.debugStartInLevel(LevelId::World11);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, walk.player.animDistance);
}

void test_enemy_activates_as_camera_approaches(void) {
    World w;
    w.newGame();
    TEST_ASSERT_FALSE(w.enemies[0].spawned);
    w.cameraX = 100.0f;
    w.teleportPlayerFeet(200.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    stepN(w, 2);
    TEST_ASSERT_TRUE(w.enemies[0].spawned);
    TEST_ASSERT_TRUE(w.enemies[0].state == EnemyState::Walk);
    TEST_ASSERT_EQUAL_INT(-1, w.enemies[0].dir);
}

void test_goomba_patrols_and_reverses_on_wall(void) {
    World w;
    w.newGame();
    Enemy& g = w.enemies[0];
    g.spawned = true;
    g.state = EnemyState::Walk;
    g.w = 14;
    g.h = 14;
    g.x = 28.0f * 16.0f - 14.0f - 2.0f;   // just left of the pipe at col 28
    g.y = 13.0f * 16.0f - 14.0f;
    g.dir = 1;                             // walking right into the pipe
    g.vy = 0.0f;
    w.teleportPlayerFeet(20.0f * 16.0f, 13.0f * 16.0f);
    stepN(w, 10);
    TEST_ASSERT_EQUAL_INT(-1, g.dir);
    TEST_ASSERT_TRUE(g.x <= 28.0f * 16.0f - 14.0f + 0.01f);
}

void test_world12_start_pipe_a_to_underground(void) {
    World w;
    w.debugStartInLevel(LevelId::World12);
    TEST_ASSERT_TRUE(w.level == LevelId::World12);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("1-2", w.def().label);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_EQUAL_INT(0, w.blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(34, w.coinCount);       // 17 underground + 17 coin room
    // Spawn is on the open ground between the decorative castle and pipe A
    // (col 2 is the castle doorway and is walled in on both sides).
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FALSE(w.isCellSolid(6, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(6, 11));
    TEST_ASSERT_FALSE(w.isCellSolid(7, 12));      // free to the right
    TEST_ASSERT_FALSE(w.isCellSolid(7, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(6, 13));

    // Walk into the horizontal pipe A mouth (col 10, rows 11..12). The rules
    // layer is engine-free (debugStep does not integrate position), so place
    // the player at the mouth; the engine-driven path is covered by the bench
    // `walk --level 1-2` check.
    const uint8_t rev0 = w.levelRevision;
    w.player.x = 10.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f;
    w.teleportPlayerFeet(w.player.x, 13.0f * 16.0f);
    w.player.onGround = true;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));

    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);           // underground
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Underground);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underground);
    TEST_ASSERT_TRUE(w.levelRevision != rev0);
    TEST_ASSERT_EQUAL_INT(231, w.blockCount);     // 5 ? + 225 bricks + 1-Up ceiling brick
    TEST_ASSERT_EQUAL_INT(21, w.enemyCount);      // 18 walkers + 3 Piranha Plants
    TEST_ASSERT_TRUE(w.platformCount == 4);
    TEST_ASSERT_TRUE(w.player.y < 0.0f);          // falling in from the ceiling gap
}

void test_world12_intro_is_autonomous(void) {
    World w;
    w.debugStartInLevel(LevelId::World12);
    TEST_ASSERT_TRUE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);

    // Player input is ignored in the intro area: holding Left/Jump/Run still
    // walks the hero right on the ground without jumping or firing.
    w.player.fire = true;
    w.player.onGround = true;
    InputState in;
    in.left = true;
    in.jump = true;
    in.run = true;
    w.debugStep(in);
    TEST_ASSERT_TRUE(w.player.vx > 0.0f);
    TEST_ASSERT_TRUE(w.player.vy >= 0.0f);
    TEST_ASSERT_FALSE(w.fireballs[0].active);

    // With no input at all, reaching the pipe mouth enters it automatically;
    // the hero slides into the mouth, vanishes, and the warp starts.
    w.teleportPlayerFeet(10.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));
    stepN(w, 6);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             10.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f + 4.5f,
                             w.player.x);
    stepN(w, World::kPipeTicks - 6);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.player.visible);

    // Control returns once underground: Left now walks left.
    w.teleportPlayerFeet(2.0f * 16.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    InputState left;
    left.left = true;
    w.debugStep(left);
    TEST_ASSERT_TRUE(w.player.vx < 0.0f);
}

void test_world12_pipe_b_coin_room_and_pipe_c_back(void) {
    World w;
    w.debugStartInRoom(LevelId::World12, 1);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_EQUAL_INT(231, w.blockCount);

    // Collect one underground coin first: it must survive the coin room trip.
    int underCoin = -1;
    for (int i = 0; i < w.coinCount; ++i) {
        if (w.coins[i].room == 1) { underCoin = i; break; }
    }
    TEST_ASSERT_TRUE(underCoin >= 0);
    Coin& uc = w.coins[underCoin];
    w.teleportPlayerFeet(static_cast<float>(uc.tx) * 16.0f,
                         static_cast<float>(uc.ty) * 16.0f + 16.0f);
    w.player.y = static_cast<float>(uc.ty) * 16.0f;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(uc.collected);
    TEST_ASSERT_EQUAL_UINT16(1, w.coinsCollected);

    // Stand on pipe B (cols 103..104, local top row 10) and press Down.
    const uint8_t rev0 = w.levelRevision;
    w.teleportPlayerFeet(104.0f * 16.0f - static_cast<float>(w.player.width) * 0.5f,
                         10.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeDown);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(2, w.room);           // coin room (sub-room)
    TEST_ASSERT_TRUE(w.inSubRoom());
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Underground);
    TEST_ASSERT_TRUE(w.levelRevision != rev0);
    TEST_ASSERT_EQUAL_INT(1, w.blockCount);       // coin-room ten-coin brick
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);

    // Collect one coin-room coin (room 2, local (4,8)).
    int roomCoin = -1;
    for (int i = 0; i < w.coinCount; ++i) {
        if (w.coins[i].room == 2) { roomCoin = i; break; }
    }
    TEST_ASSERT_TRUE(roomCoin >= 0);
    Coin& rc = w.coins[roomCoin];
    w.teleportPlayerFeet(static_cast<float>(rc.tx) * 16.0f,
                         static_cast<float>(rc.ty) * 16.0f + 16.0f);
    w.player.y = static_cast<float>(rc.ty) * 16.0f;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(rc.collected);

    // Walk right into the coin room exit mouth (local col 13, rows 11..12).
    const uint8_t rev1 = w.levelRevision;
    w.player.x = 13.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f;
    w.teleportPlayerFeet(w.player.x, 13.0f * 16.0f);
    w.player.onGround = true;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);           // back in the underground
    TEST_ASSERT_TRUE(w.levelRevision != rev1);
    TEST_ASSERT_EQUAL_INT(231, w.blockCount);     // underground blocks restored
    TEST_ASSERT_TRUE(w.coins[underCoin].collected);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 116.0f * 16.0f,
                             w.player.x + static_cast<float>(w.player.width) * 0.5f);
}

void test_world12_pipe_d_to_end_flagpole_and_world13_card(void) {
    World w;
    w.debugStartInRoom(LevelId::World12, 1);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);

    // Walk right into pipe D mouth (cols 166..168, local rows 8..9) while
    // standing on the brick platform (local row 10 top = y 160).
    w.player.x = 166.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f;
    w.teleportPlayerFeet(w.player.x, 10.0f * 16.0f);
    w.player.onGround = true;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(3, w.room);           // End overworld
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_EQUAL_INT(0, w.blockCount);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f * 16.0f,
                             w.player.x + static_cast<float>(w.player.width) * 0.5f);

    // Flagpole at local col 22 (poleX = 22*16 + 8).
    w.player.x = 22.0f * 16.0f + 8.0f - static_cast<float>(w.player.width);
    w.player.y = 150.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::FlagSlide);

    int guard = 0;
    while (w.phase != Phase::LevelComplete && guard++ < 1200) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::LevelComplete);

    // Clearing 1-2 advances behind the WORLD 1-3 card, keeping the hero.
    InputState start;
    start.start = true;
    w.player.big = true;
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World13);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.level == LevelId::World13);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.player.big);
}

void test_world13_layout_blocks_and_coins(void) {
    World w;
    w.debugStartInLevel(LevelId::World13);
    TEST_ASSERT_TRUE(w.level == LevelId::World13);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("1-3", w.def().label);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Athletic);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_INT(164, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());

    // One power-up ? block at (59,10); 23 open coins; no hidden blocks.
    TEST_ASSERT_EQUAL_INT(1, w.blockCount);
    TEST_ASSERT_EQUAL_INT(59, w.blocks[0].tx);
    TEST_ASSERT_EQUAL_INT(10, w.blocks[0].ty);
    TEST_ASSERT_TRUE(w.blocks[0].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.findBlock(59, 10) >= 0);
    TEST_ASSERT_EQUAL_INT(23, w.coinCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);

    // Terrain: start/end ground, the gap, an island top, hard block.
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(16, 13));   // gap after the start ground
    TEST_ASSERT_TRUE(w.isCellSolid(129, 13));   // end ground starts at col 129
    TEST_ASSERT_TRUE(w.isCellSolid(163, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(40, 4));     // tall island top row
    TEST_ASSERT_FALSE(w.isCellSolid(40, 5));    // top overhang, shaft is 41..45
    // SMB1 island supports are background art: only the green top row is
    // solid, so the hero passes in front of the maroon shafts.
    TEST_ASSERT_FALSE(w.isCellSolid(41, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(45, 14));   // shaft art reaches room bottom
    TEST_ASSERT_TRUE(w.isCellSolid(59, 10));    // ? block tile
    TEST_ASSERT_TRUE(w.isCellSolid(140, 10));   // hard-block pyramid

    // Decorative map art is not solid: castle wall, flagpole, cloud.
    TEST_ASSERT_FALSE(w.isCellSolid(2, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(152, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(18, 2));

    // 1-1/1-2 keep the 400-second limit.
    World a;
    a.debugStartInLevel(LevelId::World11);
    TEST_ASSERT_EQUAL_UINT16(400, a.timeLeft);
    World b;
    b.debugStartInLevel(LevelId::World12);
    TEST_ASSERT_EQUAL_UINT16(400, b.timeLeft);
}

void test_world13_enemy_table_matches_original(void) {
    World w;
    w.debugStartInLevel(LevelId::World13);
    TEST_ASSERT_EQUAL_INT(8, w.enemyCount);
    int goombas = 0, reds = 0, paras = 0;
    bool goomba80 = false;
    bool koopa30 = false;
    bool para74 = false;
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        if (e.type == EnemyType::Goomba) ++goombas;
        if (e.type == EnemyType::RedKoopa) ++reds;
        if (e.type == EnemyType::ParatroopaRed) ++paras;
        if (e.type == EnemyType::Goomba && e.spawnX == 80 &&
            e.spawnFeetRow == 5) {
            goomba80 = true;
        }
        if (e.type == EnemyType::RedKoopa && e.spawnX == 30 &&
            e.spawnFeetRow == 5) {
            koopa30 = true;
        }
        if (e.type == EnemyType::ParatroopaRed && e.spawnX == 74 &&
            e.spawnFeetRow == 5) {
            para74 = true;
        }
    }
    TEST_ASSERT_EQUAL_INT(3, goombas);
    TEST_ASSERT_EQUAL_INT(3, reds);
    TEST_ASSERT_EQUAL_INT(2, paras);
    TEST_ASSERT_TRUE(goomba80);
    TEST_ASSERT_TRUE(koopa30);
    TEST_ASSERT_TRUE(para74);
}

void test_world13_platforms_move_and_wrap(void) {
    World w;
    w.debugStartInLevel(LevelId::World13);
    TEST_ASSERT_EQUAL_INT(4, w.platformCount);

    // Platform 0: vertical lift at col 55 row 6, rows 1..13, starts down.
    const Platform& v = w.platforms[0];
    TEST_ASSERT_TRUE(v.kind == PlatformKind::Vertical);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 55.0f * 16.0f, v.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, v.y);
    TEST_ASSERT_EQUAL_INT(48, v.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, v.minY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, v.maxY);
    TEST_ASSERT_TRUE(v.dir > 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, v.speed);

    // Platforms 1..3: horizontal lifts, 3 tiles wide, 3-tile window left.
    struct Expect { int x, row; };
    const Expect exp[3] = {{86, 8}, {94, 9}, {131, 6}};
    for (int i = 0; i < 3; ++i) {
        const Platform& p = w.platforms[1 + i];
        TEST_ASSERT_TRUE(p.kind == PlatformKind::Horizontal);
        TEST_ASSERT_EQUAL_INT(48, p.w);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(exp[i].x) * 16.0f,
                                 p.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(exp[i].row) * 16.0f,
                                 p.y);
        TEST_ASSERT_FLOAT_WITHIN(0.01f,
                                 static_cast<float>(exp[i].x - 3) * 16.0f,
                                 p.minX);
        TEST_ASSERT_FLOAT_WITHIN(0.01f,
                                 static_cast<float>(exp[i].x) * 16.0f,
                                 p.maxX);
        TEST_ASSERT_TRUE(p.dir < 0);
    }

    // One tick moves the vertical lift down and the horizontal ones left.
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f + 0.5f, w.platforms[0].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 86.0f * 16.0f - 0.5f, w.platforms[1].x);

    // Horizontal lift wraps to its start column after crossing minX.
    World h;
    h.debugStartInLevel(LevelId::World13);
    stepN(h, 96);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 83.0f * 16.0f, h.platforms[1].x);
    h.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 86.0f * 16.0f, h.platforms[1].x);

    // Vertical lift wraps from maxY to minY.
    World q;
    q.debugStartInLevel(LevelId::World13);
    stepN(q, 224);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, q.platforms[0].y);
    q.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, q.platforms[0].y);

    // Rules-side carrying: standing on a horizontal lift moves with it.
    World c;
    c.debugStartInLevel(LevelId::World13);
    const float px = c.platforms[1].x;
    c.teleportPlayerFeet(px + 24.0f, c.platforms[1].y);
    c.player.onGround = true;
    const float startX = c.player.x;
    stepN(c, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startX - 2.0f, c.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, px - 2.0f, c.platforms[1].x);
}

void test_world13_checkpoint_flagpole_and_world14_card(void) {
    // Checkpoint page 4: the safe island under the CHECK POINT label (col 65).
    World w;
    w.debugStartInLevel(LevelId::World13);
    w.teleportPlayerFeet(78.0f * 16.0f, 6.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.cameraX >= 65.0f * 16.0f);
    w.hurtPlayerForTest();
    for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 65.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));

    // Flagpole at col 152; clearing 1-3 advances behind the WORLD 1-4 card,
    // keeping the hero's power form.
    World f;
    f.debugStartInLevel(LevelId::World13);
    f.player.big = true;
    f.player.height = kPlayerBigHeight;
    f.player.x = 152.0f * 16.0f + 8.0f - static_cast<float>(f.player.width);
    f.player.y = 150.0f;
    f.player.onGround = false;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.phase == Phase::FlagSlide);
    int guard = 0;
    while (f.phase != Phase::LevelComplete && guard++ < 1200) {
        f.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(f.phase == Phase::LevelComplete);
    InputState start;
    start.start = true;
    f.debugStep(start);
    TEST_ASSERT_TRUE(f.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(f.cardLevel() == LevelId::World14);
    stepN(f, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(f.level == LevelId::World14);
    TEST_ASSERT_TRUE(f.phase == Phase::Playing);
    TEST_ASSERT_TRUE(f.player.big);
}

void test_world14_layout_blocks_and_hazards(void) {
    World w;
    w.debugStartInLevel(LevelId::World14);
    TEST_ASSERT_TRUE(w.level == LevelId::World14);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("1-4", w.def().label);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Castle);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_INT(160, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(104, w.def().flameSpawnX);

    // Blocks: one power-up ? at (30,6) plus the 6 hidden coin blocks; no
    // open coins, enemies, trampolines, podoboos or extra hidden-1UP cells.
    TEST_ASSERT_EQUAL_INT(7, w.blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(0, w.coinCount);
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.podobooCount);
    const int qi = w.findBlock(30, 6);
    TEST_ASSERT_TRUE(qi >= 0);
    TEST_ASSERT_TRUE(w.blocks[qi].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[qi].state == BlockState::Active);

    // 11 SMB1 EmptyBlocks are permanent hard terrain, not block entries.
    const int empty[11][2] = {
        {23, 6}, {30, 10}, {37, 6}, {49, 6}, {60, 6}, {67, 6},
        {76, 9}, {80, 4}, {84, 9}, {88, 4}, {92, 9},
    };
    for (const auto& e : empty) {
        TEST_ASSERT_EQUAL_INT(-1, w.findBlock(e[0], e[1]));
        TEST_ASSERT_TRUE(w.isCellSolid(e[0], e[1]));
    }

    // Terrain: full ceiling, start stairs, lava pits, raised floor, pillars.
    TEST_ASSERT_TRUE(w.isCellSolid(0, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(159, 2));
    TEST_ASSERT_FALSE(w.isCellSolid(0, 1));
    TEST_ASSERT_TRUE(w.isCellSolid(2, 7));      // spawn step
    TEST_ASSERT_TRUE(w.isCellSolid(0, 7));
    TEST_ASSERT_FALSE(w.isCellSolid(3, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(3, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(4, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(5, 10));
    // Lava pools are blank in the tilemap and non-solid.
    TEST_ASSERT_FALSE(w.isCellSolid(13, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(13, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(14, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(26, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(32, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(33, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(29, 10));    // pillar left of the ? block
    TEST_ASSERT_TRUE(w.isCellSolid(31, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(35, 10));    // raised corridor floor
    TEST_ASSERT_TRUE(w.isCellSolid(71, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(72, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(103, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(104, 10));  // gap before the hidden blocks
    TEST_ASSERT_FALSE(w.isCellSolid(115, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(116, 10));
    // Hanging columns at cols 80 and 88 (brick over hard block).
    TEST_ASSERT_TRUE(w.isCellSolid(80, 3));
    TEST_ASSERT_TRUE(w.isCellSolid(88, 3));
    TEST_ASSERT_FALSE(w.isCellSolid(88, 5));
    // Bridge over the lava pit: solid span 128..140 at row 10, lava below.
    TEST_ASSERT_TRUE(w.isCellSolid(127, 10));   // floor left of the bridge
    TEST_ASSERT_TRUE(w.isCellSolid(128, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(135, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(140, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(135, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(135, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(141, 9));    // axe pillar
    TEST_ASSERT_FALSE(w.isCellSolid(141, 8));   // axe is not painted
    TEST_ASSERT_FALSE(w.isCellSolid(142, 8));   // hanging ledge is rows 3..5
    TEST_ASSERT_TRUE(w.isCellSolid(142, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(159, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(153, 11));  // Toad cell is stripped
    TEST_ASSERT_FALSE(w.isCellSolid(153, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(153, 13));

    // Lava pools (4): top row kills like a pit.
    TEST_ASSERT_EQUAL_INT(4, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(13, w.lava[0].tx);
    TEST_ASSERT_EQUAL_INT(12, w.lava[0].ty);
    TEST_ASSERT_EQUAL_INT(2, w.lava[0].w);
    TEST_ASSERT_EQUAL_INT(3, w.lava[0].h);
    TEST_ASSERT_EQUAL_INT(128, w.lava[3].tx);
    TEST_ASSERT_EQUAL_INT(13, w.lava[3].ty);
    TEST_ASSERT_EQUAL_INT(13, w.lava[3].w);
    TEST_ASSERT_EQUAL_INT(2, w.lava[3].h);
    {
        World lv;
        lv.debugStartInLevel(LevelId::World14);
        lv.fireBarCount = 0;
        lv.teleportPlayerFeet(13.0f * 16.0f + 2.0f, 12.0f * 16.0f);
        lv.player.onGround = false;
        lv.debugStep(InputState{});
        TEST_ASSERT_TRUE(lv.phase == Phase::Dying);
    }

    // Fire bars: 7 short (6 balls) slow bars; 6 ccw ($1d, spin subtracts) and
    // 1 cw ($1b, spin adds).
    TEST_ASSERT_EQUAL_INT(7, w.fireBarCount);
    const int bars[7][3] = {
        {30, 10, -1}, {49, 6, -1}, {60, 6, -1}, {67, 6, -1},
        {76, 9, -1}, {84, 9, -1}, {88, 4, 1},
    };
    for (int i = 0; i < 7; ++i) {
        TEST_ASSERT_EQUAL_INT(6, World::fireBarBallCount(w.fireBars[i].length));
        TEST_ASSERT_EQUAL_UINT8(World::kFireBarSpeedSlow, w.fireBars[i].speed);
        TEST_ASSERT_EQUAL_INT(bars[i][0], w.fireBars[i].tx);
        TEST_ASSERT_EQUAL_INT(bars[i][1], w.fireBars[i].ty);
        TEST_ASSERT_EQUAL_INT(bars[i][2], w.fireBars[i].dir);
    }

    // One 2-tile horizontal lift above the bridge (SMB1 InitHoriPlatform).
    TEST_ASSERT_EQUAL_INT(1, w.platformCount);
    const Platform& p = w.platforms[0];
    TEST_ASSERT_TRUE(p.kind == PlatformKind::Horizontal);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, p.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, p.y);
    TEST_ASSERT_EQUAL_INT(32, p.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, p.minX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, p.maxX);
    TEST_ASSERT_TRUE(p.dir < 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, p.speed);
}

void test_world14_lift_moves_wraps_and_carries(void) {
    World w;
    w.debugStartInLevel(LevelId::World14);
    w.fireBarCount = 0;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f - 0.5f, w.platforms[0].x);

    // 3 tiles of travel at 0.5 px/tick = 96 ticks, then wrap to maxCol.
    World h;
    h.debugStartInLevel(LevelId::World14);
    h.fireBarCount = 0;
    stepN(h, 96);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, h.platforms[0].x);
    h.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, h.platforms[0].x);

    // Standing on the lift carries the hero with it.
    World c;
    c.debugStartInLevel(LevelId::World14);
    c.fireBarCount = 0;
    c.player.starTicks = 30000;
    const float px = c.platforms[0].x;
    c.teleportPlayerFeet(px + 16.0f, c.platforms[0].y);
    c.player.onGround = true;
    const float startX = c.player.x;
    stepN(c, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startX - 2.0f, c.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, px - 2.0f, c.platforms[0].x);
}

void test_world14_hidden_coin_blocks(void) {
    World w;
    w.debugStartInLevel(LevelId::World14);
    const int hidden[6][2] = {
        {106, 9}, {107, 5}, {109, 9}, {110, 5}, {112, 9}, {113, 5},
    };
    for (const auto& hc : hidden) {
        const int bi = w.findBlock(hc[0], hc[1]);
        TEST_ASSERT_TRUE(bi >= 0);
        TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::HiddenCoin);
        TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Active);
        // Invisible but solid from the start.
        TEST_ASSERT_TRUE(w.isCellSolid(hc[0], hc[1]));
    }
    TEST_ASSERT_FALSE(w.isCellSolid(108, 9));   // blank neighbouring cell

    // First bump: one coin, 200 points, Coin sfx, becomes a used block.
    w.bumpBlockAt(106, 9);
    const int bi = w.findBlock(106, 9);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Used);
    TEST_ASSERT_EQUAL_UINT16(1, w.coinsCollected);
    TEST_ASSERT_EQUAL_UINT32(200, w.score);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Coin));
    TEST_ASSERT_EQUAL_INT(1, popupsWithValue(w, 200));
    TEST_ASSERT_TRUE(w.isCellSolid(106, 9));    // used block stays solid

    // Second bump only bumps (no second coin).
    w.bumpBlockAt(106, 9);
    TEST_ASSERT_EQUAL_UINT16(1, w.coinsCollected);
    TEST_ASSERT_EQUAL_UINT32(200, w.score);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Bump));

    // The other five still give their own coin.
    for (int i = 1; i < 6; ++i) {
        w.bumpBlockAt(hidden[i][0], hidden[i][1]);
    }
    TEST_ASSERT_EQUAL_UINT16(6, w.coinsCollected);
    TEST_ASSERT_EQUAL_UINT32(1200, w.score);
}

void test_world12_moving_platforms_move_and_carry(void) {
    World w;
    w.debugStartInRoom(LevelId::World12, 1);
    TEST_ASSERT_EQUAL_INT(4, w.platformCount);
    // Platform 0: cols 139..142, starts row 7 (y=112), moves down 0.5 px/tick.
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 139.0f * 16.0f, w.platforms[0].x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 7.0f * 16.0f, w.platforms[0].y);
    TEST_ASSERT_EQUAL_INT(64, w.platforms[0].w);
    TEST_ASSERT_TRUE(w.platforms[0].dir > 0);
    // Platform 1 starts at row 13 (y=208, bottom) and wraps to row 1 (y=16).
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, w.platforms[1].y);
    // Platform 2 starts at row 1 (y=16) and moves up, wrapping to row 13.
    TEST_ASSERT_TRUE(w.platforms[2].dir < 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, w.platforms[2].y);

    // First tick: platform 1 (at the bottom) wraps to the top and does not
    // carry; platform 2 (at the top, moving up) wraps to the bottom.
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, w.platforms[1].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, w.platforms[2].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 7.0f * 16.0f + 0.5f, w.platforms[0].y);

    // Rules-only riding: standing on platform 0 carries the player down.
    const float top = w.platforms[0].y;
    w.teleportPlayerFeet(w.platforms[0].x + 32.0f, top);
    w.player.onGround = true;
    stepN(w, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, top + 2.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, top + 2.0f, w.platforms[0].y);

    // An airborne player is not carried.
    w.teleportPlayerFeet(w.platforms[0].x + 32.0f, w.platforms[0].y);
    w.player.onGround = false;
    const float before = w.player.y;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, before, w.player.y);
}

void test_world12_brick_break_marks_revision(void) {
    World w;
    w.debugStartInRoom(LevelId::World12, 1);
    int bi = -1;
    for (int i = 0; i < w.blockCount; ++i) {
        if (w.blocks[i].kind == BlockKind::Brick) { bi = i; break; }
    }
    TEST_ASSERT_TRUE(bi >= 0);
    const uint8_t rev0 = w.blockRevision;
    const int tx = w.blocks[bi].tx;
    const int ty = w.blocks[bi].ty;
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    w.bumpBlockAt(tx, ty);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Broken);
    TEST_ASSERT_TRUE(w.blockRevision != rev0);
    TEST_ASSERT_FALSE(w.isCellSolid(tx, ty));

    // The first ? block of the 5-block row is the power-up.
    const int qi = w.findBlock(10, 9);
    TEST_ASSERT_TRUE(qi >= 0);
    TEST_ASSERT_TRUE(w.blocks[qi].kind == BlockKind::QuestionPower);
    const int ci = w.findBlock(12, 9);
    TEST_ASSERT_TRUE(ci >= 0);
    TEST_ASSERT_TRUE(w.blocks[ci].kind == BlockKind::QuestionCoin);
}

void test_world12_block_contents_match_original(void) {
    World w;
    w.debugStartInRoom(LevelId::World12, 1);
    TEST_ASSERT_EQUAL_INT(231, w.blockCount);
    TEST_ASSERT_EQUAL_INT(BlockKind::QuestionPower, w.blocks[w.findBlock(10, 9)].kind);
    for (int x = 11; x <= 14; ++x) {
        const int qi = w.findBlock(x, 9);
        TEST_ASSERT_TRUE(qi >= 0);
        TEST_ASSERT_EQUAL_INT(BlockKind::QuestionCoin, w.blocks[qi].kind);
    }
    // SMB1 brick items: B-coins, B-power, B-star, B-1up (ceiling row).
    const int bcoin1 = w.findBlock(29, 8);
    TEST_ASSERT_TRUE(bcoin1 >= 0);
    TEST_ASSERT_EQUAL_INT(BlockKind::TenCoinBrick, w.blocks[bcoin1].kind);
    TEST_ASSERT_EQUAL_INT(10, w.blocks[bcoin1].coinsLeft);
    const int bcoin2 = w.findBlock(73, 8);
    TEST_ASSERT_TRUE(bcoin2 >= 0);
    TEST_ASSERT_EQUAL_INT(BlockKind::TenCoinBrick, w.blocks[bcoin2].kind);
    const int bpow1 = w.findBlock(69, 8);
    TEST_ASSERT_TRUE(bpow1 >= 0);
    TEST_ASSERT_EQUAL_INT(BlockKind::PowerBrick, w.blocks[bpow1].kind);
    const int bpow2 = w.findBlock(150, 8);
    TEST_ASSERT_TRUE(bpow2 >= 0);
    TEST_ASSERT_EQUAL_INT(BlockKind::PowerBrick, w.blocks[bpow2].kind);
    const int bstar = w.findBlock(46, 7);
    TEST_ASSERT_TRUE(bstar >= 0);
    TEST_ASSERT_EQUAL_INT(BlockKind::StarBrick, w.blocks[bstar].kind);
    const int b1up = w.findBlock(89, 2);
    TEST_ASSERT_TRUE(b1up >= 0);
    TEST_ASSERT_EQUAL_INT(BlockKind::OneUpBrick, w.blocks[b1up].kind);

    // Coin room: 17 coins and the ten-coin brick at local (12, 9).
    World c;
    c.debugStartInRoom(LevelId::World12, 2);
    TEST_ASSERT_EQUAL_UINT8(2, c.room);
    TEST_ASSERT_EQUAL_INT(1, c.blockCount);
    TEST_ASSERT_EQUAL_INT(12, c.blocks[0].tx);
    TEST_ASSERT_EQUAL_INT(9, c.blocks[0].ty);
    TEST_ASSERT_EQUAL_INT(BlockKind::TenCoinBrick, c.blocks[0].kind);
    int room2Coins = 0;
    for (int i = 0; i < c.coinCount; ++i) {
        if (c.coins[i].room == 2) ++room2Coins;
    }
    TEST_ASSERT_EQUAL_INT(17, room2Coins);
}

void test_world12_item_bricks_release_items_and_never_break(void) {
    World w;
    w.debugStartInRoom(LevelId::World12, 1);
    // Small hero bumps the B-power brick: mushroom + used block, stays solid.
    const int pbi = w.findBlock(69, 8);
    TEST_ASSERT_TRUE(pbi >= 0);
    w.bumpBlockAt(69, 8);
    TEST_ASSERT_EQUAL_INT(BlockKind::PowerBrick, w.blocks[pbi].kind);
    TEST_ASSERT_TRUE(w.blocks[pbi].state == BlockState::Used);
    TEST_ASSERT_TRUE(w.isCellSolid(69, 8));
    TEST_ASSERT_EQUAL_INT(1, activeItems(w));
    bool mushroom = false;
    for (const auto& it : w.items) {
        if (it.active && it.type == ItemType::Mushroom) mushroom = true;
    }
    TEST_ASSERT_TRUE(mushroom);

    // Big hero bumps the ceiling 1-Up brick: 1-Up, used, never breaks.
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    const int ui = w.findBlock(89, 2);
    TEST_ASSERT_TRUE(ui >= 0);
    w.bumpBlockAt(89, 2);
    TEST_ASSERT_TRUE(w.blocks[ui].state == BlockState::Used);
    TEST_ASSERT_TRUE(w.isCellSolid(89, 2));
    bool oneUp = false;
    for (const auto& it : w.items) {
        if (it.active && it.type == ItemType::OneUp) oneUp = true;
    }
    TEST_ASSERT_TRUE(oneUp);

    // Big hero bumping a B-power brick does not break it either.
    const int pbi2 = w.findBlock(150, 8);
    w.bumpBlockAt(150, 8);
    TEST_ASSERT_TRUE(w.blocks[pbi2].state == BlockState::Used);
    TEST_ASSERT_TRUE(w.isCellSolid(150, 8));
}

void test_world12_enemy_table_matches_original(void) {
    World w;
    w.debugStartInRoom(LevelId::World12, 1);
    TEST_ASSERT_EQUAL_INT(21, w.enemyCount);
    int goombas = 0, koopas = 0, reds = 0, piranhas = 0;
    bool s16 = false, s17 = false, s73 = false, g47 = false, g79 = false;
    bool g102 = false, g138 = false, red146 = false;
    bool p103 = false, p109 = false, p115 = false;
    int triple = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        switch (e.type) {
            case EnemyType::Goomba: ++goombas; break;
            case EnemyType::Koopa: ++koopas; break;
            case EnemyType::RedKoopa: ++reds; break;
            case EnemyType::PiranhaPlant: ++piranhas; break;
        }
        if (e.type == EnemyType::Goomba && e.spawnGroup == 0 && e.spawnX == 16 &&
            e.spawnFeetRow == 13) s16 = true;
        if (e.type == EnemyType::Goomba && e.spawnGroup == 0 && e.spawnX == 17 &&
            e.spawnFeetRow == 12) s17 = true;
        if (e.type == EnemyType::Goomba && e.spawnGroup == 0 && e.spawnX == 73 &&
            e.spawnFeetRow == 5) s73 = true;
        if (e.type == EnemyType::Koopa && e.spawnX == 47 &&
            e.spawnFeetRow == 13 && e.spawnGroup > 0) g47 = true;
        if (e.type == EnemyType::Goomba && e.spawnX == 79 &&
            e.spawnFeetRow == 9 && e.spawnGroup > 0) g79 = true;
        if (e.type == EnemyType::Goomba && e.spawnX == 102 &&
            e.spawnFeetRow == 13 && e.spawnGroup > 0) {
            g102 = true;
            ++triple;
        }
        if (e.type == EnemyType::Goomba && e.spawnX == 138 &&
            e.spawnFeetRow == 9 && e.spawnGroup > 0) g138 = true;
        if (e.type == EnemyType::RedKoopa && e.spawnX == 146 &&
            e.spawnFeetRow == 13) red146 = true;
        if (e.type == EnemyType::PiranhaPlant && e.spawnX == 103 &&
            e.spawnFeetRow == 10) p103 = true;
        if (e.type == EnemyType::PiranhaPlant && e.spawnX == 109 &&
            e.spawnFeetRow == 9) p109 = true;
        if (e.type == EnemyType::PiranhaPlant && e.spawnX == 115 &&
            e.spawnFeetRow == 11) p115 = true;
    }
    TEST_ASSERT_EQUAL_INT(14, goombas);
    TEST_ASSERT_EQUAL_INT(3, koopas);
    TEST_ASSERT_EQUAL_INT(1, reds);
    TEST_ASSERT_EQUAL_INT(3, piranhas);
    TEST_ASSERT_EQUAL_INT(3, triple);
    TEST_ASSERT_TRUE(s16);
    TEST_ASSERT_TRUE(s17);
    TEST_ASSERT_TRUE(s73);
    TEST_ASSERT_TRUE(g47);
    TEST_ASSERT_TRUE(g79);
    TEST_ASSERT_TRUE(g102);
    TEST_ASSERT_TRUE(g138);
    TEST_ASSERT_TRUE(red146);
    TEST_ASSERT_TRUE(p103);
    TEST_ASSERT_TRUE(p109);
    TEST_ASSERT_TRUE(p115);

    // End room: pair of Goombas keyed at local col 1 and pipe D's plant.
    World e;
    e.debugStartInRoom(LevelId::World12, 3);
    TEST_ASSERT_EQUAL_INT(3, e.enemyCount);
    int endGoombas = 0, endPlants = 0;
    for (int i = 0; i < e.enemyCount; ++i) {
        const Enemy& en = e.enemies[i];
        if (en.type == EnemyType::Goomba && en.spawnX == 1 &&
            en.spawnFeetRow == 13 && en.spawnGroup > 0) ++endGoombas;
        if (en.type == EnemyType::PiranhaPlant && en.spawnX == 3 &&
            en.spawnFeetRow == 11) ++endPlants;
    }
    TEST_ASSERT_EQUAL_INT(2, endGoombas);
    TEST_ASSERT_EQUAL_INT(1, endPlants);
}

void test_world12_red_koopa_turns_at_ledge(void) {
    World w;
    w.debugStartInRoom(LevelId::World12, 1);
    Enemy* red = nullptr;
    Enemy* green = nullptr;
    for (int i = 0; i < w.enemyCount; ++i) {
        if (w.enemies[i].type == EnemyType::RedKoopa) red = &w.enemies[i];
        if (w.enemies[i].type == EnemyType::Koopa && w.enemies[i].spawnGroup == 0) {
            green = &w.enemies[i];
        }
    }
    TEST_ASSERT_TRUE(red != nullptr);
    TEST_ASSERT_TRUE(green != nullptr);
    // Keep the camera near the floor segment so the Koopas stay on screen
    // (SMB1 OffscreenBoundsCheck erases enemies left far behind).
    w.teleportPlayerFeet(150.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;

    // Floor segment at cols 145..152, pit at 138..144: walking left toward
    // the edge makes the red Koopa turn back instead of falling in.
    red->spawned = true;
    red->state = EnemyState::Walk;
    red->w = 14;
    red->h = 24;
    red->x = 145.0f * 16.0f + 4.0f;
    red->y = 13.0f * 16.0f - 24.0f;
    red->dir = -1;
    red->vy = 0.0f;
    red->vx = 0.0f;
    int guard = 0;
    while (red->dir < 0 && guard++ < 80) w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, red->dir);
    TEST_ASSERT_TRUE(red->state == EnemyState::Walk);
    stepN(w, 40);
    TEST_ASSERT_TRUE(red->state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 13.0f * 16.0f,
                             red->y + static_cast<float>(red->h));
    TEST_ASSERT_TRUE(red->x >= 145.0f * 16.0f - 6.0f);

    // A green Koopa at the same spot walks off the edge and falls.
    green->spawned = true;
    green->state = EnemyState::Walk;
    green->w = 14;
    green->h = 24;
    green->x = 145.0f * 16.0f + 4.0f;
    green->y = 13.0f * 16.0f - 24.0f;
    green->dir = -1;
    green->vy = 0.0f;
    green->vx = 0.0f;
    stepN(w, 60);
    TEST_ASSERT_TRUE(green->state == EnemyState::Dead ||
                     green->y + static_cast<float>(green->h) > 13.0f * 16.0f + 8.0f);
}

void test_world12_piranha_plant_cycle_and_pipe_rule(void) {
    World w;
    w.debugStartInRoom(LevelId::World12, 1);
    Enemy* plant = nullptr;
    for (int i = 0; i < w.enemyCount; ++i) {
        if (w.enemies[i].type == EnemyType::PiranhaPlant &&
            w.enemies[i].spawnX == 103) {
            plant = &w.enemies[i];
        }
    }
    TEST_ASSERT_TRUE(plant != nullptr);
    // Player far away at col 88, camera close enough to spawn the plant.
    w.cameraX = 1360.0f;
    w.teleportPlayerFeet(88.0f * 16.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    stepN(w, 2);
    TEST_ASSERT_TRUE(plant->spawned);
    TEST_ASSERT_TRUE(plant->state == EnemyState::Piranha);
    TEST_ASSERT_EQUAL_INT(0, plant->emerge);

    // Hidden for kPiranhaHideTicks, then rises one pixel per tick.
    stepN(w, World::kPiranhaHideTicks);
    TEST_ASSERT_EQUAL_INT(1, plant->emerge);
    stepN(w, World::kPiranhaHeight - 1);
    TEST_ASSERT_EQUAL_INT(World::kPiranhaHeight, plant->emerge);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             10.0f * 16.0f - static_cast<float>(World::kPiranhaHeight),
                             plant->y);
    // Waits out of the pipe, then sinks back in.
    stepN(w, World::kPiranhaOutTicks + 1);
    TEST_ASSERT_TRUE(plant->emerge < World::kPiranhaHeight);
    stepN(w, World::kPiranhaHeight);
    TEST_ASSERT_EQUAL_INT(0, plant->emerge);

    // Player standing on the pipe keeps the plant hidden.
    World p;
    p.debugStartInRoom(LevelId::World12, 1);
    Enemy* plant2 = nullptr;
    for (int i = 0; i < p.enemyCount; ++i) {
        if (p.enemies[i].type == EnemyType::PiranhaPlant &&
            p.enemies[i].spawnX == 103) {
            plant2 = &p.enemies[i];
        }
    }
    p.cameraX = 1360.0f;
    p.teleportPlayerFeet(104.0f * 16.0f - static_cast<float>(p.player.width) * 0.5f,
                         10.0f * 16.0f);
    p.player.onGround = true;
    stepN(p, World::kPiranhaHideTicks + 20);
    TEST_ASSERT_TRUE(plant2->spawned);
    TEST_ASSERT_EQUAL_INT(0, plant2->emerge);
    // Stepping off the pipe lets it emerge again.
    p.teleportPlayerFeet(88.0f * 16.0f, 13.0f * 16.0f);
    p.player.onGround = true;
    stepN(p, 24);
    TEST_ASSERT_TRUE(plant2->emerge > 0);
}

void test_world12_piranha_plant_hurts_and_dies_to_fireball_or_star(void) {
    // Side contact hurts; a stomp attempt does NOT bounce (not stompable).
    {
        World w;
        w.debugStartInRoom(LevelId::World12, 1);
        Enemy* plant = nullptr;
        for (int i = 0; i < w.enemyCount; ++i) {
            if (w.enemies[i].type == EnemyType::PiranhaPlant &&
                w.enemies[i].spawnX == 103) {
                plant = &w.enemies[i];
            }
        }
        w.cameraX = 1360.0f;
        w.teleportPlayerFeet(88.0f * 16.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        stepN(w, 1 + World::kPiranhaHideTicks + World::kPiranhaHeight);
        TEST_ASSERT_EQUAL_INT(World::kPiranhaHeight, plant->emerge);
        w.player.big = true;
        w.player.height = kPlayerBigHeight;
        w.player.x = plant->x;
        w.player.y = plant->y - 4.0f;
        w.player.vy = 2.0f;
        w.player.onGround = false;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::Shrinking);
        TEST_ASSERT_FALSE(hasSfx(w, Sfx::Stomp));
    }
    // Fireball kills the emerged plant.
    {
        World w;
        w.debugStartInRoom(LevelId::World12, 1);
        Enemy* plant = nullptr;
        for (int i = 0; i < w.enemyCount; ++i) {
            if (w.enemies[i].type == EnemyType::PiranhaPlant &&
                w.enemies[i].spawnX == 103) {
                plant = &w.enemies[i];
            }
        }
        w.cameraX = 1450.0f;
        w.teleportPlayerFeet(88.0f * 16.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        plant->emerge = World::kPiranhaHeight;
        plant->piranhaStage = 2;
        plant->timer = 0;
        plant->y = 10.0f * 16.0f - static_cast<float>(World::kPiranhaHeight);
        w.fireballs[0].active = true;
        w.fireballs[0].w = 8;
        w.fireballs[0].h = 8;
        w.fireballs[0].x = plant->x + 4.0f;
        w.fireballs[0].y = plant->y + 6.0f;
        w.fireballs[0].vx = 0.5f;
        w.fireballs[0].vy = 0.0f;
        w.fireballs[0].timer = 0;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(plant->state == EnemyState::Dead);
        TEST_ASSERT_TRUE(hasSfx(w, Sfx::Kick));
    }
    // Starman kills on contact without hurting the hero.
    {
        World w;
        w.debugStartInRoom(LevelId::World12, 1);
        Enemy* plant = nullptr;
        for (int i = 0; i < w.enemyCount; ++i) {
            if (w.enemies[i].type == EnemyType::PiranhaPlant &&
                w.enemies[i].spawnX == 103) {
                plant = &w.enemies[i];
            }
        }
        w.cameraX = 1360.0f;
        w.teleportPlayerFeet(88.0f * 16.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        plant->emerge = World::kPiranhaHeight;
        plant->piranhaStage = 2;
        plant->y = 10.0f * 16.0f - static_cast<float>(World::kPiranhaHeight);
        w.player.starTicks = 60;
        w.player.x = plant->x;
        w.player.y = plant->y;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(plant->state == EnemyState::Dead);
        TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    }
}

void test_title_flow_game_over_and_continue(void) {
    World w;
    w.bootTitle();
    TEST_ASSERT_TRUE(w.phase == Phase::Title);
    TEST_ASSERT_FALSE(w.continueAvailable());
    // Title ignores movement, waits for Start.
    InputState move;
    move.right = true;
    w.debugStep(move);
    TEST_ASSERT_TRUE(w.phase == Phase::Title);

    // Start: WORLD 1-1 card, then the level; card ignores input.
    InputState start;
    start.start = true;
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World11);
    w.debugStep(move);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    stepN(w, World::kWorldCardTicks - 1);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World11);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);

    // Lose the last life -> Game Over; Start returns to the title and offers
    // continue.
    w.score = 1234;
    w.coinsCollected = 7;
    w.lives = 1;
    w.hurtPlayerForTest();
    for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::GameOver);
    TEST_ASSERT_TRUE(w.continueAvailable());
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.phase == Phase::Title);
    TEST_ASSERT_TRUE(w.continueAvailable());

    // A + Start continues from the start of the saved world with fresh stats.
    w.debugStep(InputState{});   // release Start
    InputState cont;
    cont.start = true;
    cont.jump = true;
    w.debugStep(cont);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World11);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World11);
    TEST_ASSERT_EQUAL_UINT8(3, w.lives);
    TEST_ASSERT_EQUAL_UINT32(0, w.score);
    TEST_ASSERT_EQUAL_UINT16(0, w.coinsCollected);
    TEST_ASSERT_FALSE(w.continueAvailable());

    // Game Over also returns to the title on its own after the timer, and a
    // plain Start then starts a new game.
    w.lives = 1;
    w.hurtPlayerForTest();
    for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::GameOver);
    stepN(w, World::kGameOverTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Title);
    w.debugStep(InputState{});   // release any held buttons
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World11);
    TEST_ASSERT_EQUAL_UINT8(3, w.lives);
}

void test_checkpoint_respawn_after_halfway(void) {
    // 1-1: halfway page col 80. Before it, death restarts at the start.
    {
        World w;
        w.newGame();
        w.teleportPlayerFeet(20.0f * 16.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        w.hurtPlayerForTest();
        for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::Playing);
        TEST_ASSERT_EQUAL_UINT8(2, w.lives);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f * 16.0f + 2.0f, w.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, w.cameraX);
    }
    // After the halfway page, death respawns on the checkpoint page.
    {
        World w;
        w.newGame();
        w.teleportPlayerFeet(90.0f * 16.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.cameraX >= 80.0f * 16.0f);
        w.hurtPlayerForTest();
        for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::Playing);
        TEST_ASSERT_EQUAL_UINT8(2, w.lives);
        TEST_ASSERT_FALSE(w.player.big);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f * 16.0f + 2.0f, w.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f * 16.0f, w.cameraX);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                                 w.player.y + static_cast<float>(w.player.height));
    }
    // 1-2 underground checkpoint is at col 96.
    {
        World w;
        w.debugStartInRoom(LevelId::World12, 1);
        w.teleportPlayerFeet(106.0f * 16.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        w.hurtPlayerForTest();
        for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::Playing);
        TEST_ASSERT_EQUAL_UINT8(1, w.room);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f + 2.0f, w.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f, w.cameraX);
    }
}

void test_athletic_platform_kinds(void) {
    World w;
    w.newGame();
    w.platformCount = 4;
    for (auto& p : w.platforms) p = Platform{};
    Platform& h = w.platforms[0];
    h.kind = PlatformKind::Horizontal;
    h.x = 4.0f * 16.0f;
    h.y = 8.0f * 16.0f;
    h.w = 32;
    h.h = 16;
    h.minX = 4.0f * 16.0f;
    h.maxX = 8.0f * 16.0f;
    h.dir = 1;
    h.speed = 0.5f;
    Platform& f = w.platforms[1];
    f.kind = PlatformKind::Flimsy;
    f.x = 10.0f * 16.0f;
    f.y = 6.0f * 16.0f;
    f.w = 32;
    f.h = 16;
    Platform& b0 = w.platforms[2];
    b0.kind = PlatformKind::Balance;
    b0.x = 14.0f * 16.0f;
    b0.y = 8.0f * 16.0f;
    b0.w = 32;
    b0.h = 16;
    b0.minY = 6.0f * 16.0f;
    b0.maxY = 10.0f * 16.0f;
    b0.speed = 0.5f;
    b0.link = 3;
    Platform& b1 = w.platforms[3];
    b1.kind = PlatformKind::Balance;
    b1.x = 16.0f * 16.0f;
    b1.y = 8.0f * 16.0f;
    b1.w = 32;
    b1.h = 16;
    b1.minY = 6.0f * 16.0f;
    b1.maxY = 10.0f * 16.0f;
    b1.speed = 0.5f;
    b1.link = 2;

    // Horizontal lift moves and carries the rider sideways.
    w.teleportPlayerFeet(4.0f * 16.0f + 8.0f, 8.0f * 16.0f);
    w.player.onGround = true;
    stepN(w, 2);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f * 16.0f + 1.0f, h.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f * 16.0f + 9.0f, w.player.x);

    // Horizontal wrap teleports without carrying.
    h.x = 8.0f * 16.0f - 0.2f;
    w.teleportPlayerFeet(h.x + 8.0f, h.y);
    w.player.onGround = true;
    const float pxBefore = w.player.x;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f * 16.0f, h.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, pxBefore, w.player.x);

    // Flimsy lift stays put until stepped on, then falls carrying the rider.
    w.teleportPlayerFeet(10.0f * 16.0f + 8.0f, 6.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.triggered);
    const float fY1 = f.y;
    TEST_ASSERT_TRUE(fY1 > 6.0f * 16.0f);
    stepN(w, 8);
    TEST_ASSERT_TRUE(f.y > fY1 + 2.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, f.y,
                             w.player.y + static_cast<float>(w.player.height));

    // Balance pair: weight on the left lowers it and raises the right.
    w.teleportPlayerFeet(14.0f * 16.0f + 8.0f, 8.0f * 16.0f);
    w.player.onGround = true;
    stepN(w, 2);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.0f * 16.0f + 1.0f, b0.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.0f * 16.0f - 1.0f, b1.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.0f * 16.0f + 1.0f,
                             w.player.y + static_cast<float>(w.player.height));
    // Clamped at the bottom of the travel range.
    b0.y = 10.0f * 16.0f;
    b1.y = 6.0f * 16.0f;
    w.teleportPlayerFeet(14.0f * 16.0f + 8.0f, 10.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f, b0.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, b1.y);
}

void test_paratroopas_hop_hover_and_lose_wings(void) {
    // Green Paratroopa hops along the ground.
    {
        World w;
        w.newGame();
        Enemy& e = w.enemies[0];
        e.type = EnemyType::ParatroopaGreen;
        e.spawned = true;
        e.state = EnemyState::Walk;
        e.w = 14;
        e.h = 24;
        e.x = 100.0f;
        e.y = 13.0f * 16.0f - 24.0f;
        e.dir = -1;
        e.vy = 0.0f;
        w.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        bool hopped = false;
        for (int i = 0; i < 20 && !hopped; ++i) {
            w.debugStep(InputState{});
            hopped = e.vy < -0.5f;
        }
        TEST_ASSERT_TRUE(hopped);
        TEST_ASSERT_TRUE(e.type == EnemyType::ParatroopaGreen);
    }
    // Stomping removes the wings: becomes a green Koopa, next stomp -> shell.
    {
        World w;
        w.newGame();
        Enemy& e = w.enemies[0];
        e.type = EnemyType::ParatroopaGreen;
        e.spawned = true;
        e.state = EnemyState::Walk;
        e.w = 14;
        e.h = 24;
        e.x = 200.0f;
        e.y = 13.0f * 16.0f - 24.0f;
        e.dir = -1;
        e.vy = 0.0f;
        w.player.x = e.x;
        w.player.y = e.y - static_cast<float>(w.player.height) + 12.0f;
        w.player.vy = 1.0f;
        w.player.onGround = false;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(e.type == EnemyType::Koopa);
        TEST_ASSERT_TRUE(e.state == EnemyState::Walk);
        TEST_ASSERT_TRUE(w.player.vy < 0.0f);
        w.player.x = e.x;
        w.player.y = e.y - static_cast<float>(w.player.height) + 12.0f;
        w.player.vy = 1.0f;
        w.player.onGround = false;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(e.state == EnemyState::ShellIdle);
    }
    // Red Paratroopa hovers up and down in place; stomped -> green Koopa.
    {
        World w;
        w.newGame();
        Enemy& e = w.enemies[0];
        e.type = EnemyType::ParatroopaRed;
        e.spawned = true;
        e.state = EnemyState::Walk;
        e.w = 14;
        e.h = 24;
        e.x = 100.0f;
        e.y = 100.0f;
        e.baseY = 100.0f;
        e.dir = -1;
        w.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        const float x0 = e.x;
        stepN(w, 20);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, x0, e.x);
        TEST_ASSERT_TRUE(e.y > 100.0f);
        stepN(w, 90);
        TEST_ASSERT_TRUE(e.y >= 100.0f);
        TEST_ASSERT_TRUE(e.y <= 100.0f + 32.0f + 0.01f);
        e.animTicks = 0;
        e.y = 100.0f;
        w.player.x = e.x;
        w.player.y = e.y - static_cast<float>(w.player.height) + 12.0f;
        w.player.vy = 1.0f;
        w.player.onGround = false;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(e.type == EnemyType::Koopa);
        TEST_ASSERT_TRUE(e.state == EnemyState::Walk);
    }
}

void test_trampoline_bounce_and_high_bounce(void) {
    auto feetOf = [](const World& w) {
        return w.player.y + static_cast<float>(w.player.height);
    };
    const float top = 11.0f * 16.0f;   // board at col 20, top row 11

    // Landing on an idle board starts the SMB1 4-stage cycle: the hero sinks
    // 16 px with the plate over 8 ticks, rises 16 px over 8 ticks, then
    // launches at -7 px/tick (default JumpspringForce).
    {
        World w;
        w.newGame();
        w.trampolineCount = 1;
        w.trampolines[0] = Trampoline{};
        w.trampolines[0].tx = 20;
        w.trampolines[0].ty = 11;
        Trampoline& t = w.trampolines[0];
        w.teleportPlayerFeet(20.0f * 16.0f + 2.0f, top);
        w.player.onGround = true;
        w.debugStep(InputState{});               // landing tick: starts stage 1
        TEST_ASSERT_EQUAL_UINT8(1, t.anim);
        TEST_ASSERT_FALSE(w.isEngineDriven());
        TEST_ASSERT_FLOAT_WITHIN(0.01f, top, feetOf(w));
        stepN(w, 4);                             // stage 1: 4 ticks down 2 px
        TEST_ASSERT_EQUAL_UINT8(2, t.anim);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, top + 8.0f, feetOf(w));
        stepN(w, 4);                             // stage 2: full compression
        TEST_ASSERT_EQUAL_UINT8(3, t.anim);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, top + 16.0f, feetOf(w));
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f, trampolineTopOffset(2));
        stepN(w, 4);                             // stage 3: rebound starts
        TEST_ASSERT_EQUAL_UINT8(4, t.anim);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, top + 8.0f, feetOf(w));
        stepN(w, 3);                             // 15th tick: 2 px from the top
        TEST_ASSERT_EQUAL_UINT8(4, t.anim);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, top + 2.0f, feetOf(w));
        w.debugStep(InputState{});               // 16th tick: launch
        TEST_ASSERT_EQUAL_UINT8(0, t.anim);
        TEST_ASSERT_TRUE(w.isEngineDriven());
        TEST_ASSERT_FLOAT_WITHIN(0.01f, top, feetOf(w));
        TEST_ASSERT_FLOAT_WITHIN(0.01f, -7.0f, w.player.vy);
        TEST_ASSERT_FALSE(w.player.onGround);
    }

    // A fresh A press during the compression (stages 2-4) raises the launch
    // to -12 px/tick; holding A from before the landing does not.
    {
        World w;
        w.newGame();
        w.trampolineCount = 1;
        w.trampolines[0] = Trampoline{};
        w.trampolines[0].tx = 20;
        w.trampolines[0].ty = 11;
        Trampoline& t = w.trampolines[0];
        InputState held;
        held.jump = true;
        w.player.onGround = false;
        w.debugStep(held);                       // A was already held while falling
        w.teleportPlayerFeet(20.0f * 16.0f + 2.0f, top);
        w.player.onGround = true;
        w.debugStep(held);                       // landing while A is held
        TEST_ASSERT_EQUAL_UINT8(1, t.anim);
        stepN(w, 6, held);                       // 6 animation ticks (stage 2)
        TEST_ASSERT_EQUAL_UINT8(2, t.anim);
        TEST_ASSERT_FALSE(t.strong);
        w.debugStep(InputState{});               // release A (no edge)
        w.debugStep(held);                       // fresh A press on stage 2
        TEST_ASSERT_TRUE(t.strong);
        stepN(w, 7, held);                       // 15 animation ticks so far
        w.debugStep(held);                       // 16th tick: launch
        TEST_ASSERT_EQUAL_UINT8(0, t.anim);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, -12.0f, w.player.vy);
    }

    // Landing detection needs the feet on the board top and the hero over
    // its 16 px column; the board is solid for two tiles (rows ty, ty+1).
    {
        World w;
        w.newGame();
        w.trampolineCount = 1;
        w.trampolines[0] = Trampoline{};
        w.trampolines[0].tx = 20;
        w.trampolines[0].ty = 11;
        Trampoline& t = w.trampolines[0];
        TEST_ASSERT_TRUE(w.isCellSolid(20, 11));
        TEST_ASSERT_TRUE(w.isCellSolid(20, 12));
        TEST_ASSERT_FALSE(w.isCellSolid(20, 10));
        // Beside the board on the ground: no trigger.
        w.teleportPlayerFeet(20.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_EQUAL_UINT8(0, t.anim);
        // Feet at the board top but in the next column: no trigger.
        w.teleportPlayerFeet(21.0f * 16.0f + 2.0f, top);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_EQUAL_UINT8(0, t.anim);
        // On the board top over its column: triggers.
        w.teleportPlayerFeet(20.0f * 16.0f + 2.0f, top);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_EQUAL_UINT8(1, t.anim);
    }
}

void test_castle_lava_kills_like_a_pit(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.lavaCount = 1;
    w.lava[0] = Lava{};
    w.lava[0].tx = 10;
    w.lava[0].ty = 11;
    w.lava[0].w = 4;
    w.lava[0].h = 3;
    // Feet above the surface (row 10 = 160 < 176): safe.
    w.teleportPlayerFeet(10.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    // Feet level with the surface but beside the pool: safe.
    w.teleportPlayerFeet(9.0f * 16.0f + 2.0f, 11.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    // Feet reach the lava surface inside the pool: dies like a pit.
    w.teleportPlayerFeet(11.0f * 16.0f + 2.0f, 11.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::Dying);
}

void test_firebar_spins_and_hurts(void) {
    // Short bar = 6 fireballs, long = 12; slow spin = SMB1 0x28 per tick on
    // the 8.8 state (32 angle steps per turn), clockwise adds / ccw subtracts.
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.fireBarCount = 1;
    FireBar& b = w.fireBars[0];
    b = FireBar{};
    b.tx = 20;
    b.ty = 11;
    b.length = 0;
    b.speed = World::kFireBarSpeedSlow;
    b.dir = 1;
    TEST_ASSERT_EQUAL_INT(6, World::fireBarBallCount(0));
    TEST_ASSERT_EQUAL_INT(12, World::fireBarBallCount(1));
    w.teleportPlayerFeet(30.0f * 16.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    stepN(w, 64);   // 64 * 0x28 = 0x0A00 (angle step 10)
    TEST_ASSERT_EQUAL_UINT16(0x0A00, static_cast<uint16_t>(b.spin & 0x1FFF));
    b.dir = -1;
    stepN(w, 10);   // subtract 10 * 0x28
    TEST_ASSERT_EQUAL_UINT16(
        static_cast<uint16_t>((0x0A00 - 10 * World::kFireBarSpeedSlow) & 0x1FFF),
        b.spin);

    // Contact: a ball box is 8x8 at the ball centre (pivot = tile centre).
    // Angle 0 puts the balls straight up from the pivot.
    const float px = 20.0f * 16.0f + 8.0f;   // pivot x = 328
    const float py = 11.0f * 16.0f + 8.0f;   // pivot y = 184
    {
        // Long bar (12 balls): ball part 10 sits 80 px above the pivot at
        // angle 0; the hero standing there is hurt.
        World wl;
        wl.newGame();
        wl.enemyCount = 0;
        wl.fireBarCount = 1;
        wl.fireBars[0] = FireBar{};
        FireBar& bar = wl.fireBars[0];
        bar.tx = 20;
        bar.ty = 11;
        bar.length = 1;
        bar.speed = World::kFireBarSpeedSlow;
        bar.dir = 1;
        float bx = 0.0f, by = 0.0f;
        wl.fireBarBall(bar, 10, bx, by);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, px, bx);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, py - 80.0f, by);
        wl.teleportPlayerFeet(bx - 6.0f, by + 4.0f);
        wl.player.onGround = false;
        wl.debugStep(InputState{});
        TEST_ASSERT_TRUE(wl.phase == Phase::Dying);
    }
    {
        // Short bar (6 balls): no ball at part 10 (radius 40 max), so the
        // same hero spot is safe; the outer short-ball radius (part 5) hurts.
        World ws;
        ws.newGame();
        ws.enemyCount = 0;
        ws.fireBarCount = 1;
        ws.fireBars[0] = FireBar{};
        FireBar& bar = ws.fireBars[0];
        bar.tx = 20;
        bar.ty = 11;
        bar.length = 0;
        bar.speed = World::kFireBarSpeedSlow;
        bar.dir = 1;
        ws.teleportPlayerFeet(px - 6.0f, py - 80.0f + 4.0f);
        ws.player.onGround = false;
        ws.debugStep(InputState{});
        TEST_ASSERT_TRUE(ws.phase == Phase::Playing);
        ws.teleportPlayerFeet(px - 6.0f, py - 40.0f + 4.0f);  // part 5 at angle 0
        ws.player.onGround = false;
        ws.debugStep(InputState{});
        TEST_ASSERT_TRUE(ws.phase == Phase::Dying);
        // Starman ignores the fire bar.
        World wstar;
        wstar.newGame();
        wstar.enemyCount = 0;
        wstar.fireBarCount = 1;
        wstar.fireBars[0] = FireBar{};
        FireBar& sb = wstar.fireBars[0];
        sb.tx = 20;
        sb.ty = 11;
        sb.length = 0;
        sb.speed = World::kFireBarSpeedSlow;
        sb.dir = 1;
        wstar.teleportPlayerFeet(px - 6.0f, py - 40.0f + 4.0f);
        wstar.player.onGround = false;
        wstar.player.starTicks = 10;
        wstar.debugStep(InputState{});
        TEST_ASSERT_TRUE(wstar.phase == Phase::Playing);
    }
}

void test_podoboo_leaps_from_lava_and_hurts(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.podobooCount = 1;
    Podoboo& p = w.podoboos[0];
    p = Podoboo{};
    p.tx = 20;
    p.ty = 11;                      // lava surface row 11 (y = 176)
    p.y = 11.0f * 16.0f;
    w.teleportPlayerFeet(30.0f * 16.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});      // hidden, wait 0: relaunch at -7 px/tick
    TEST_ASSERT_TRUE(p.active);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -7.0f, p.vy);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f, p.y);
    const float surface = 11.0f * 16.0f;
    float minY = p.y;
    int air = 0;
    for (int i = 0; i < 260 && p.active; ++i) {
        w.debugStep(InputState{});
        if (p.active) {
            if (p.y < minY) minY = p.y;
            ++air;
        }
    }
    TEST_ASSERT_FALSE(p.active);                     // fell back into the lava
    TEST_ASSERT_TRUE(surface - minY > 200.0f);       // SMB1 leap apex (~224 px)
    TEST_ASSERT_TRUE(air > 100);
    TEST_ASSERT_EQUAL_UINT8(World::kPodobooHideTicks, p.wait);
    stepN(w, World::kPodobooHideTicks);              // hidden wait elapses
    TEST_ASSERT_FALSE(p.active);
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(p.active);                      // leaps again

    // Contact with the 8x8 bubble hurts; Starman ignores it.
    {
        World wc;
        wc.newGame();
        wc.enemyCount = 0;
        wc.podobooCount = 1;
        Podoboo& q = wc.podoboos[0];
        q = Podoboo{};
        q.tx = 20;
        q.ty = 11;
        q.y = 100.0f;
        q.vy = 0.0f;
        q.active = true;
        wc.teleportPlayerFeet(322.0f, 104.0f);   // bubble centre (328, 100)
        wc.player.onGround = false;
        wc.debugStep(InputState{});
        TEST_ASSERT_TRUE(wc.phase == Phase::Dying);
        World wstar;
        wstar.newGame();
        wstar.enemyCount = 0;
        wstar.podobooCount = 1;
        Podoboo& q2 = wstar.podoboos[0];
        q2 = Podoboo{};
        q2.tx = 20;
        q2.ty = 11;
        q2.y = 100.0f;
        q2.vy = 0.0f;
        q2.active = true;
        wstar.teleportPlayerFeet(322.0f, 104.0f);
        wstar.player.onGround = false;
        wstar.player.starTicks = 10;
        wstar.debugStep(InputState{});
        TEST_ASSERT_TRUE(wstar.phase == Phase::Playing);
    }
}

void test_bowser_flame_travels_left_and_hurts(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.spawnFlame(200.0f, 150.0f, 128);
    Flame& f = w.flames[0];
    TEST_ASSERT_TRUE(f.active);
    TEST_ASSERT_EQUAL_INT8(-1, f.yDir);          // 150 -> 128: drifts up
    stepN(w, 10);                                // 2,1,1,1 per 4 ticks: 13 px
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 187.0f, f.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 140.0f, f.y);
    stepN(w, 30);                                // reaches the target row, stops
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 150.0f, f.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 128.0f, f.y);
    TEST_ASSERT_EQUAL_INT8(0, f.yDir);
    f.x = -30.0f;                                // left the screen: gone
    w.debugStep(InputState{});
    TEST_ASSERT_FALSE(f.active);

    // Contact with the 24x8 flame hurts; Starman ignores it.
    {
        World wc;
        wc.newGame();
        wc.enemyCount = 0;
        wc.spawnFlame(100.0f, 100.0f, 128);
        wc.teleportPlayerFeet(102.0f, 108.0f);
        wc.player.onGround = false;
        wc.debugStep(InputState{});
        TEST_ASSERT_TRUE(wc.phase == Phase::Dying);
        World wstar;
        wstar.newGame();
        wstar.enemyCount = 0;
        wstar.spawnFlame(100.0f, 100.0f, 128);
        wstar.teleportPlayerFeet(102.0f, 108.0f);
        wstar.player.onGround = false;
        wstar.player.starTicks = 10;
        wstar.debugStep(InputState{});
        TEST_ASSERT_TRUE(wstar.phase == Phase::Playing);
    }
}

void test_bowser_boss_patrol_jump_and_breath(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugStartBossRoom(1, 38, 11, 45, 10, 26, 11, 20);
    Boss& b = w.boss;
    TEST_ASSERT_TRUE(b.active);
    TEST_ASSERT_FALSE(b.real);
    TEST_ASSERT_EQUAL_UINT8(1, b.fakeKind);
    TEST_ASSERT_EQUAL_UINT8(5, b.hp);
    const float originX = 38.0f * 16.0f;
    TEST_ASSERT_FLOAT_WITHIN(0.01f, originX, b.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f - 32.0f, b.y);
    TEST_ASSERT_EQUAL_UINT8(World::kBossJumpPeriod, b.frameTimer);
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks, b.breathTimer);
    w.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;

    // Patrol: 2 px every 4th tick, clamped to origin +/- 33 px.
    stepN(w, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, originX - 2.0f, b.x);
    b.x = originX - 32.5f;
    b.dir = -1;
    stepN(w, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, originX - World::kBossPatrolRange, b.x);
    TEST_ASSERT_EQUAL_INT8(1, b.dir);

    // Jump: when the frame timer reaches 1 the boss hops (DEC Y, vy = -2),
    // then the slow-fall phase brings him back to the bridge and reloads.
    World wj;
    wj.newGame();
    wj.enemyCount = 0;
    wj.debugStartBossRoom(1, 38, 11, 45, 10, 26, 11, 20);
    Boss& bj = wj.boss;
    wj.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    wj.player.onGround = true;
    stepN(wj, 31);                      // frameTimer 32 -> 1
    TEST_ASSERT_EQUAL_UINT8(1, bj.frameTimer);
    wj.debugStep(InputState{});         // jump tick
    TEST_ASSERT_EQUAL_UINT8(0, bj.frameTimer);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -2.0f, bj.vy);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f - 32.0f - 1.0f, bj.y);
    float minY = bj.y;
    bool landed = false;
    for (int i = 0; i < 200 && !landed; ++i) {
        wj.debugStep(InputState{});
        if (bj.y < minY) minY = bj.y;
        landed = bj.onGround && bj.frameTimer == World::kBossJumpPeriod;
    }
    TEST_ASSERT_TRUE(landed);
    TEST_ASSERT_TRUE(minY < 11.0f * 16.0f - 32.0f - 20.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f - 32.0f, bj.y);
    TEST_ASSERT_EQUAL_INT8(-1, bj.dir);  // faces the hero on the left

    // Flame breath: 64-tick cadence, spawned at (boss.x - 14, boss.y + 8)
    // with the SMB1 FlameYPosData targets 144, 128, 112, 144.
    World wf;
    wf.newGame();
    wf.enemyCount = 0;
    wf.debugStartBossRoom(1, 38, 11, 45, 10, 26, 11, 20);
    Boss& bf = wf.boss;
    wf.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    wf.player.onGround = true;
    stepN(wf, World::kBossBreathTicks - 1);
    TEST_ASSERT_FALSE(wf.flames[0].active);
    wf.debugStep(InputState{});
    TEST_ASSERT_TRUE(wf.flames[0].active);
    TEST_ASSERT_EQUAL_INT(144, wf.flames[0].targetY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, bf.x - 14.0f, wf.flames[0].x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, bf.y + 8.0f, wf.flames[0].y);
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks, bf.breathTimer);
    stepN(wf, World::kBossBreathTicks);
    TEST_ASSERT_TRUE(wf.flames[1].active);
    TEST_ASSERT_EQUAL_INT(128, wf.flames[1].targetY);
}

void test_bowser_fireballs_fake_and_real_boss(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugStartBossRoom(1, 8, 11, 23, 10, 4, 11, 20);
    Boss& b = w.boss;
    w.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    for (int hit = 1; hit <= 5; ++hit) {
        Fireball& f = w.fireballs[0];
        f = Fireball{};
        f.active = true;
        f.w = 8;
        f.h = 8;
        f.x = b.x + 4.0f;
        f.y = b.y + 10.0f;
        f.vx = 1.0f;
        f.vy = 0.0f;
        w.debugStep(InputState{});
        TEST_ASSERT_FALSE(f.active);     // consumed by the hit
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(5 - hit), b.hp);
        if (hit < 5) TEST_ASSERT_FALSE(b.defeated);
    }
    TEST_ASSERT_TRUE(b.defeated);
    TEST_ASSERT_TRUE(b.vy < 0.0f);       // SMB1 defeated hop ($FE)
    TEST_ASSERT_EQUAL_UINT32(5000, w.score);
    // The fake Bowser identity follows the world (SMB1 BowserIdentities);
    // world 8 is the real Bowser and reveals nothing.
    for (int world = 1; world <= 8; ++world) {
        TEST_ASSERT_EQUAL_UINT8(world == 8 ? 0 : world,
                                World::fakeBossKind(static_cast<uint8_t>(world)));
    }
    World w8;
    w8.newGame();
    w8.enemyCount = 0;
    w8.debugStartBossRoom(8, 38, 11, 45, 10, 26, 11, 20);
    TEST_ASSERT_TRUE(w8.boss.real);
    TEST_ASSERT_EQUAL_UINT8(0, w8.boss.fakeKind);
    // Touch: Bowser hurts the hero on contact (no stomp); Starman protects.
    World wt;
    wt.newGame();
    wt.enemyCount = 0;
    wt.debugStartBossRoom(1, 38, 11, 45, 10, 26, 11, 20);
    Boss& bt = wt.boss;
    wt.teleportPlayerFeet(bt.x + 6.0f, bt.y + 30.0f);
    wt.player.onGround = false;
    wt.debugStep(InputState{});
    TEST_ASSERT_TRUE(wt.phase == Phase::Dying);
    World ws;
    ws.newGame();
    ws.enemyCount = 0;
    ws.debugStartBossRoom(1, 38, 11, 45, 10, 26, 11, 20);
    Boss& bs = ws.boss;
    ws.player.starTicks = 10;
    ws.teleportPlayerFeet(bs.x + 6.0f, bs.y + 30.0f);
    ws.player.onGround = false;
    ws.debugStep(InputState{});
    TEST_ASSERT_TRUE(ws.phase == Phase::Playing);
}

void test_axe_bridge_collapse_and_boss_defeat(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugStartBossRoom(1, 30, 11, 33, 10, 26, 11, 8);
    Boss& b = w.boss;
    TEST_ASSERT_TRUE(w.isCellSolid(26, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(33, 11));
    TEST_ASSERT_FALSE(w.isCellSolid(34, 11));
    TEST_ASSERT_FALSE(w.isCellSolid(26, 10));
    // Stand on the bridge at the axe tile (row 10 above the right end).
    w.teleportPlayerFeet(33.0f * 16.0f + 2.0f, 11.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});           // axe overlap: victory mode starts
    TEST_ASSERT_TRUE(w.axe.collected);
    TEST_ASSERT_TRUE(w.phase == Phase::CastleVictory);
    TEST_ASSERT_FALSE(w.isEngineDriven());
    TEST_ASSERT_EQUAL_UINT8(0, w.bridge.removed);
    // One tile every 4 ticks from the right end; the boss stays frozen.
    stepN(w, 4);
    TEST_ASSERT_EQUAL_UINT8(1, w.bridge.removed);
    TEST_ASSERT_FALSE(w.isCellSolid(33, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(32, 11));
    stepN(w, 27);
    TEST_ASSERT_EQUAL_UINT8(7, w.bridge.removed);
    TEST_ASSERT_TRUE(w.isCellSolid(26, 11));
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(8, w.bridge.removed);
    TEST_ASSERT_FALSE(w.isCellSolid(26, 11));
    TEST_ASSERT_TRUE(b.defeated);        // whole bridge gone -> state $40
    for (int i = 0; i < 200 && w.phase == Phase::CastleVictory; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    TEST_ASSERT_FALSE(w.castleEnding());
    TEST_ASSERT_FALSE(b.active);

    // A Bowser already downed by fireballs also enables the axe, but the
    // bridge stays intact (SMB1 skips BridgeCollapse for a defeated boss).
    World w2;
    w2.newGame();
    w2.enemyCount = 0;
    w2.debugStartBossRoom(1, 30, 11, 33, 10, 26, 11, 8);
    w2.boss.defeated = true;
    w2.boss.vy = -2.0f;
    w2.teleportPlayerFeet(33.0f * 16.0f + 2.0f, 11.0f * 16.0f);
    w2.player.onGround = true;
    w2.debugStep(InputState{});
    TEST_ASSERT_TRUE(w2.phase == Phase::CastleVictory);
    for (int i = 0; i < 300 && w2.phase == Phase::CastleVictory; ++i) {
        w2.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w2.phase == Phase::CastleMessage);
    TEST_ASSERT_EQUAL_UINT8(0, w2.bridge.removed);
    TEST_ASSERT_TRUE(w2.isCellSolid(33, 11));
}

void test_boss_hammers_and_world_rules(void) {
    // Worlds 6-7: no flame breath; hammers spawn while frameTimer == 0.
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugStartBossRoom(6, 12, 11, 27, 10, 8, 11, 20);
    Boss& b = w.boss;
    TEST_ASSERT_EQUAL_UINT8(6, b.fakeKind);
    w.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    b.frameTimer = 0;                    // drop phase: hammer every 4th tick
    b.y -= 24.0f;                        // airborne so the drop phase lasts
    b.onGround = false;
    bool spawned = false;
    for (int i = 0; i < 4 && !spawned; ++i) {
        w.debugStep(InputState{});
        for (const auto& h : w.hammers) spawned = spawned || h.active;
    }
    TEST_ASSERT_TRUE(spawned);
    bool sawHammer = false;
    for (const auto& h : w.hammers) {
        if (!h.active) continue;
        sawHammer = true;
        TEST_ASSERT_FLOAT_WITHIN(0.01f, -World::kHammerSpeedX, h.vx);
        TEST_ASSERT_TRUE(h.vy > -World::kHammerSpeedY);  // gravity applied
    }
    TEST_ASSERT_TRUE(sawHammer);
    for (int i = 0; i < 80; ++i) w.debugStep(InputState{});
    for (const auto& fl : w.flames) TEST_ASSERT_FALSE(fl.active);

    // Hammer contact hurts; Starman protects.
    World wc;
    wc.newGame();
    wc.enemyCount = 0;
    wc.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    wc.player.onGround = true;
    Hammer& hm = wc.hammers[0];
    hm = Hammer{};
    hm.active = true;
    hm.x = wc.player.x + 6.0f;
    hm.y = wc.player.y + 7.0f;
    wc.debugStep(InputState{});
    TEST_ASSERT_TRUE(wc.phase == Phase::Dying);
    World wcs;
    wcs.newGame();
    wcs.enemyCount = 0;
    wcs.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    wcs.player.onGround = true;
    wcs.player.starTicks = 10;
    Hammer& hs = wcs.hammers[0];
    hs = Hammer{};
    hs.active = true;
    hs.x = wcs.player.x + 6.0f;
    hs.y = wcs.player.y + 7.0f;
    wcs.debugStep(InputState{});
    TEST_ASSERT_TRUE(wcs.phase == Phase::Playing);

    // World 8 real Bowser: flames (1-5 and 8) and hammers (6-8) both enabled.
    World w8;
    w8.newGame();
    w8.enemyCount = 0;
    w8.debugStartBossRoom(8, 12, 11, 27, 10, 8, 11, 20);
    TEST_ASSERT_TRUE(w8.boss.real);
    TEST_ASSERT_EQUAL_UINT8(0, w8.boss.fakeKind);
    w8.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w8.player.onGround = true;
    stepN(w8, World::kBossBreathTicks);
    TEST_ASSERT_TRUE(w8.flames[0].active);
    w8.boss.frameTimer = 0;
    w8.boss.y -= 24.0f;
    w8.boss.onGround = false;
    bool hspawned = false;
    for (int i = 0; i < 4 && !hspawned; ++i) {
        w8.debugStep(InputState{});
        for (const auto& h : w8.hammers) hspawned = hspawned || h.active;
    }
    TEST_ASSERT_TRUE(hspawned);
}

void test_castle_clear_message_then_next_level(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugStartBossRoom(1, 30, 11, 33, 10, 26, 11, 8);
    w.triggerAxeForTest();
    for (int i = 0; i < 300 && w.phase == Phase::CastleVictory; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    TEST_ASSERT_FALSE(w.castleEnding());
    TEST_ASSERT_EQUAL_UINT8(3, World::castleMessageCount(false));
    TEST_ASSERT_EQUAL_UINT8(0, w.castleMessageStage());
    TEST_ASSERT_EQUAL_STRING("THANK YOU MARIO!", World::castleMessageLine(false, 0));
    TEST_ASSERT_EQUAL_STRING("BUT OUR PRINCESS IS IN", World::castleMessageLine(false, 1));
    TEST_ASSERT_EQUAL_STRING("ANOTHER CASTLE!", World::castleMessageLine(false, 2));
    TEST_ASSERT_EQUAL_STRING("", World::castleMessageLine(false, 3));
    // Each line holds for kCastleMessageTicks before the next one appears.
    stepN(w, World::kCastleMessageTicks - 1);
    TEST_ASSERT_EQUAL_UINT8(0, w.castleMessageStage());
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(1, w.castleMessageStage());
    stepN(w, World::kCastleMessageTicks);
    TEST_ASSERT_EQUAL_UINT8(2, w.castleMessageStage());
    // After the last line the levels advance like the flagpole clear:
    // 1-1 -> the WORLD 1-2 card.
    stepN(w, World::kCastleMessageTicks - 1);
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World12);
}

void test_world14_retainer_advances_to_world21(void) {
    World w;
    w.debugStartInLevel(LevelId::World14);
    w.fireBarCount = 0;
    w.player.starTicks = 30000;
    TEST_ASSERT_TRUE(w.level == LevelId::World14);

    // Stand on the axe pillar (row 9): the hero's body overlaps the axe at
    // (141,8), starting the bridge collapse.
    w.teleportPlayerFeet(141.0f * 16.0f + 2.0f, 9.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.axe.collected);
    TEST_ASSERT_TRUE(w.phase == Phase::CastleVictory);
    TEST_ASSERT_TRUE(w.bridge.present);
    TEST_ASSERT_EQUAL_UINT8(13, w.bridge.width);

    // One tile every 4 ticks from the right end (col 140 first).
    stepN(w, World::kBridgeCollapseTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.bridge.removed);
    TEST_ASSERT_FALSE(w.isBridgeSolid(140, 10));
    TEST_ASSERT_TRUE(w.isBridgeSolid(139, 10));

    int guard = 0;
    while (w.phase == Phase::CastleVictory && guard++ < 600) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    TEST_ASSERT_FALSE(w.castleEnding());
    TEST_ASSERT_EQUAL_UINT8(13, w.bridge.removed);
    TEST_ASSERT_FALSE(w.boss.active);
    TEST_ASSERT_FALSE(w.isCellSolid(130, 10));   // bridge gone mid-span

    // Retainer lines: 3 stages of 48 ticks each, then 1-4 advances to World
    // 2-1 behind the WORLD 2-1 card, keeping the hero's power form.
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    TEST_ASSERT_EQUAL_UINT8(0, w.castleMessageStage());
    TEST_ASSERT_EQUAL_STRING("THANK YOU MARIO!", World::castleMessageLine(false, 0));
    stepN(w, World::kCastleMessageTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.castleMessageStage());
    stepN(w, World::kCastleMessageTicks);
    TEST_ASSERT_EQUAL_UINT8(2, w.castleMessageStage());
    stepN(w, World::kCastleMessageTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World21);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World21);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.player.big);
}

void test_world14_flame_stream_and_boss_gate(void) {
    World w;
    w.debugStartInLevel(LevelId::World14);
    w.fireBarCount = 0;                 // isolate from fire-bar contact
    w.player.starTicks = 30000;         // flames pass over the test hero

    // Start screen: Bowser sleeps (no patrol/jump/breath) and no stream yet.
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_FALSE(w.bossAwake());
    TEST_ASSERT_FALSE(w.flameStreamArmed());
    const float bossX0 = w.boss.x;
    const float bossY0 = w.boss.y;
    stepN(w, 60);
    TEST_ASSERT_FALSE(w.bossAwake());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, bossX0, w.boss.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, bossY0, w.boss.y);
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks, w.boss.breathTimer);
    TEST_ASSERT_EQUAL_UINT8(World::kBossJumpPeriod, w.boss.frameTimer);
    for (const auto& f : w.flames) TEST_ASSERT_FALSE(f.active);

    // Camera reaches col 86 (x 1376): the $15 frenzy arms and the first flame
    // spawns 32 px past the right screen edge at FlameYPosData row 144.
    w.teleportPlayerFeet(95.0f * 16.0f, 10.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});          // camera catches up
    TEST_ASSERT_TRUE(w.cameraX >= 1376.0f);
    TEST_ASSERT_FALSE(w.bossAwake());
    w.debugStep(InputState{});          // arms and fires the first flame
    TEST_ASSERT_TRUE(w.flameStreamArmed());
    TEST_ASSERT_FALSE(w.bossAwake());
    const float spawnX = w.cameraX + 240.0f + World::kFlameEdgeOffset;
    Flame* first = nullptr;
    for (auto& f : w.flames) {
        if (f.active) first = &f;
    }
    TEST_ASSERT_TRUE(first != nullptr);
    TEST_ASSERT_EQUAL_INT(144, first->targetY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 144.0f, first->y);
    TEST_ASSERT_EQUAL_INT8(0, first->yDir);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, spawnX - 2.0f, first->x);

    // Cadence: FlameTimerData[0] + $20 = 223 ticks, then the second flame
    // spawns at FlameYPosData row 128 with no vertical drift.
    const int firstTimer = static_cast<int>(World::kFlameTimerData[0]) +
                           static_cast<int>(World::kFlameTimerBase);
    stepN(w, firstTimer);
    int second = 0;
    for (const auto& f : w.flames) {
        if (f.active && f.targetY == 128) ++second;
    }
    TEST_ASSERT_EQUAL_INT(0, second);
    w.debugStep(InputState{});
    Flame* f2 = nullptr;
    for (auto& f : w.flames) {
        if (f.active && f.targetY == 128) f2 = &f;
    }
    TEST_ASSERT_TRUE(f2 != nullptr);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 128.0f, f2->y);
    TEST_ASSERT_EQUAL_INT8(0, f2->yDir);
    TEST_ASSERT_TRUE(w.flameStreamArmed());
    TEST_ASSERT_FALSE(w.bossAwake());

    // Camera reaches Bowser (col 117+, x 1872): he wakes and the stream stops.
    w.teleportPlayerFeet(130.0f * 16.0f, 10.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});          // camera catches up at end of tick
    TEST_ASSERT_FALSE(w.bossAwake());
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.bossAwake());
    TEST_ASSERT_FALSE(w.flameStreamArmed());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, bossX0, w.boss.x);
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks - 1, w.boss.breathTimer);
    TEST_ASSERT_EQUAL_UINT8(World::kBossJumpPeriod - 1, w.boss.frameTimer);

    // He patrols now, no new edge flame appears, and the 64-tick breath
    // starts from his mouth instead.
    bool breath = false;
    for (int i = 0; i < 80; ++i) {
        w.debugStep(InputState{});
        for (const auto& f : w.flames) {
            if (!f.active) continue;
            TEST_ASSERT_TRUE(f.x < w.cameraX + 200.0f);  // no edge stream
            if (f.x < bossX0 + 40.0f && f.x > bossX0 - 120.0f) breath = true;
        }
    }
    TEST_ASSERT_TRUE(breath);
    TEST_ASSERT_TRUE(w.boss.x < bossX0);   // patrol started
}

void test_princess_ending_unlocks_hard_mode_world_select(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugStartBossRoom(8, 30, 11, 33, 10, 26, 11, 8);
    w.triggerAxeForTest();
    for (int i = 0; i < 400 && w.phase == Phase::CastleVictory; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    TEST_ASSERT_TRUE(w.castleEnding());
    TEST_ASSERT_EQUAL_UINT8(5, World::castleMessageCount(true));
    TEST_ASSERT_EQUAL_STRING("THANK YOU MARIO!", World::castleMessageLine(true, 0));
    TEST_ASSERT_EQUAL_STRING("YOUR QUEST IS OVER.", World::castleMessageLine(true, 1));
    TEST_ASSERT_EQUAL_STRING("WE PRESENT YOU A NEW QUEST.", World::castleMessageLine(true, 2));
    TEST_ASSERT_EQUAL_STRING("PUSH BUTTON B", World::castleMessageLine(true, 3));
    TEST_ASSERT_EQUAL_STRING("TO SELECT A WORLD", World::castleMessageLine(true, 4));
    TEST_ASSERT_FALSE(w.hardModeUnlocked());
    InputState bIn;
    bIn.run = true;
    // B is ignored until the whole ending has been shown.
    w.debugStep(bIn);
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    TEST_ASSERT_FALSE(w.hardModeUnlocked());
    // Advance to the last line (stage 4); it then waits there for B.
    stepN(w, World::kCastleMessageTicks * 4);
    TEST_ASSERT_EQUAL_UINT8(4, w.castleMessageStage());
    stepN(w, World::kCastleMessageTicks * 3);
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    TEST_ASSERT_EQUAL_UINT8(4, w.castleMessageStage());
    // Fresh B press: unlock the world select and return to the title.
    w.debugStep(bIn);
    TEST_ASSERT_TRUE(w.phase == Phase::Title);
    TEST_ASSERT_TRUE(w.hardModeUnlocked());
    TEST_ASSERT_EQUAL_UINT8(1, w.worldSelect());
    TEST_ASSERT_FALSE(w.hardMode());
    w.debugStep(InputState{});   // release B
    // Title: B cycles the selected world 1..8 and wraps around.
    w.debugStep(bIn);            // 1 -> 2
    TEST_ASSERT_EQUAL_UINT8(2, w.worldSelect());
    w.debugStep(InputState{});
    for (int i = 0; i < 6; ++i) {  // 2 -> 8
        w.debugStep(bIn);
        w.debugStep(InputState{});
    }
    TEST_ASSERT_EQUAL_UINT8(8, w.worldSelect());
    w.debugStep(bIn);            // 8 -> 1 (wrap)
    TEST_ASSERT_EQUAL_UINT8(1, w.worldSelect());
    w.debugStep(InputState{});
    w.debugStep(bIn);            // 1 -> 2
    w.debugStep(InputState{});
    // World select + Start: Hard Mode is on; world 2's first implemented
    // level is 2-1, so the start shows the WORLD 2-1 card and loads it.
    InputState startIn;
    startIn.start = true;
    w.debugStep(startIn);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World21);
    TEST_ASSERT_TRUE(w.hardMode());
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World21);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("2-1", w.def().label);
    TEST_ASSERT_EQUAL_INT(33, w.enemyCount);
    // A title without the unlock ignores B and starts in normal mode.
    World wl;
    wl.bootTitle();
    wl.debugStep(bIn);
    TEST_ASSERT_EQUAL_UINT8(1, wl.worldSelect());
    TEST_ASSERT_FALSE(wl.hardModeUnlocked());
    wl.debugStep(InputState{});
    wl.debugStep(startIn);
    TEST_ASSERT_TRUE(wl.phase == Phase::WorldCard);
    TEST_ASSERT_FALSE(wl.hardMode());
}

void test_level_spawns_are_clear(void) {
    // Regression guard (World 1-2 spawned inside the castle doorway at col 2,
    // walled in on both sides): every level's start spawn must have a free
    // body column for small and big hero, free cells to the right, and solid
    // ground under the feet. (Walking from the spawn is an engine-driven path
    // covered by the bench `walk --level 1-2` / `walk --level 1-1` runs.)
    const LevelId levels[] = {LevelId::World11, LevelId::World12,
                              LevelId::World13, LevelId::World14,
                              LevelId::World21, LevelId::World22,
                              LevelId::World23, LevelId::World24,
                              LevelId::World31, LevelId::World32,
                              LevelId::World33, LevelId::World34,
                              LevelId::World41, LevelId::World42,
                              LevelId::World43, LevelId::World44,
                              LevelId::World51, LevelId::World52,
                              LevelId::World53, LevelId::World54,
                              LevelId::World61, LevelId::World62,
                              LevelId::World63, LevelId::World64,
                              LevelId::World71, LevelId::World72,
                              LevelId::World73, LevelId::World74,
                              LevelId::World81, LevelId::World82,
                              LevelId::World83, LevelId::World84};
    for (LevelId id : levels) {
        World w;
        w.debugStartInLevel(id);
        const auto& d = w.def();
        TEST_ASSERT_FALSE(w.isCellSolid(d.startTileX, d.startFeetY - 1));
        TEST_ASSERT_FALSE(w.isCellSolid(d.startTileX, d.startFeetY - 2));
        TEST_ASSERT_FALSE(w.isCellSolid(d.startTileX + 1, d.startFeetY - 1));
        TEST_ASSERT_FALSE(w.isCellSolid(d.startTileX + 1, d.startFeetY - 2));
        TEST_ASSERT_TRUE(w.isCellSolid(d.startTileX, d.startFeetY));
    }
}

void test_big_crouch_slide_under_low_ceiling(void) {
    World w;
    w.debugStartInRoom(LevelId::World12, 1);
    // Cols 54..55 have a brick overhang at row 11 (row 12 free, row 13 ground).
    TEST_ASSERT_TRUE(w.isCellSolid(54, 11));
    TEST_ASSERT_FALSE(w.isCellSolid(54, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(54, 13));

    // Big hero crouched under the overhang cannot stand up when Down is
    // released: stays 16 px tall with the feet planted.
    w.player.big = true;
    w.player.crouching = true;
    w.player.height = kPlayerCrouchHeight;
    w.player.x = 54.0f * 16.0f + 2.0f;
    w.teleportPlayerFeet(w.player.x, 13.0f * 16.0f);
    w.player.onGround = true;
    TEST_ASSERT_FALSE(w.canStandTall());
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.player.crouching);
    TEST_ASSERT_EQUAL_INT(kPlayerCrouchHeight, w.player.height);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));

    // Once the body clears the overhang (col 56) he stands up again.
    w.player.x = 56.0f * 16.0f + 2.0f;
    w.player.height = kPlayerCrouchHeight;
    w.player.crouching = true;
    w.teleportPlayerFeet(w.player.x, 13.0f * 16.0f);
    w.player.onGround = true;
    TEST_ASSERT_TRUE(w.canStandTall());
    w.debugStep(InputState{});
    TEST_ASSERT_FALSE(w.player.crouching);
    TEST_ASSERT_EQUAL_INT(kPlayerBigHeight, w.player.height);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));

    // In the open, holding Down crouches the big hero to the 16 px hitbox.
    // (Col 44 has no enemy nearby: cols 48/50 hold Goombas.)
    w.player.x = 44.0f * 16.0f + 2.0f;
    w.player.height = kPlayerBigHeight;
    w.player.crouching = false;
    w.teleportPlayerFeet(w.player.x, 13.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.player.crouching);
    TEST_ASSERT_EQUAL_INT(kPlayerCrouchHeight, w.player.height);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
}

void test_underwater_swim_stroke_and_buoyancy(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    w.debugSetUnderwater(true);
    TEST_ASSERT_TRUE(w.underwater());
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underwater);

    // Mid-water, not grounded: no input sinks with the swim fall force (SMB1
    // FallMForceData[5] = 0x0A/256).
    w.teleportPlayerFeet(20.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    w.player.onGround = false;
    w.player.vy = 0.0f;
    w.player.swimTimer = 0;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.0005f, kSwimGravityFall, w.player.vy);

    // Fresh A press: a stroke starts at -2 px/tick (SMB1 $FE), reloads the
    // 0x20 stroke timer and plays the stomp-bank swim tick.
    InputState a;
    a.jump = true;
    w.debugStep(a);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -kSwimStrokeSpeed, w.player.vy);
    TEST_ASSERT_EQUAL_UINT8(kSwimTimerTicks, w.player.swimTimer);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Stomp));

    // Holding A keeps the lighter rising force (JumpMForceData[5] = 0x0D/256)
    // while the stroke timer counts down; releasing A dumps the fall force.
    w.debugStep(a);
    TEST_ASSERT_EQUAL_UINT8(kSwimTimerTicks - 1, w.player.swimTimer);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -kSwimStrokeSpeed + kSwimGravityRise, w.player.vy);
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(kSwimTimerTicks - 2, w.player.swimTimer);
    TEST_ASSERT_FLOAT_WITHIN(0.001f,
        -kSwimStrokeSpeed + kSwimGravityRise + kSwimGravityFall, w.player.vy);

    // A fresh press while the timer is still loaded restarts the stroke.
    w.debugStep(a);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -kSwimStrokeSpeed, w.player.vy);
    TEST_ASSERT_EQUAL_UINT8(kSwimTimerTicks, w.player.swimTimer);

    // Hold A for the rest of the timer: still rising when it expires, so the
    // next fresh press cannot stroke (SMB1 ProcJumping).
    for (int i = 0; i < kSwimTimerTicks; ++i) w.debugStep(a);
    TEST_ASSERT_EQUAL_UINT8(0, w.player.swimTimer);
    TEST_ASSERT_TRUE(w.player.vy < 0.0f);
    const float beforeRelease = w.player.vy;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.001f, beforeRelease + kSwimGravityFall, w.player.vy);
    const float beforePress = w.player.vy;
    w.debugStep(a);
    TEST_ASSERT_EQUAL_UINT8(0, w.player.swimTimer);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, beforePress + kSwimGravityRise, w.player.vy);

    // Falling/neutral and a fresh press strokes again.
    w.player.vy = 0.5f;
    w.player.onGround = false;
    w.player.swimTimer = 0;
    w.debugStep(InputState{});
    w.debugStep(a);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -kSwimStrokeSpeed, w.player.vy);

    // A stroke at or above the water surface (top y < $14) is zeroed, though
    // the timer still reloads (SMB1 ProcJumping).
    w.teleportPlayerFeet(20.0f * 16.0f + 2.0f, kSwimSurfaceY + 10.0f);  // y = 15 < 20
    w.player.onGround = false;
    w.player.vy = 0.0f;
    w.player.swimTimer = 0;
    w.debugStep(InputState{});
    w.debugStep(a);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, w.player.vy);
    TEST_ASSERT_EQUAL_UINT8(kSwimTimerTicks, w.player.swimTimer);

    // Underwater horizontal cap: 1.5 px/tick (SMB1 MaxRightXSpdData[1]) with
    // the walk acceleration even when B is held; a faster land speed is
    // clamped to the swim cap at once.
    w.teleportPlayerFeet(20.0f * 16.0f + 2.0f, 200.0f);
    w.player.onGround = false;
    w.player.vx = 0.0f;
    w.player.vy = 0.0f;
    w.player.swimTimer = 0;
    InputState r;
    r.right = true;
    r.run = true;
    for (int i = 0; i < 80; ++i) w.debugStep(r);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, kSwimMaxSpeed, w.player.vx);
    w.player.vx = kMaxRunSpeed;
    w.debugStep(r);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, kSwimMaxSpeed, w.player.vx);
}

void test_underwater_no_stomp(void) {
    // SMB1 ChkForPlayerInjury: in a water area (AreaType 0) every enemy
    // contact injures, even a falling hero on a Goomba's head.
    auto setupGoomba = [](World& w) -> Enemy& {
        w.enemyCount = 1;
        Enemy& g = w.enemies[0];
        g = Enemy{};
        g.spawned = true;
        g.state = EnemyState::Walk;
        g.type = EnemyType::Goomba;
        g.w = 14;
        g.h = 14;
        g.x = 100.0f;
        g.y = 13.0f * 16.0f - 14.0f;
        g.dir = -1;
        g.vy = 0.0f;
        return g;
    };

    World w;
    w.newGame();
    Enemy& g = setupGoomba(w);
    w.debugSetUnderwater(true);
    w.player.x = g.x;
    w.player.y = g.y - static_cast<float>(w.player.height) + 8.0f;
    w.player.vy = 1.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(g.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(w.phase == Phase::Dying);
    TEST_ASSERT_EQUAL_UINT32(0, w.score);

    // The same stomp on dry land still squashes the Goomba.
    World dry;
    dry.newGame();
    Enemy& d = setupGoomba(dry);
    dry.player.x = d.x;
    dry.player.y = d.y - static_cast<float>(dry.player.height) + 8.0f;
    dry.player.vy = 1.0f;
    dry.player.onGround = false;
    dry.debugStep(InputState{});
    TEST_ASSERT_TRUE(d.state == EnemyState::Squashed);
    TEST_ASSERT_TRUE(dry.phase == Phase::Playing);

    // Starman still kills on contact underwater without hurting the hero.
    World s;
    s.newGame();
    Enemy& se = setupGoomba(s);
    s.debugSetUnderwater(true);
    s.player.starTicks = 120;
    s.player.x = se.x;
    s.player.y = se.y - static_cast<float>(s.player.height) + 8.0f;
    s.player.vy = 1.0f;
    s.player.onGround = false;
    s.debugStep(InputState{});
    TEST_ASSERT_TRUE(se.state == EnemyState::Dead);
    TEST_ASSERT_TRUE(s.phase == Phase::Playing);
}

void test_water_current_weakens_swim_and_pulls(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugSetUnderwater(true);
    w.currentCount = 1;
    w.currents[0] = Current{};
    w.currents[0].tx = 20;
    w.currents[0].widthTiles = 8;   // extent 320..448, centre 384

    // Right of the centre: pulled 1 px left every other tick (SMB1
    // WhirlpoolActivate runs when FrameCounter d0 is clear).
    w.teleportPlayerFeet(400.0f, 200.0f);
    w.player.onGround = false;
    w.player.vx = 0.0f;
    w.player.vy = 0.0f;
    w.player.swimTimer = 0;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.inCurrent());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 399.0f, w.player.x);
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 399.0f, w.player.x);
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 398.0f, w.player.x);
    // After enough pulls the hero hovers around the centre.
    for (int i = 0; i < 40; ++i) w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.player.x >= 382.0f && w.player.x <= 385.0f);

    // Outside the extent there is no pull.
    w.teleportPlayerFeet(460.0f, 200.0f);
    w.player.onGround = false;
    w.player.vx = 0.0f;
    w.player.vy = 0.0f;
    w.player.swimTimer = 0;
    w.debugStep(InputState{});
    TEST_ASSERT_FALSE(w.inCurrent());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 460.0f, w.player.x);

    // Inside the current the stroke is weakened to -1 px/tick (SMB1 index 6)
    // and the rising/falling forces are 0x04 and 0x09 plus the 0x10/256
    // downward pull; vertical speed is clamped to +-1.
    w.teleportPlayerFeet(400.0f, 200.0f);
    w.player.onGround = false;
    w.player.vx = 0.0f;
    w.player.vy = 0.0f;
    w.player.swimTimer = 0;
    w.debugStep(InputState{});
    InputState a;
    a.jump = true;
    w.debugStep(a);
    TEST_ASSERT_TRUE(w.inCurrent());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -kSwimStrokeSpeedCurrent, w.player.vy);
    TEST_ASSERT_EQUAL_UINT8(kSwimTimerTicks, w.player.swimTimer);
    w.debugStep(a);
    TEST_ASSERT_FLOAT_WITHIN(0.001f,
        -kSwimStrokeSpeedCurrent + kCurrentGravityRise + kCurrentGravity, w.player.vy);
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.001f,
        -kSwimStrokeSpeedCurrent + kCurrentGravityRise + kCurrentGravity
            + kCurrentGravityFall + kCurrentGravity,
        w.player.vy);
    for (int i = 0; i < 40; ++i) w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.001f, kCurrentMaxSpeed, w.player.vy);
}

void test_coral_reef_is_solid(void) {
    World w;
    w.newGame();
    w.coralCount = 1;
    w.corals[0] = Coral{};
    w.corals[0].tx = 17;
    w.corals[0].ty = 9;
    w.corals[0].w = 3;
    w.corals[0].h = 2;
    for (int tx = 17; tx < 20; ++tx) {
        for (int ty = 9; ty < 11; ++ty) {
            TEST_ASSERT_TRUE(w.isCoralSolid(tx, ty));
            TEST_ASSERT_TRUE(w.isCellSolid(tx, ty));
        }
    }
    TEST_ASSERT_FALSE(w.isCoralSolid(16, 10));
    TEST_ASSERT_FALSE(w.isCoralSolid(20, 10));
    TEST_ASSERT_FALSE(w.isCoralSolid(18, 8));
    TEST_ASSERT_FALSE(w.isCoralSolid(18, 11));
    TEST_ASSERT_FALSE(w.isCellSolid(16, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(20, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(18, 11));
}

void test_cheep_red_leaps_from_below_screen(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    auto place = [&](EnemyType type, int tx, int ty) -> Enemy& {
        Enemy& e = w.enemies[w.enemyCount++];
        e = Enemy{};
        e.type = type;
        e.state = EnemyState::Inactive;
        e.spawnX = static_cast<uint8_t>(tx);
        e.spawnFeetRow = static_cast<uint8_t>(ty);
        e.spawnRoom = w.room;
        e.spawnGroup = 0;
        e.spawned = false;
        e.dir = -1;
        e.w = 14;
        e.h = 14;
        e.x = static_cast<float>(tx) * 16.0f + 1.0f;
        e.y = static_cast<float>(ty) * 16.0f - 14.0f;
        e.baseY = e.y;
        return e;
    };
    place(EnemyType::CheepRed, 8, 0);
    place(EnemyType::CheepRed, 9, 0);
    place(EnemyType::CheepRed, 10, 0);
    place(EnemyType::CheepRed, 11, 0);

    // First tick: the first three entries spawn below the screen (y = $F8)
    // with vertical speed -5 px/tick; the fourth waits (max 3 in the air).
    w.debugStep(InputState{});
    for (int i = 0; i < 3; ++i) {
        Enemy& e = w.enemies[i];
        TEST_ASSERT_TRUE(e.spawned);
        TEST_ASSERT_TRUE(e.state == EnemyState::Walk);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kCheepLeapSpawnY, e.y);
        TEST_ASSERT_FLOAT_WITHIN(0.001f, -World::kCheepLeapSpeedUp, e.vy);
        const bool fromRight = ((e.spawnX & 1) == 0);
        const float off = World::kCheepLeapOffsets[(e.spawnX >> 1) % 3];
        TEST_ASSERT_FLOAT_WITHIN(0.01f,
            w.player.x + (fromRight ? off : -off), e.x);
        TEST_ASSERT_EQUAL_INT(fromRight ? -1 : 1, static_cast<int>(e.dir));
        TEST_ASSERT_FLOAT_WITHIN(0.001f,
            static_cast<float>(e.dir) * World::kCheepLeapSpeedX, e.vx);
    }
    TEST_ASSERT_FALSE(w.enemies[3].spawned);

    // Arc: gravity 0x0D/256 per tick (SMB1 MoveFlyingCheepCheep).
    Enemy& e0 = w.enemies[0];
    const float y1 = e0.y;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.001f,
        -World::kCheepLeapSpeedUp + World::kCheepLeapGravity, e0.vy);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        y1 - World::kCheepLeapSpeedUp + World::kCheepLeapGravity, e0.y);

    // Max fall speed 5 px/tick.
    e0.vy = 10.0f;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.001f, World::kCheepLeapMaxFall, e0.vy);

    // Falling off the bottom of the screen despawns the fish and frees the
    // slot: the deferred fourth entry leaps on the same tick.
    e0.y = 259.0f;
    e0.vy = World::kCheepLeapMaxFall;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(e0.state == EnemyState::Dead);
    TEST_ASSERT_TRUE(w.enemies[3].spawned);
    TEST_ASSERT_TRUE(w.enemies[3].state == EnemyState::Walk);

    // Stomping a leaping fish on dry land defeats it; a Cheep-cheep awards
    // its 200-point table value (not the Goomba stomp chain).
    Enemy& victim = w.enemies[1];
    victim.x = 100.0f;
    victim.y = 150.0f;
    victim.vx = 0.0f;
    victim.vy = 0.0f;
    w.player.x = victim.x;
    w.player.y = victim.y - static_cast<float>(w.player.height) + 8.0f;
    w.player.vy = 1.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(victim.state == EnemyState::Squashed);
    TEST_ASSERT_EQUAL_UINT32(200, w.score);
    TEST_ASSERT_EQUAL_INT(1, popupsWithValue(w, 200));
    TEST_ASSERT_EQUAL_UINT8(0, w.stompChain);
}

void test_cheep_swimmers_and_blooper(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugSetUnderwater(true);
    auto place = [&](EnemyType type, int tx, int ty) -> Enemy& {
        Enemy& e = w.enemies[w.enemyCount++];
        e = Enemy{};
        e.type = type;
        e.state = EnemyState::Inactive;
        e.spawnX = static_cast<uint8_t>(tx);
        e.spawnFeetRow = static_cast<uint8_t>(ty);
        e.spawnRoom = w.room;
        e.spawnGroup = 0;
        e.spawned = false;
        e.dir = -1;
        e.w = 14;
        e.h = 14;
        e.x = static_cast<float>(tx) * 16.0f + 1.0f;
        e.y = static_cast<float>(ty) * 16.0f - 14.0f;
        e.baseY = e.y;
        return e;
    };
    Enemy& gray = place(EnemyType::CheepGray, 10, 8);
    Enemy& red = place(EnemyType::CheepRed, 17, 6);
    Enemy& blooper = place(EnemyType::Blooper, 12, 8);

    // Spawn tick: underwater the red Cheep-cheep swims instead of leaping.
    // Gray swims left at 0x40/256, red at 0x80/256 (SMB1 SwimCCXMoveData),
    // both starting upward in the 0x20/256 vertical wave.
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(gray.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(red.state == EnemyState::Walk);
    TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(red.dir));
    TEST_ASSERT_FLOAT_WITHIN(0.001f,
        10.0f * 16.0f + 1.0f - World::kCheepSwimSlow, gray.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f,
        17.0f * 16.0f + 1.0f - World::kCheepSwimFast, red.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        8.0f * 16.0f - 14.0f - World::kCheepWaveSpeed, gray.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        6.0f * 16.0f - 14.0f - World::kCheepWaveSpeed, red.y);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -World::kCheepWaveSpeed, gray.vy);

    // Vertical wave: +-15 px around the spawn row at 0.125 px/tick.
    const float baseY = 8.0f * 16.0f - 14.0f;
    float minY = gray.y, maxY = gray.y;
    for (int i = 0; i < 620; ++i) {
        w.debugStep(InputState{});
        if (gray.y < minY) minY = gray.y;
        if (gray.y > maxY) maxY = gray.y;
    }
    TEST_ASSERT_FLOAT_WITHIN(0.02f, baseY - World::kCheepWaveRange, minY);
    TEST_ASSERT_FLOAT_WITHIN(0.02f, baseY + World::kCheepWaveRange, maxY);

    // Blooper (SMB1 MoveBloober / ProcSwimmingB): speed ramps 0 -> 1 -> 2
    // every 8 ticks while rising toward the hero's side, then back to 0;
    // at 0 it floats down 0.5 px/tick until 16 px above the hero.
    World b;
    b.newGame();
    b.enemyCount = 1;
    b.debugSetUnderwater(true);
    Enemy& bl = b.enemies[0];
    bl = Enemy{};
    bl.type = EnemyType::Blooper;
    bl.state = EnemyState::Inactive;
    bl.spawnX = 12;
    bl.spawnFeetRow = 8;
    bl.spawnRoom = b.room;
    bl.spawned = false;
    bl.dir = -1;
    bl.w = 14;
    bl.h = 14;
    bl.x = 12.0f * 16.0f + 1.0f;
    bl.y = 8.0f * 16.0f - 14.0f;
    bl.baseY = bl.y;
    b.debugStep(InputState{});   // spawn (hero left of it: dir -1)
    TEST_ASSERT_TRUE(bl.state == EnemyState::Walk);
    TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(bl.dir));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, bl.vy);
    const float startY = bl.y;
    stepN(b, 7);                 // animTicks reaches 8: speed 1
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, bl.vy);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startY - 1.0f, bl.y);
    stepN(b, 8);                 // animTicks 16: speed 2, slowing flag set
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.0f, bl.vy);
    TEST_ASSERT_TRUE((bl.swimState & 0x01) != 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startY - 10.0f, bl.y);
    stepN(b, 8);                 // animTicks 24: back to speed 1
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, bl.vy);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startY - 25.0f, bl.y);
    stepN(b, 8);                 // animTicks 32: 0 -> float down (2 ticks)
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, bl.vy);
    TEST_ASSERT_EQUAL_UINT8(0x02, bl.swimState);
    TEST_ASSERT_EQUAL_UINT8(2, bl.floatTimer);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startY - 32.0f, bl.y);
    stepN(b, 20);                // floating down 0.5 px/tick average
    TEST_ASSERT_TRUE((bl.swimState & 0x02) != 0);
    TEST_ASSERT_TRUE(bl.y > startY - 30.0f && bl.y < startY - 26.0f);
    int guard = 0;
    while ((bl.swimState & 0x02) != 0 && guard++ < 600) b.debugStep(InputState{});
    TEST_ASSERT_TRUE(guard < 600);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, b.player.y - 16.0f, bl.y);

    // Steering turns toward the hero's side every 64 ticks.
    b.player.x = 220.0f;
    guard = 0;
    while (bl.dir < 0 && guard++ < 70) b.debugStep(InputState{});
    TEST_ASSERT_TRUE(bl.dir > 0);
    TEST_ASSERT_TRUE(guard <= World::kBlooperSteerTicks);

    // The swim never carries the blooper above the top row ($20).
    bl.x = 200.0f;
    bl.y = 40.0f;
    bl.vy = 2.0f;
    bl.swimState = 0;
    bl.animTicks = 6;
    bl.dir = -1;
    float highest = 40.0f;
    for (int i = 0; i < 12; ++i) {
        b.debugStep(InputState{});
        if (bl.y < highest) highest = bl.y;
    }
    TEST_ASSERT_TRUE(highest >= World::kBlooperTopY - 0.001f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kBlooperTopY, bl.y);
}

void test_buzzy_beetle_shell_and_fire_immunity(void) {
    auto placeBuzzy = [](World& w) -> Enemy& {
        w.enemyCount = 1;
        Enemy& b = w.enemies[0];
        b = Enemy{};
        b.spawned = true;
        b.type = EnemyType::Buzzy;
        b.state = EnemyState::Walk;
        b.w = 14;
        b.h = 14;
        b.x = 100.0f;
        b.y = 13.0f * 16.0f - 14.0f;
        b.dir = -1;
        b.vy = 0.0f;
        return b;
    };

    // Stomping a Buzzy Beetle turns it into a shell (like a Koopa), not a
    // squashed Goomba.
    World w;
    w.newGame();
    Enemy& b = placeBuzzy(w);
    w.player.x = b.x;
    w.player.y = b.y - static_cast<float>(w.player.height) + 8.0f;
    w.player.vy = 1.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(b.state == EnemyState::ShellIdle);
    TEST_ASSERT_EQUAL_INT(14, b.h);
    TEST_ASSERT_EQUAL_UINT32(100, w.score);
    TEST_ASSERT_TRUE(w.player.vy < 0.0f);

    // Touching the idle shell from the side kicks it like a Koopa shell.
    w.player.x = b.x - 8.0f;
    w.player.y = b.y + 2.0f;
    w.player.vy = 0.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(b.state == EnemyState::ShellMoving);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.0f, b.vx);

    // Stomping the moving shell stops it again.
    w.player.x = b.x;
    w.player.y = b.y - static_cast<float>(w.player.height) + 8.0f;
    w.player.vy = 1.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(b.state == EnemyState::ShellIdle);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, b.vx);

    // Fireballs are spent on a Buzzy Beetle without killing it (SMB1
    // HandleEnemyFBallCol); the same fireball kills a Goomba.
    World fw;
    fw.newGame();
    Enemy& fb = placeBuzzy(fw);
    fw.fireballs[0] = Fireball{};
    fw.fireballs[0].active = true;
    fw.fireballs[0].w = 8;
    fw.fireballs[0].h = 8;
    fw.fireballs[0].x = fb.x + 2.0f;
    fw.fireballs[0].y = fb.y + 2.0f;
    fw.fireballs[0].vx = 2.0f;
    fw.fireballs[0].vy = 0.0f;
    fw.debugStep(InputState{});
    TEST_ASSERT_FALSE(fw.fireballs[0].active);
    TEST_ASSERT_TRUE(fb.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(hasSfx(fw, Sfx::Bump));

    World gw;
    gw.newGame();
    gw.enemyCount = 1;
    Enemy& g = gw.enemies[0];
    g = Enemy{};
    g.spawned = true;
    g.type = EnemyType::Goomba;
    g.state = EnemyState::Walk;
    g.w = 14;
    g.h = 14;
    g.x = 100.0f;
    g.y = 13.0f * 16.0f - 14.0f;
    g.dir = -1;
    g.vy = 0.0f;
    gw.fireballs[0] = Fireball{};
    gw.fireballs[0].active = true;
    gw.fireballs[0].w = 8;
    gw.fireballs[0].h = 8;
    gw.fireballs[0].x = g.x + 2.0f;
    gw.fireballs[0].y = g.y + 2.0f;
    gw.fireballs[0].vx = 2.0f;
    gw.fireballs[0].vy = 0.0f;
    gw.debugStep(InputState{});
    TEST_ASSERT_FALSE(gw.fireballs[0].active);
    TEST_ASSERT_TRUE(g.state == EnemyState::Dead);
}

void test_hard_mode_goombas_speed_and_narrow_lifts(void) {
    auto addRed = [](World& ww, int tx) {
        Enemy& e = ww.enemies[ww.enemyCount++];
        e = Enemy{};
        e.type = EnemyType::CheepRed;
        e.state = EnemyState::Inactive;
        e.spawnX = static_cast<uint8_t>(tx);
        e.spawnFeetRow = 0;
        e.spawnRoom = ww.room;
        e.spawned = false;
        e.dir = -1;
        e.w = 14;
        e.h = 14;
        e.x = static_cast<float>(tx) * 16.0f + 1.0f;
        e.y = 0.0f;
        e.baseY = 0.0f;
    };

    // Hard Mode: every Goomba entry (singles and groups) loads as a Buzzy
    // Beetle; the green Koopa stays a Koopa.
    World w;
    w.debugSetHardMode(true);
    w.newGame();
    TEST_ASSERT_TRUE(w.hardMode());
    int buzzies = 0, goombas = 0, koopas = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        if (e.type == EnemyType::Buzzy) ++buzzies;
        if (e.type == EnemyType::Goomba) ++goombas;
        if (e.type == EnemyType::Koopa) ++koopas;
    }
    TEST_ASSERT_EQUAL_INT(16, buzzies);
    TEST_ASSERT_EQUAL_INT(0, goombas);
    TEST_ASSERT_EQUAL_INT(1, koopas);

    // Hard Mode walk speed: SMB1 NormalXSpdData $F4 = 0.75 px/tick.
    w.player.x = 300.0f;                 // camera 202 -> col 22 spawns
    w.debugStep(InputState{});
    w.debugStep(InputState{});
    Enemy& b = w.enemies[0];
    TEST_ASSERT_TRUE(b.spawned);
    TEST_ASSERT_TRUE(b.type == EnemyType::Buzzy);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        22.0f * 16.0f + 1.0f - World::kHardModeEnemySpeed, b.x);

    // Normal mode keeps the Goomba and the 0.5 px/tick walk speed.
    World cw;
    cw.newGame();
    cw.player.x = 300.0f;
    cw.debugStep(InputState{});
    cw.debugStep(InputState{});
    Enemy& cg = cw.enemies[0];
    TEST_ASSERT_TRUE(cg.type == EnemyType::Goomba);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 22.0f * 16.0f + 1.0f - 0.5f, cg.x);

    // Hard Mode lifts: 1-2 room 1 has four 4-tile (64 px) platforms; in Hard
    // Mode they load narrowed to 32 px from the same left edge (SMB1 bound
    // box $20, 4 sprites instead of 6).
    World nw;
    nw.newGame();
    nw.debugStartInRoom(LevelId::World12, 1);
    TEST_ASSERT_EQUAL_INT(4, nw.platformCount);
    TEST_ASSERT_EQUAL_INT(64, nw.platforms[0].w);
    World hw;
    hw.debugSetHardMode(true);
    hw.newGame();
    hw.debugStartInRoom(LevelId::World12, 1);
    TEST_ASSERT_EQUAL_INT(4, hw.platformCount);
    TEST_ASSERT_EQUAL_INT(World::kHardModeLiftWidth, hw.platforms[0].w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 139.0f * 16.0f, hw.platforms[0].x);
    TEST_ASSERT_EQUAL_INT(World::kHardModeLiftWidth, hw.platforms[2].w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 154.0f * 16.0f, hw.platforms[2].x);

    // Hard Mode flying Cheep-cheep cap is 4 (SecondaryHardMode) instead of 3.
    World fw;
    fw.debugSetHardMode(true);
    fw.newGame();
    fw.enemyCount = 0;
    addRed(fw, 8);
    addRed(fw, 9);
    addRed(fw, 10);
    addRed(fw, 11);
    addRed(fw, 12);
    fw.debugStep(InputState{});
    int airborne = 0;
    for (int i = 0; i < fw.enemyCount; ++i) {
        if (fw.enemies[i].state == EnemyState::Walk) ++airborne;
    }
    TEST_ASSERT_EQUAL_INT(4, airborne);
    TEST_ASSERT_FALSE(fw.enemies[4].spawned);

    // Hard Mode Blooper steering cadence is 16 ticks instead of 64.
    World bw;
    bw.debugSetHardMode(true);
    bw.newGame();
    bw.enemyCount = 1;
    Enemy& bl = bw.enemies[0];
    bl = Enemy{};
    bl.type = EnemyType::Blooper;
    bl.state = EnemyState::Inactive;
    bl.spawnX = 12;
    bl.spawnFeetRow = 8;
    bl.spawnRoom = bw.room;
    bl.spawned = false;
    bl.dir = -1;
    bl.w = 14;
    bl.h = 14;
    bl.x = 12.0f * 16.0f + 1.0f;
    bl.y = 8.0f * 16.0f - 14.0f;
    bl.baseY = bl.y;
    bw.debugStep(InputState{});           // spawns with the hero on its left
    TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(bl.dir));
    bw.player.x = 300.0f;                 // hero now on the right
    int guard = 0;
    while (bl.dir < 0 && guard++ < 30) bw.debugStep(InputState{});
    TEST_ASSERT_TRUE(bl.dir > 0);
    TEST_ASSERT_TRUE(guard <= World::kBlooperSteerTicksHard);
}

static Enemy& addHammerBroSpawn(World& w, int col, int feetRow = 13) {
    Enemy& e = w.enemies[w.enemyCount++];
    e = Enemy{};
    e.type = EnemyType::HammerBro;
    e.state = EnemyState::Inactive;
    e.spawnX = static_cast<uint8_t>(col);
    e.spawnFeetRow = static_cast<uint8_t>(feetRow);
    e.spawnRoom = w.room;
    e.spawned = false;
    e.dir = -1;
    e.w = 14;
    e.h = 24;
    e.x = static_cast<float>(col) * 16.0f + 1.0f;
    e.y = static_cast<float>(feetRow) * 16.0f - 24.0f;
    e.baseY = e.y;
    return e;
}

static Enemy& addStandingHammerBro(World& w, float x, float feetY) {
    Enemy& e = w.enemies[w.enemyCount++];
    e = Enemy{};
    e.type = EnemyType::HammerBro;
    e.state = EnemyState::Walk;
    e.spawned = true;
    e.spawnX = static_cast<uint8_t>(x / 16.0f);
    e.spawnFeetRow = static_cast<uint8_t>(feetY / 16.0f);
    e.w = 14;
    e.h = 24;
    e.x = x;
    e.y = feetY - 24.0f;
    e.baseY = e.y;
    e.dir = -1;
    e.hammerJumpTimer = 0x80;      // stay in the throw branch (no new hop)
    e.hammerThrowTimer = 0x80;     // no hammer this tick
    e.hammerAirTimer = 0;
    e.hammerWalkTimer = World::kHammerBroWalkTicks;
    e.hammerJumping = false;
    return e;
}

void test_hammer_bro_hop_throw_and_hammer_rules(void) {
    // Spawn: hammer jump timer starts at 0 -> first tick hops (lower half of
    // the screen: $FA = -6 px/tick), arms EnemyFrameTimer $20 and the
    // HammerBroJumpTimer ($C0 | deterministic low bits); walking timer $80
    // interval ticks = 128 * 21 = 2688 frames.
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    Enemy& h = addHammerBroSpawn(w, 12);
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(h.spawned);
    TEST_ASSERT_TRUE(h.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(h.hammerJumping);
    TEST_ASSERT_EQUAL_UINT8(World::kHammerBroJumpAirTicks, h.hammerAirTimer);
    TEST_ASSERT_TRUE(h.hammerJumpTimer >= World::kHammerBroJumpTimerBase);
    TEST_ASSERT_EQUAL_UINT16(World::kHammerBroWalkTicks - 1, h.hammerWalkTimer);
    TEST_ASSERT_FLOAT_WITHIN(0.05f,
        -World::kHammerBroJumpHigh + World::kHammerBroGravity, h.vy);
    TEST_ASSERT_TRUE(h.y < 184.0f);

    // Next tick: the jump timer branch sets the throw timer ($30) and readies
    // a hammer held above the head for kHammerHoldTicks (14) frames.
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(World::kHammerBroThrowTicks, h.hammerThrowTimer);
    Hammer& hm = w.hammers[0];
    TEST_ASSERT_TRUE(hm.active);
    TEST_ASSERT_EQUAL_UINT8(World::kHammerHoldTicks, hm.holdTicks);
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(hm.owner));

    // Held for 14 ticks, then launched from the Hammer Bro's facing side:
    // vy -2 ($FE), vx HammerXSpdData -1 ($F0) since the hero is on the left.
    for (int i = 0; i < World::kHammerHoldTicks; ++i) w.debugStep(InputState{});
    TEST_ASSERT_TRUE(hm.active);
    TEST_ASSERT_EQUAL_UINT8(0, hm.holdTicks);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -World::kHammerSpeedX, hm.vx);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -World::kHammerSpeedY, hm.vy);
    const float hx = hm.x;
    const float hy = hm.y;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, hx - World::kHammerSpeedX, hm.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        hy - World::kHammerSpeedY + World::kHammerGravity, hm.y);

    // The hop lands back on the 1-1 ground (gravity $3D/256, max fall 3, no
    // landing while the $20 air window is still counting).
    int ticks = 0;
    while (h.hammerJumping && ticks++ < 100) w.debugStep(InputState{});
    TEST_ASSERT_FALSE(h.hammerJumping);
    TEST_ASSERT_TRUE(ticks < 100);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 184.0f, h.y);

    // MoveHammerBroXDir: before the walk timer expires the Hammer Bro only
    // shimmies +-0.25 px/tick; once it expires and the hero is on its left it
    // charges left at $F8 = -0.5 px/tick; with the hero on its right it faces
    // right with the shimmy speed again.
    World cw;
    cw.newGame();
    cw.enemyCount = 0;
    cw.teleportPlayerFeet(34.0f, 13.0f * 16.0f);
    Enemy& c = addStandingHammerBro(cw, 193.0f, 13.0f * 16.0f);
    cw.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(c.dir));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, World::kHammerBroShimmySpeed,
                             std::fabs(c.vx));
    c.hammerWalkTimer = 0;
    cw.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -World::kHammerBroChargeSpeed, c.vx);
    const float cx = c.x;
    cw.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, cx - World::kHammerBroChargeSpeed, c.x);
    cw.player.x = 400.0f;
    cw.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, static_cast<int>(c.dir));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, World::kHammerBroShimmySpeed,
                             std::fabs(c.vx));

    // PlayerHammerCollision: a hammer hurts the hero and bounces off;
    // Starman takes no damage and still bounces it.
    World hw;
    hw.newGame();
    hw.enemyCount = 0;
    hw.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    hw.player.onGround = true;
    Hammer& hb = hw.hammers[0];
    hb = Hammer{};
    hb.active = true;
    hb.x = hw.player.x + 6.0f;
    hb.y = hw.player.y + 7.0f;
    hb.vx = 1.0f;
    hw.debugStep(InputState{});
    TEST_ASSERT_TRUE(hw.phase == Phase::Dying);

    World hs;
    hs.newGame();
    hs.enemyCount = 0;
    hs.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    hs.player.onGround = true;
    hs.player.starTicks = 10;
    Hammer& hsb = hs.hammers[0];
    hsb = Hammer{};
    hsb.active = true;
    hsb.x = hs.player.x + 6.0f;
    hsb.y = hs.player.y + 7.0f;
    hsb.vx = 1.0f;
    hs.debugStep(InputState{});
    TEST_ASSERT_TRUE(hs.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -1.0f, hsb.vx);
}

void test_hammer_bro_pair_stomp_and_hard_mode(void) {
    // Hard Mode: throw timer $1C (28 ticks), walking timer $50 interval ticks
    // (1680 frames); a pair on adjacent columns loads together and hops with
    // different jump timers (deterministic per spawn column).
    World hw;
    hw.debugSetHardMode(true);
    hw.newGame();
    hw.enemyCount = 0;
    hw.teleportPlayerFeet(34.0f, 13.0f * 16.0f);
    hw.player.onGround = true;
    Enemy& a = addHammerBroSpawn(hw, 11);
    Enemy& b = addHammerBroSpawn(hw, 12);
    hw.debugStep(InputState{});
    TEST_ASSERT_TRUE(a.spawned && b.spawned);
    TEST_ASSERT_EQUAL_UINT16(World::kHammerBroWalkTicksHard - 1,
                             a.hammerWalkTimer);
    TEST_ASSERT_EQUAL_UINT16(World::kHammerBroWalkTicksHard - 1,
                             b.hammerWalkTimer);
    TEST_ASSERT_TRUE(a.hammerJumping && b.hammerJumping);
    TEST_ASSERT_TRUE(a.hammerJumpTimer != b.hammerJumpTimer);
    hw.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(World::kHammerBroThrowTicksHard, a.hammerThrowTimer);
    TEST_ASSERT_EQUAL_UINT8(World::kHammerBroThrowTicksHard, b.hammerThrowTimer);
    int held = 0;
    for (const auto& hm : hw.hammers) {
        if (hm.active && hm.holdTicks > 0) ++held;
    }
    TEST_ASSERT_EQUAL_INT(2, held);

    // HammerBroJumpCode: in an upper-screen position (y < $70 = 112) the hop
    // is the short $FD = -3 px/tick one; SecondaryHardMode can extend the
    // landing lock to $37 (spawn col 12 + row 8 gives the matching LFSR
    // stand-in bit), while normal mode always uses $20.
    World jw;
    jw.debugSetHardMode(true);
    jw.newGame();
    jw.enemyCount = 0;
    jw.teleportPlayerFeet(34.0f, 13.0f * 16.0f);
    Enemy& j = addHammerBroSpawn(jw, 12, 8);
    jw.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.05f,
        -World::kHammerBroJumpLow + World::kHammerBroGravity, j.vy);
    TEST_ASSERT_EQUAL_UINT8(World::kHammerBroJumpAirTicksHard, j.hammerAirTimer);

    World nw;
    nw.newGame();
    nw.enemyCount = 0;
    nw.teleportPlayerFeet(34.0f, 13.0f * 16.0f);
    Enemy& nj = addHammerBroSpawn(nw, 12, 8);
    nw.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(World::kHammerBroJumpAirTicks, nj.hammerAirTimer);

    // Stomping a Hammer Bro defeats it (Squashed = SMB1 d5): it awards points,
    // bounces the hero and tumbles down off the screen.
    World sw;
    sw.newGame();
    sw.enemyCount = 0;
    sw.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    Enemy& sb = addStandingHammerBro(sw, 100.0f, 13.0f * 16.0f);
    sw.player.x = sb.x;
    sw.player.y = sb.y - static_cast<float>(sw.player.height) + 8.0f;
    sw.player.vy = 1.0f;
    sw.player.onGround = false;
    sw.debugStep(InputState{});
    TEST_ASSERT_TRUE(sb.state == EnemyState::Squashed);
    TEST_ASSERT_EQUAL_UINT32(1000, sw.score);
    TEST_ASSERT_EQUAL_INT(1, popupsWithValue(sw, 1000));
    TEST_ASSERT_EQUAL_UINT8(0, sw.stompChain);
    TEST_ASSERT_TRUE(sw.player.vy < 0.0f);
    const float fallY = sb.y;
    sw.debugStep(InputState{});
    TEST_ASSERT_TRUE(sb.y > fallY);
    int ticks = 0;
    while (sb.state == EnemyState::Squashed && ticks++ < 120) {
        sw.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(sb.state == EnemyState::Dead);

    // A fireball kills a Hammer Bro (unlike the fireproof Buzzy Beetle).
    World fw;
    fw.newGame();
    fw.enemyCount = 0;
    fw.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    Enemy& fb = addStandingHammerBro(fw, 100.0f, 13.0f * 16.0f);
    fw.fireballs[0] = Fireball{};
    fw.fireballs[0].active = true;
    fw.fireballs[0].w = 8;
    fw.fireballs[0].h = 8;
    fw.fireballs[0].x = fb.x + 2.0f;
    fw.fireballs[0].y = fb.y + 2.0f;
    fw.fireballs[0].vx = 2.0f;
    fw.fireballs[0].vy = 0.0f;
    fw.debugStep(InputState{});
    TEST_ASSERT_FALSE(fw.fireballs[0].active);
    TEST_ASSERT_TRUE(fb.state == EnemyState::Dead);
}

static Enemy& addLakituSpawn(World& w, int col) {
    Enemy& e = w.enemies[w.enemyCount++];
    e = Enemy{};
    e.type = EnemyType::Lakitu;
    e.state = EnemyState::Inactive;
    e.spawned = false;
    e.spawnX = static_cast<uint8_t>(col);
    e.spawnFeetRow = 4;
    e.spawnRoom = w.room;
    e.w = 14;
    e.h = 24;
    return e;
}

static Enemy& addSpinyAt(World& w, float x, float topY, bool egg = false) {
    Enemy& e = w.enemies[w.enemyCount++];
    e = Enemy{};
    e.type = EnemyType::Spiny;
    e.state = EnemyState::Walk;
    e.spawned = true;
    e.spinyEgg = egg;
    e.w = 14;
    e.h = 14;
    e.baseY = topY;
    e.x = x;
    e.y = topY;
    e.dir = -1;
    return e;
}

void test_lakitu_follows_drops_eggs_and_respawns(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    Enemy& l = addLakituSpawn(w, 5);
    w.debugStep(InputState{});
    // Spawns 32 px past the right screen edge at Y = $20 (PutAtRightExtent).
    TEST_ASSERT_TRUE(l.spawned);
    TEST_ASSERT_TRUE(l.state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 240.0f + 32.0f, l.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kLakituTopY, l.y);
    TEST_ASSERT_EQUAL_UINT8(World::kLakituEggTicks, l.lakituEggTimer);

    // Idle hero: slow adjuster $15; far away the cloud drifts at
    // ($15 - 16) / 16 px/tick toward the hero (left).
    const float x0 = l.x;
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(l.lakituDir));
    TEST_ASSERT_FLOAT_WITHIN(0.001f,
        -(World::kLakituAdjSlow - 16) / 16.0f, l.vx);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, x0 + l.vx, l.x);
    TEST_ASSERT_TRUE(l.vx < 0.0f);

    // Walking hero: adjuster $30; far away the speed is ($30 - 16)/16 = 2.0.
    InputState right;
    right.right = true;
    for (int i = 0; i < 40; ++i) w.debugStep(right);
    TEST_ASSERT_TRUE(w.player.vx > 1.0f && w.player.vx <= 1.5f);
    TEST_ASSERT_FLOAT_WITHIN(0.05f,
        (World::kLakituAdjWalk - 16) / 16.0f, std::fabs(l.vx));

    // CreateSpiny skips the egg while the hero is above Y = $2C.
    w.player.y = 20.0f;
    w.player.vy = 0.0f;
    l.lakituEggTimer = 1;
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, w.enemyCount);
    TEST_ASSERT_EQUAL_UINT8(World::kLakituEggTicks, l.lakituEggTimer);
    w.player.y = 13.0f * 16.0f - static_cast<float>(w.player.height);
    w.player.vy = 0.0f;
    w.player.onGround = true;

    // Egg drop: a Spiny egg appears at the cloud, 8 px above it, launched up
    // at $FD with horizontal speed toward the hero; the timer reloads to $80.
    // The new slot is processed in the same stepEnemies pass (gravity and the
    // first move apply on this tick too).
    const float lxBefore = l.x;
    const float lyBefore = l.y;
    l.lakituEggTimer = 1;
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(2, w.enemyCount);
    TEST_ASSERT_EQUAL_UINT8(World::kLakituEggTicks, l.lakituEggTimer);
    Enemy& egg = w.enemies[1];
    TEST_ASSERT_TRUE(egg.type == EnemyType::Spiny);
    TEST_ASSERT_TRUE(egg.spinyEgg);
    TEST_ASSERT_TRUE(egg.state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.05f,
        -World::kSpinyEggSpeedUp + World::kSpinyEggGravity, egg.vy);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, lxBefore + egg.vx, egg.x);
    TEST_ASSERT_FLOAT_WITHIN(0.06f, lyBefore - 8.0f + egg.vy, egg.y);
    TEST_ASSERT_TRUE(egg.vx < 0.0f);  // hero on the left

    // Move the hero to a safe spot to the right so the falling egg/Spiny does
    // not interrupt the defeat/respawn and flagpole checks below.
    w.player.x = 560.0f;
    w.player.y = 13.0f * 16.0f - static_cast<float>(w.player.height);
    w.player.vx = 0.0f;
    w.player.vy = 0.0f;
    w.player.onGround = true;

    // Defeated Lakitu tumbles down, stays Inactive through the respawn
    // countdown, then reappears at the right extent with a fresh egg timer.
    l.state = EnemyState::Squashed;
    l.vx = 0.0f;
    l.vy = 0.0f;
    l.x = 600.0f;  // on screen near the hero (offscreen enemies are erased)
    l.y = 40.0f;
    int guard = 0;
    while (l.state == EnemyState::Squashed && guard++ < 200) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(l.state == EnemyState::Inactive);
    TEST_ASSERT_TRUE(l.lakituRespawnTimer > 0);
    guard = 0;
    while (l.state == EnemyState::Inactive && guard++ < 300) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(l.state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        w.cameraX + 240.0f + World::kLakituEdgeOffset, l.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kLakituTopY, l.y);
    TEST_ASSERT_EQUAL_UINT8(World::kLakituEggTicks, l.lakituEggTimer);

    // Flagpole: once the hero grabs the pole the Playing tick stops, so the
    // Lakitu stops moving and stops counting down its egg timer.
    World fw;
    fw.newGame();
    fw.enemyCount = 0;
    fw.teleportPlayerFeet(34.0f, 13.0f * 16.0f);
    Enemy& fl = addLakituSpawn(fw, 5);
    fw.debugStep(InputState{});
    fw.player.x = 3164.0f;
    fw.player.y = 150.0f;
    fw.player.onGround = false;
    fw.debugStep(InputState{});
    TEST_ASSERT_TRUE(fw.phase == Phase::FlagSlide);
    const float lx = fl.x;
    const uint8_t le = fl.lakituEggTimer;
    for (int i = 0; i < 20; ++i) fw.debugStep(InputState{});
    TEST_ASSERT_TRUE(fw.phase == Phase::FlagSlide);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, lx, fl.x);
    TEST_ASSERT_EQUAL_UINT8(le, fl.lakituEggTimer);
}

void test_spiny_egg_hatches_and_spiny_rules(void) {
    // Egg -> Spiny: the egg arcs up and falls with gravity $20/256, max fall
    // 3, then hatches on the 1-1 floor and walks toward the hero at 0.5.
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    Enemy& l = addLakituSpawn(w, 5);
    w.debugStep(InputState{});
    l.lakituEggTimer = 1;
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(2, w.enemyCount);
    Enemy& egg = w.enemies[1];
    TEST_ASSERT_TRUE(egg.spinyEgg);
    const float startY = egg.y;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(egg.y < startY);  // rising at $FD
    int guard = 0;
    while (egg.spinyEgg && guard++ < 300) w.debugStep(InputState{});
    TEST_ASSERT_FALSE(egg.spinyEgg);
    TEST_ASSERT_TRUE(egg.type == EnemyType::Spiny);
    TEST_ASSERT_TRUE(egg.state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f - 14.0f, egg.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kSpinySpeed, std::fabs(egg.vx));
    TEST_ASSERT_TRUE(egg.vx < 0.0f);  // hero on the left

    // Stomping a Spiny hurts the hero: the Spiny survives in Walk.
    World sw;
    sw.newGame();
    sw.enemyCount = 0;
    sw.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    Enemy& s = addSpinyAt(sw, 100.0f, 13.0f * 16.0f - 14.0f);
    sw.player.x = s.x;
    sw.player.y = s.y - static_cast<float>(sw.player.height) + 8.0f;
    sw.player.vy = 1.0f;
    sw.player.onGround = false;
    sw.debugStep(InputState{});
    TEST_ASSERT_TRUE(sw.phase == Phase::Dying);
    TEST_ASSERT_TRUE(s.state == EnemyState::Walk);

    // Fireballs kill a Spiny.
    World fw;
    fw.newGame();
    fw.enemyCount = 0;
    fw.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    Enemy& fs = addSpinyAt(fw, 100.0f, 13.0f * 16.0f - 14.0f);
    fw.fireballs[0] = Fireball{};
    fw.fireballs[0].active = true;
    fw.fireballs[0].w = 8;
    fw.fireballs[0].h = 8;
    fw.fireballs[0].x = fs.x + 2.0f;
    fw.fireballs[0].y = fs.y + 2.0f;
    fw.fireballs[0].vx = 2.0f;
    fw.fireballs[0].vy = 0.0f;
    fw.debugStep(InputState{});
    TEST_ASSERT_FALSE(fw.fireballs[0].active);
    TEST_ASSERT_TRUE(fs.state == EnemyState::Dead);

    // A bumped block kills a Goomba standing on it but not a Spiny (the 1-1
    // power-up block at col 21, row 9 has its top at y = 144).
    World bw;
    bw.newGame();
    bw.enemyCount = 0;
    bw.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    Enemy& bs = addSpinyAt(bw, 337.0f, 9.0f * 16.0f - 14.0f);
    Enemy& bg = bw.enemies[bw.enemyCount++];
    bg = Enemy{};
    bg.type = EnemyType::Goomba;
    bg.state = EnemyState::Walk;
    bg.spawned = true;
    bg.w = 14;
    bg.h = 14;
    bg.x = 339.0f;
    bg.y = 9.0f * 16.0f - 14.0f;
    bg.dir = -1;
    bw.bumpBlockAt(21, 9);
    TEST_ASSERT_TRUE(bs.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(bg.state == EnemyState::Dead);
}

static Cannon& addCannonAt(World& w, int tx, int ty, int heightTiles = 1) {
    Cannon& c = w.cannons[w.cannonCount++];
    c = Cannon{};
    c.tx = static_cast<uint8_t>(tx);
    c.ty = static_cast<uint8_t>(ty);
    c.heightTiles = static_cast<uint8_t>(heightTiles);
    c.timer = 0;
    return c;
}

static Enemy& addBulletBillAt(World& w, float x, float y, int dir) {
    Enemy& e = w.enemies[w.enemyCount++];
    e = Enemy{};
    e.type = EnemyType::BulletBill;
    e.state = EnemyState::Walk;
    e.spawned = true;
    e.w = World::kBulletBillW;
    e.h = World::kBulletBillH;
    e.x = x;
    e.y = y;
    e.baseY = y;
    e.dir = static_cast<int8_t>(dir);
    e.vx = static_cast<float>(dir) * World::kBulletBillSpeed;
    return e;
}

void test_cannon_fires_bullet_bill_and_breaks_off_near_hero(void) {
    // 1-1 start: the hero stands at col 2 (x = 34); a one-tile Turtle
    // Cannon at col 14 (x = 224) fires on its first tick when the hero is
    // far away.
    World w;
    w.newGame();
    w.enemyCount = 0;
    addCannonAt(w, 14, 12, 1);
    TEST_ASSERT_TRUE(w.isCellSolid(14, 12));   // cannon stack is solid
    TEST_ASSERT_FALSE(w.isCellSolid(14, 11));
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, w.enemyCount);
    Enemy& b = w.enemies[0];
    TEST_ASSERT_TRUE(b.type == EnemyType::BulletBill);
    TEST_ASSERT_TRUE(b.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(b.spawned);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 224.0f, b.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        12.0f * 16.0f + World::kBulletBillBarrelCenterOffset, b.y);
    TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(b.dir));  // hero is to the left
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -World::kBulletBillSpeed, b.vx);
    TEST_ASSERT_EQUAL_UINT8(World::kCannonFireTicks, w.cannons[0].timer);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Firework));

    // Straight horizontal flight at 1.5 px/tick with no gravity; the bill
    // passes over solid terrain (the cannon itself) untouched.
    const float x0 = b.x;
    const float y0 = b.y;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, x0 - 1.5f, b.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, y0, b.y);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, b.vy);
    for (int i = 0; i < 10; ++i) w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, x0 - 11.0f * 1.5f, b.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, y0, b.y);
    TEST_ASSERT_EQUAL_INT(1, w.enemyCount);
    TEST_ASSERT_FALSE(b.dir > 0);

    // The 80-tick cadence launches a second bill while the first keeps its
    // heading; the hero is still far from the first bill at tick 81.
    for (int i = 0; i < 69; ++i) w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(2, w.enemyCount);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 224.0f - 80.0f * 1.5f, w.enemies[0].x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 224.0f, w.enemies[1].x);
    TEST_ASSERT_EQUAL_UINT8(World::kCannonFireTicks, w.cannons[0].timer);

    // Hard Mode doubles the fire rate (SecondaryHardMode mask).
    World hw;
    hw.newGame();
    hw.enemyCount = 0;
    hw.debugSetHardMode(true);
    addCannonAt(hw, 14, 12, 1);
    hw.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, hw.enemyCount);
    TEST_ASSERT_EQUAL_UINT8(World::kCannonFireTicksHard, hw.cannons[0].timer);

    // Hero next to the cannon (within 40 px left .. 39 px right): the bill
    // self-destructs on its first tick, so no bill appears and the timer is
    // still reset.
    World near;
    near.newGame();
    near.enemyCount = 0;
    addCannonAt(near, 3, 12, 1);  // x = 48, hero x = 34 (14 px left)
    near.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(0, near.enemyCount);
    TEST_ASSERT_EQUAL_UINT8(World::kCannonFireTicks, near.cannons[0].timer);
    TEST_ASSERT_FALSE(hasSfx(near, Sfx::Firework));

    // Hero standing on top of the cannon (feet on row 12): same column, no
    // shot; once he moves away far enough the next attempt fires right.
    World top;
    top.newGame();
    top.enemyCount = 0;
    addCannonAt(top, 3, 12, 1);
    top.teleportPlayerFeet(48.0f, 12.0f * 16.0f);
    top.player.onGround = true;
    top.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(0, top.enemyCount);
    top.teleportPlayerFeet(160.0f, 13.0f * 16.0f);
    top.player.onGround = true;
    top.cannons[0].timer = 1;
    top.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, top.enemyCount);
    Enemy& tb = top.enemies[0];
    TEST_ASSERT_EQUAL_INT(1, static_cast<int>(tb.dir));  // hero is to the right
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 48.0f, tb.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kBulletBillSpeed, tb.vx);
    TEST_ASSERT_TRUE(hasSfx(top, Sfx::Firework));
}

void test_bullet_bill_fireball_immunity_stomp_and_despawn(void) {
    // Fireball collision: the fireball is spent with a Bump, the bill lives.
    World fw;
    fw.newGame();
    fw.enemyCount = 0;
    Enemy& fb = addBulletBillAt(fw, 100.0f, 193.0f, -1);
    fw.fireballs[0] = Fireball{};
    fw.fireballs[0].active = true;
    fw.fireballs[0].w = 8;
    fw.fireballs[0].h = 8;
    fw.fireballs[0].x = 99.0f;
    fw.fireballs[0].y = 198.0f;
    fw.fireballs[0].vx = 2.0f;
    fw.fireballs[0].vy = 0.0f;
    fw.debugStep(InputState{});
    TEST_ASSERT_FALSE(fw.fireballs[0].active);
    TEST_ASSERT_TRUE(fb.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(hasSfx(fw, Sfx::Bump));

    // Stomping a Bullet Bill defeats it: it tumbles straight down offscreen
    // (gravity 0x3D/256, max 3) while the hero bounces and survives.
    World sw;
    sw.newGame();
    sw.enemyCount = 0;
    Enemy& sb = addBulletBillAt(sw, 100.0f, 193.0f, -1);
    sw.player.x = 100.0f;
    sw.player.y = 193.0f - static_cast<float>(sw.player.height) + 8.0f;
    sw.player.vy = 1.0f;
    sw.player.onGround = false;
    sw.debugStep(InputState{});
    TEST_ASSERT_TRUE(sb.state == EnemyState::Squashed);
    TEST_ASSERT_TRUE(sw.phase == Phase::Playing);
    TEST_ASSERT_TRUE(sw.player.vy < 0.0f);
    TEST_ASSERT_TRUE(hasSfx(sw, Sfx::Stomp));
    const float deadX = sb.x;
    int guard = 0;
    while (sb.state == EnemyState::Squashed && guard++ < 160) {
        sw.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(sb.state == EnemyState::Dead);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, deadX, sb.x);  // no horizontal motion

    // Starman kills it on contact without harming the hero.
    World stw;
    stw.newGame();
    stw.enemyCount = 0;
    Enemy& stb = addBulletBillAt(stw, 40.0f, 193.0f, -1);
    stw.player.starTicks = 100;
    stw.debugStep(InputState{});
    TEST_ASSERT_TRUE(stb.state == EnemyState::Dead);
    TEST_ASSERT_TRUE(stw.phase == Phase::Playing);

    // Off-screen Bills are erased (SMB1 OffscreenBoundsCheck).
    World ow;
    ow.newGame();
    ow.enemyCount = 0;
    Enemy& ob = addBulletBillAt(ow, 257.0f, 193.0f, 1);
    ow.debugStep(InputState{});
    TEST_ASSERT_TRUE(ob.state == EnemyState::Dead);

    // Once the hero grabs the flagpole the Playing tick stops: cannons do not
    // fire and bullets already in the air freeze.
    World fpw;
    fpw.newGame();
    fpw.enemyCount = 0;
    addCannonAt(fpw, 14, 12, 1);
    fpw.player.x = 3164.0f;
    fpw.player.y = 150.0f;
    fpw.player.onGround = false;
    fpw.debugStep(InputState{});
    TEST_ASSERT_TRUE(fpw.phase == Phase::FlagSlide);
    TEST_ASSERT_EQUAL_INT(1, fpw.enemyCount);
    const uint8_t ft = fpw.cannons[0].timer;
    const float fx = fpw.enemies[0].x;
    for (int i = 0; i < 20; ++i) fpw.debugStep(InputState{});
    TEST_ASSERT_TRUE(fpw.phase == Phase::FlagSlide);
    TEST_ASSERT_EQUAL_INT(1, fpw.enemyCount);
    TEST_ASSERT_EQUAL_UINT8(ft, fpw.cannons[0].timer);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, fx, fpw.enemies[0].x);

    // Water areas do not process cannons at all (SMB1 ProcessCannons).
    World uw;
    uw.newGame();
    uw.enemyCount = 0;
    uw.debugSetUnderwater(true);
    addCannonAt(uw, 14, 12, 1);
    uw.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(0, uw.enemyCount);
    TEST_ASSERT_EQUAL_UINT8(0, uw.cannons[0].timer);
}

static Block& addVineBlockAt(World& w, int tx, int ty) {
    Block& b = w.blocks[w.blockCount++];
    b = Block{};
    b.kind = BlockKind::VineBrick;
    b.state = BlockState::Active;
    b.tx = static_cast<uint8_t>(tx);
    b.ty = static_cast<uint8_t>(ty);
    return b;
}

void test_vine_block_grows_beanstalk_and_climbs_to_coin_heaven(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    Block& vb = addVineBlockAt(w, 10, 11);
    w.bumpBlockAt(10, 11);
    TEST_ASSERT_TRUE(vb.state == BlockState::Used);
    TEST_ASSERT_EQUAL_INT(1, w.vineCount);
    Vine& v = w.vines[0];
    TEST_ASSERT_TRUE(v.active);
    TEST_ASSERT_EQUAL_UINT8(10, v.tx);
    TEST_ASSERT_EQUAL_UINT8(11, v.blockTy);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f, v.baseY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        11.0f * 16.0f + World::kVineAboveTop, v.targetHeight);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, v.height);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::PowerupAppear));

    // VineObjectHandler cadence: 1 px on frames where FrameCounter bit 1 is
    // set, so 8 ticks grow 4 px.
    for (int i = 0; i < 8; ++i) w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f, v.height);

    // A used vine block does not spawn a second vine.
    w.bumpBlockAt(10, 11);
    TEST_ASSERT_TRUE(vb.state == BlockState::Used);
    TEST_ASSERT_EQUAL_INT(1, w.vineCount);

    // Full growth clamps at one tile above the screen top.
    v.height = v.targetHeight;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, v.targetHeight, v.height);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -World::kVineAboveTop, v.topY());

    // Away from the vine pressing Up does not grab anything.
    InputState up;
    up.up = true;
    w.debugStep(up);
    TEST_ASSERT_FALSE(w.player.climbing);

    // Stand on top of the used block centred on the vine and press Up: the
    // hero grabs the stem and climbs 1 px/tick.
    const float centerX = 10.0f * 16.0f + 8.0f -
                          static_cast<float>(w.player.width) * 0.5f;
    w.teleportPlayerFeet(centerX, 11.0f * 16.0f);
    w.player.onGround = true;
    const float startY = w.player.y;
    w.debugStep(up);
    TEST_ASSERT_TRUE(w.player.climbing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, centerX, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startY - World::kClimbSpeed, w.player.y);
    TEST_ASSERT_FALSE(w.player.onGround);
    for (int i = 0; i < 5; ++i) w.debugStep(up);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, centerX, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startY - 6.0f * World::kClimbSpeed, w.player.y);

    // Down climbs back 1 px/tick; A jumps off the vine.
    InputState down;
    down.down = true;
    for (int i = 0; i < 2; ++i) w.debugStep(down);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startY - 4.0f, w.player.y);
    InputState jump;
    jump.jump = true;
    w.debugStep(jump);
    TEST_ASSERT_FALSE(w.player.climbing);
    TEST_ASSERT_TRUE(w.player.vy < -1.0f);

    // Climbing off the top of the beanstalk warps to the 1-1 Coin Heaven
    // sub-room (room 2): 10 extra coins load and the hero drops in at col 2.
    World hw;
    hw.newGame();
    hw.enemyCount = 0;
    addVineBlockAt(hw, 10, 11);
    hw.bumpBlockAt(10, 11);
    hw.vines[0].height = hw.vines[0].targetHeight;
    hw.teleportPlayerFeet(10.0f * 16.0f + 8.0f -
                              static_cast<float>(hw.player.width) * 0.5f,
                          11.0f * 16.0f);
    hw.player.onGround = true;
    InputState hup;
    hup.up = true;
    int guard = 0;
    while (hw.room == 0 && guard++ < 500) hw.debugStep(hup);
    TEST_ASSERT_TRUE(guard < 500);
    TEST_ASSERT_EQUAL_UINT8(2, hw.room);
    TEST_ASSERT_TRUE(hw.inCoinHeaven());
    TEST_ASSERT_TRUE(hw.phase == Phase::Playing);
    TEST_ASSERT_FALSE(hw.player.climbing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f * 16.0f + 2.0f, hw.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -static_cast<float>(hw.player.height), hw.player.y);
    TEST_ASSERT_EQUAL_INT(29, hw.coinCount);  // 19 base + 10 Coin Heaven
    int heavenCoins = 0;
    for (int i = 0; i < hw.coinCount; ++i) {
        if (hw.coins[i].room == 2) ++heavenCoins;
    }
    TEST_ASSERT_EQUAL_INT(10, heavenCoins);

    // A Coin Heaven floor coin is collected on overlap (the rules test drives
    // position directly; the bench scenario shows the fall and walk).
    InputState right;
    right.right = true;
    hw.player.x = 2.0f * 16.0f + 2.0f;
    hw.player.y = 11.0f * 16.0f + 2.0f;
    hw.player.onGround = true;
    hw.debugStep(right);
    bool gotFloorCoin = false;
    for (int j = 0; j < hw.coinCount; ++j) {
        if (hw.coins[j].room == 2 && hw.coins[j].tx == 2 &&
            hw.coins[j].collected) {
            gotFloorCoin = true;
        }
    }
    TEST_ASSERT_TRUE(gotFloorCoin);
    TEST_ASSERT_EQUAL_UINT16(1, hw.coinsCollected);

    // Falling below the cloud floor (cols 11..14 gap) returns the hero to the
    // main room on top of the used vine block.
    hw.player.y = World::kCoinHeavenExitY + 1.0f;
    hw.player.onGround = false;
    hw.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(0, hw.room);
    TEST_ASSERT_TRUE(hw.phase == Phase::Playing);
    TEST_ASSERT_FALSE(hw.player.climbing);
    TEST_ASSERT_TRUE(hw.player.onGround);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             hw.player.y + static_cast<float>(hw.player.height));
    TEST_ASSERT_EQUAL_INT(1, hw.vineCount);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, hw.vines[0].targetHeight, hw.vines[0].height);
    const int bi = hw.findBlock(10, 11);
    TEST_ASSERT_TRUE(bi >= 0);
    TEST_ASSERT_TRUE(hw.blocks[bi].state == BlockState::Used);
}

void test_vine_edge_cases_and_world12_coin_heaven(void) {
    // A vine that has not grown yet cannot be grabbed; standing on the block
    // without pressing Up/Down keeps normal ground state.
    World w;
    w.newGame();
    w.enemyCount = 0;
    addVineBlockAt(w, 8, 11);
    w.bumpBlockAt(8, 11);
    const float cx8 = 8.0f * 16.0f + 8.0f -
                      static_cast<float>(w.player.width) * 0.5f;
    w.teleportPlayerFeet(cx8, 11.0f * 16.0f);
    w.player.onGround = true;
    InputState up;
    up.up = true;
    w.debugStep(up);
    TEST_ASSERT_FALSE(w.player.climbing);  // height was 0 at grab time
    w.vines[0].height = w.vines[0].targetHeight;
    w.debugStep(InputState{});
    TEST_ASSERT_FALSE(w.player.climbing);  // no Up/Down: no auto-grab

    // Climb up then all the way down: reaching the block top dismounts and
    // stands on the block.
    w.teleportPlayerFeet(cx8, 11.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(up);
    TEST_ASSERT_TRUE(w.player.climbing);
    for (int i = 0; i < 9; ++i) w.debugStep(up);
    InputState down;
    down.down = true;
    for (int i = 0; i < 20; ++i) w.debugStep(down);
    TEST_ASSERT_FALSE(w.player.climbing);
    TEST_ASSERT_TRUE(w.player.onGround);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));

    // Falling past the bottom in a normal room is still a pit death.
    World d;
    d.newGame();
    d.enemyCount = 0;
    d.teleportPlayerFeet(500.0f, 300.0f);
    d.player.onGround = false;
    d.debugStep(InputState{});
    TEST_ASSERT_TRUE(d.phase == Phase::Dying);
    TEST_ASSERT_FALSE(d.inCoinHeaven());

    // World 1-2 underground: the same beanstalk system reaches its own Coin
    // Heaven (room 4, 34 base + 10 extra = 44 coins) and exits back to the
    // underground on top of the vine block.
    World w12;
    w12.newGame();
    w12.debugStartInRoom(LevelId::World12, 1);
    w12.enemyCount = 0;
    addVineBlockAt(w12, 20, 11);
    w12.bumpBlockAt(20, 11);
    w12.vines[0].height = w12.vines[0].targetHeight;
    w12.teleportPlayerFeet(20.0f * 16.0f + 8.0f -
                               static_cast<float>(w12.player.width) * 0.5f,
                           11.0f * 16.0f);
    w12.player.onGround = true;
    int guard = 0;
    while (w12.room == 1 && guard++ < 500) w12.debugStep(up);
    TEST_ASSERT_TRUE(guard < 500);
    TEST_ASSERT_EQUAL_UINT8(4, w12.room);
    TEST_ASSERT_TRUE(w12.inCoinHeaven());
    TEST_ASSERT_TRUE(w12.roomDef().theme == RoomTheme::Athletic);
    TEST_ASSERT_TRUE(w12.roomDef().subRoom);
    TEST_ASSERT_EQUAL_INT(44, w12.coinCount);  // 34 base + 10 Coin Heaven
    int heavenCoins = 0;
    for (int i = 0; i < w12.coinCount; ++i) {
        if (w12.coins[i].room == 4) ++heavenCoins;
    }
    TEST_ASSERT_EQUAL_INT(10, heavenCoins);

    InputState right;
    right.right = true;
    w12.player.y = World::kCoinHeavenExitY + 1.0f;
    w12.player.onGround = false;
    w12.debugStep(right);
    TEST_ASSERT_EQUAL_UINT8(1, w12.room);
    TEST_ASSERT_TRUE(w12.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w12.player.y + static_cast<float>(w12.player.height));
    TEST_ASSERT_EQUAL_INT(1, w12.vineCount);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, w12.vines[0].targetHeight,
                             w12.vines[0].height);
}

void test_single_active_item_replaces_previous(void) {
    World w;
    w.newGame();

    // A coin block does not disturb the item already on screen (coins are
    // excluded from the single-item rule).
    w.bumpBlockAt(21, 9);
    TEST_ASSERT_EQUAL_INT(1, activeItems(w));
    w.bumpBlockAt(16, 9);              // ? block holding a coin
    TEST_ASSERT_EQUAL_UINT16(1, w.coinsCollected);
    TEST_ASSERT_EQUAL_INT(1, activeItems(w));

    // Releasing a new power-up removes the previous one: only one active.
    w.bumpBlockAt(101, 9);             // star brick
    TEST_ASSERT_EQUAL_INT(1, activeItems(w));
    int active = 0;
    for (const auto& it : w.items) {
        if (!it.active) continue;
        ++active;
        TEST_ASSERT_TRUE(it.type == ItemType::Star);
    }
    TEST_ASSERT_EQUAL_INT(1, active);

    // A third release replaces the Starman as well.
    w.bumpBlockAt(64, 8);              // hidden 1-Up block
    TEST_ASSERT_EQUAL_INT(1, activeItems(w));
    active = 0;
    for (const auto& it : w.items) {
        if (!it.active) continue;
        ++active;
        TEST_ASSERT_TRUE(it.type == ItemType::OneUp);
    }
    TEST_ASSERT_EQUAL_INT(1, active);
}

void test_item_release_direction_always_right(void) {
    // SMB1 GrowThePowerUp: the item always starts moving right, independent of
    // the hero's side (only a wall reverses it later); SMB3 is the game where
    // the hit side chooses the direction.
    // Hero left of the block: the Mushroom leaves to the right.
    World w;
    w.newGame();
    w.bumpBlockAt(21, 9);
    Item* item = nullptr;
    for (auto& it : w.items) {
        if (it.active) item = &it;
    }
    TEST_ASSERT_TRUE(item != nullptr);
    TEST_ASSERT_TRUE(item->type == ItemType::Mushroom);
    const float leftX = item->x;
    stepN(w, 14);
    TEST_ASSERT_EQUAL_UINT8(0, item->emerge);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, item->vx);
    stepN(w, 4);
    TEST_ASSERT_TRUE(item->x > leftX);

    // Hero right of the block: SMB1 still starts the Mushroom to the right.
    w.teleportPlayerFeet(79.0f * 16.0f, 13.0f * 16.0f);
    w.bumpBlockAt(78, 9);
    item = nullptr;
    for (auto& it : w.items) {
        if (it.active) item = &it;
    }
    TEST_ASSERT_TRUE(item != nullptr);
    TEST_ASSERT_TRUE(item->type == ItemType::Mushroom);
    const float rightX = item->x;
    stepN(w, 14);
    TEST_ASSERT_EQUAL_UINT8(0, item->emerge);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, item->vx);
    stepN(w, 4);
    TEST_ASSERT_TRUE(item->x > rightX);

    // Hero centred under the block: also right (1-Up).
    // A fresh world keeps the non-scrolling camera from clamping the hero.
    World wc;
    wc.newGame();
    wc.teleportPlayerFeet(64.0f * 16.0f + 8.0f -
                              static_cast<float>(wc.player.width) * 0.5f,
                          13.0f * 16.0f);
    wc.bumpBlockAt(64, 8);
    Item* oneUp = nullptr;
    for (auto& it : wc.items) {
        if (it.active) oneUp = &it;
    }
    TEST_ASSERT_TRUE(oneUp != nullptr);
    TEST_ASSERT_TRUE(oneUp->type == ItemType::OneUp);
    const float centerX = oneUp->x;
    stepN(wc, 14);
    TEST_ASSERT_EQUAL_UINT8(0, oneUp->emerge);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, oneUp->vx);
    stepN(wc, 4);
    TEST_ASSERT_TRUE(oneUp->x > centerX);

    // A Fire Flower stays where it rose (no movement, no release velocity).
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    w.teleportPlayerFeet(108.0f * 16.0f, 13.0f * 16.0f);
    w.bumpBlockAt(109, 5);
    item = nullptr;
    for (auto& it : w.items) {
        if (it.active) item = &it;
    }
    TEST_ASSERT_TRUE(item != nullptr);
    TEST_ASSERT_TRUE(item->type == ItemType::FireFlower);
    const float flowerX = item->x;
    stepN(w, 14);
    TEST_ASSERT_EQUAL_UINT8(0, item->emerge);
    TEST_ASSERT_FALSE(item->moving);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, item->vx);
    stepN(w, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, flowerX, item->x);

    // The Starman also starts right even when the hero stands to its right.
    w.player.big = false;
    w.player.height = kPlayerSmallHeight;
    w.teleportPlayerFeet(103.0f * 16.0f, 13.0f * 16.0f);
    w.bumpBlockAt(101, 9);
    item = nullptr;
    for (auto& it : w.items) {
        if (it.active) item = &it;
    }
    TEST_ASSERT_TRUE(item != nullptr);
    TEST_ASSERT_TRUE(item->type == ItemType::Star);
    const float starX = item->x;
    stepN(w, 14);
    TEST_ASSERT_EQUAL_UINT8(0, item->emerge);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, item->vx);
    stepN(w, 4);
    TEST_ASSERT_TRUE(item->x > starX);
}

void test_smb1_player_and_enemy_hurtboxes(void) {
    // SMB1 BoundBoxCtrlData boxes give the player an advantage over the
    // sprite-sized boxes: small hero 10 x 12, big hero 12 x 24 (8 px head and
    // 7 px top clearance), crouching 12 x 12; Goomba/Koopa/Hammer Bro boxes
    // are compact too. The movement/tile boxes are unchanged.
    auto placeGoomba = [](World& w, float x, float feetY) -> Enemy& {
        w.enemyCount = 1;
        Enemy& g = w.enemies[0];
        g = Enemy{};
        g.type = EnemyType::Goomba;
        g.state = EnemyState::Walk;
        g.spawned = true;
        g.w = 14;
        g.h = 14;
        g.x = x;
        g.y = feetY - 14.0f;
        g.dir = 1;  // moves right, away from the hero on the left
        return g;
    };
    auto placeKoopa = [](World& w, float x, float feetY) -> Enemy& {
        w.enemyCount = 1;
        Enemy& k = w.enemies[0];
        k = Enemy{};
        k.type = EnemyType::Koopa;
        k.state = EnemyState::Walk;
        k.spawned = true;
        k.w = 14;
        k.h = 24;
        k.x = x;
        k.y = feetY - 24.0f;
        k.dir = 1;
        return k;
    };

    // Small hero: the 10 px hurtbox leaves a 1 px gap where the old 12 px
    // body box touched the Goomba's 10 x 6 hurtbox (whose left edge is
    // x+2.5 after the Goomba's 0.5 px move).
    {
        World w;
        w.newGame();
        placeGoomba(w, 100.0f, 208.0f);
        w.teleportPlayerFeet(112.0f, 208.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    }
    {
        World w;
        w.newGame();
        placeGoomba(w, 100.0f, 208.0f);
        w.teleportPlayerFeet(110.0f, 208.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::Dying);
    }

    // Big hero: the hurtbox starts 24 px above the feet (feet-24 = 184 on
    // flat ground), so a Goomba box at y 176..182 does not hurt the 8 px top
    // clearance the movement box (177..208) would have touched.
    {
        World w;
        w.newGame();
        placeGoomba(w, 100.0f, 186.0f);
        w.player.big = true;
        w.player.height = kPlayerBigHeight;
        w.teleportPlayerFeet(100.0f, 208.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    }
    {
        World w;
        w.newGame();
        placeGoomba(w, 100.0f, 194.0f);
        w.player.big = true;
        w.player.height = kPlayerBigHeight;
        w.teleportPlayerFeet(100.0f, 208.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::Shrinking);
    }

    // Big crouching: the 12 px tall box (196..208) misses the same low
    // Goomba box that hits the 24 px standing box.
    {
        World w;
        w.newGame();
        placeGoomba(w, 100.0f, 198.0f);
        w.player.big = true;
        w.player.crouching = true;
        w.player.height = kPlayerCrouchHeight;
        w.teleportPlayerFeet(100.0f, 208.0f);
        w.player.onGround = true;
        InputState down;
        down.down = true;
        w.debugStep(down);
        TEST_ASSERT_TRUE(w.phase == Phase::Playing);
        TEST_ASSERT_TRUE(w.player.big);
        TEST_ASSERT_TRUE(w.player.crouching);
    }

    // Koopa control-3 hurtbox is 12 x 12 (x+1..x+13): a small hero at x=113
    // is safe, at x=111 is hurt.
    {
        World w;
        w.newGame();
        placeKoopa(w, 100.0f, 208.0f);
        w.teleportPlayerFeet(113.0f, 208.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    }
    {
        World w;
        w.newGame();
        placeKoopa(w, 100.0f, 208.0f);
        w.teleportPlayerFeet(111.0f, 208.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::Dying);
    }

    // Hammer Bro control-11 hurtbox is 8 px wide (x+3..x+11): safe at x=112.
    {
        World w;
        w.newGame();
        w.enemyCount = 1;
        Enemy& h = w.enemies[0];
        h = Enemy{};
        h.type = EnemyType::HammerBro;
        h.state = EnemyState::Walk;
        h.spawned = true;
        h.w = 14;
        h.h = 24;
        h.x = 100.0f;
        h.y = 208.0f - 24.0f;
        h.dir = 1;
        h.hammerJumpTimer = 0x80;
        h.hammerThrowTimer = 0x80;
        h.hammerWalkTimer = World::kHammerBroWalkTicks;
        w.teleportPlayerFeet(112.0f, 208.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    }
}

void test_enemy_scoring_table_for_fireball_block_and_star(void) {
    // Fireball kills award the S8 table value for the enemy type.
    struct FireHit {
        uint32_t score;
        EnemyState state;
        bool spent;
    };
    auto fireKill = [](EnemyType type, bool egg) -> FireHit {
        World w;
        w.newGame();
        w.enemyCount = 0;
        Enemy& e = w.enemies[w.enemyCount++];
        e = Enemy{};
        e.type = type;
        e.state = EnemyState::Walk;
        e.spawned = true;
        e.w = 14;
        e.h = 14;
        e.x = 100.0f;
        e.y = 150.0f;
        e.dir = -1;
        e.baseY = e.y;
        e.spinyEgg = egg;
        if (type == EnemyType::PiranhaPlant) {
            e.state = EnemyState::Piranha;
            e.emerge = World::kPiranhaHeight;
            e.piranhaStage = 2;
            e.w = 16;
            e.h = static_cast<int>(World::kPiranhaHeight);
            e.spawnFeetRow = 10;
            e.y = 10.0f * 16.0f - static_cast<float>(World::kPiranhaHeight);
        } else if (type == EnemyType::HammerBro) {
            e.h = 24;
            e.hammerJumpTimer = 0x80;
            e.hammerThrowTimer = 0x80;
            e.hammerAirTimer = 0;
            e.hammerWalkTimer = World::kHammerBroWalkTicks;
            e.hammerJumping = false;
        } else if (type == EnemyType::Lakitu) {
            e.h = 24;
            e.lakituEggTimer = 0x80;
            e.lakituDir = 0;
            e.lakituSpeed = 0.0f;
        }
        w.teleportPlayerFeet(40.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        w.fireballs[0] = Fireball{};
        w.fireballs[0].active = true;
        w.fireballs[0].w = 8;
        w.fireballs[0].h = 8;
        w.fireballs[0].x = e.x + 3.0f;
        w.fireballs[0].y = e.y + static_cast<float>(e.h) - 8.0f;
        w.fireballs[0].vx = 0.0f;
        w.fireballs[0].vy = 0.0f;
        w.debugStep(InputState{});
        return {w.score, e.state, !w.fireballs[0].active};
    };

    TEST_ASSERT_EQUAL_UINT32(100, fireKill(EnemyType::Goomba, false).score);
    TEST_ASSERT_EQUAL_UINT32(100, fireKill(EnemyType::Koopa, false).score);
    TEST_ASSERT_EQUAL_UINT32(200, fireKill(EnemyType::PiranhaPlant, false).score);
    TEST_ASSERT_EQUAL_UINT32(200, fireKill(EnemyType::CheepGray, false).score);
    TEST_ASSERT_EQUAL_UINT32(200, fireKill(EnemyType::Blooper, false).score);
    TEST_ASSERT_EQUAL_UINT32(200, fireKill(EnemyType::Spiny, false).score);
    TEST_ASSERT_EQUAL_UINT32(200, fireKill(EnemyType::Spiny, true).score);
    TEST_ASSERT_EQUAL_UINT32(200, fireKill(EnemyType::Lakitu, false).score);
    TEST_ASSERT_EQUAL_UINT32(400, fireKill(EnemyType::ParatroopaGreen, false).score);
    TEST_ASSERT_EQUAL_UINT32(1000, fireKill(EnemyType::HammerBro, false).score);

    // Buzzy Beetle and Bullet Bill remain fireproof (S8 immunities): the
    // fireball is spent with no score and the enemy survives.
    FireHit buzzy = fireKill(EnemyType::Buzzy, false);
    TEST_ASSERT_EQUAL_UINT32(0, buzzy.score);
    TEST_ASSERT_TRUE(buzzy.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(buzzy.spent);
    FireHit bill = fireKill(EnemyType::BulletBill, false);
    TEST_ASSERT_EQUAL_UINT32(0, bill.score);
    TEST_ASSERT_TRUE(bill.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(bill.spent);

    // Block bumps use the same table: Koopa 100, Hammer Bro 1000.
    World bk;
    bk.newGame();
    bk.enemyCount = 1;
    Enemy& ke = bk.enemies[0];
    ke = Enemy{};
    ke.type = EnemyType::Koopa;
    ke.state = EnemyState::Walk;
    ke.spawned = true;
    ke.w = 14;
    ke.h = 14;
    ke.x = 21.0f * 16.0f + 1.0f;
    ke.y = 9.0f * 16.0f - 14.0f;
    ke.dir = -1;
    bk.teleportPlayerFeet(2.0f * 16.0f, 13.0f * 16.0f);
    bk.bumpBlockAt(21, 9);
    TEST_ASSERT_TRUE(ke.state == EnemyState::Dead);
    TEST_ASSERT_EQUAL_UINT32(100, bk.score);

    World bh;
    bh.newGame();
    bh.enemyCount = 1;
    Enemy& he = bh.enemies[0];
    he = Enemy{};
    he.type = EnemyType::HammerBro;
    he.state = EnemyState::Walk;
    he.spawned = true;
    he.w = 14;
    he.h = 24;
    he.x = 78.0f * 16.0f + 1.0f;
    he.y = 9.0f * 16.0f - 24.0f;
    he.dir = -1;
    bh.teleportPlayerFeet(2.0f * 16.0f, 13.0f * 16.0f);
    bh.bumpBlockAt(78, 9);
    TEST_ASSERT_TRUE(he.state == EnemyState::Dead);
    TEST_ASSERT_EQUAL_UINT32(1000, bh.score);

    // Starman contact awards the table value and never advances the stomp
    // chain (Goomba 100, Hammer Bro 1000).
    World sw;
    sw.newGame();
    sw.enemyCount = 0;
    Enemy& sg = sw.enemies[sw.enemyCount++];
    sg = Enemy{};
    sg.type = EnemyType::Goomba;
    sg.state = EnemyState::Walk;
    sg.spawned = true;
    sg.w = 14;
    sg.h = 14;
    sg.x = 100.0f;
    sg.y = 13.0f * 16.0f - 14.0f;
    sg.dir = -1;
    sw.player.starTicks = 60;
    sw.player.x = sg.x;
    sw.player.y = sg.y - static_cast<float>(sw.player.height) + 8.0f;
    sw.player.vy = 1.0f;
    sw.player.onGround = false;
    sw.debugStep(InputState{});
    TEST_ASSERT_TRUE(sg.state == EnemyState::Dead);
    TEST_ASSERT_EQUAL_UINT32(100, sw.score);
    TEST_ASSERT_EQUAL_UINT8(0, sw.stompChain);

    World sh;
    sh.newGame();
    sh.enemyCount = 0;
    sh.teleportPlayerFeet(100.0f, 13.0f * 16.0f);
    sh.player.onGround = true;
    sh.player.starTicks = 60;
    Enemy& hb = addStandingHammerBro(sh, 100.0f, 13.0f * 16.0f);
    sh.debugStep(InputState{});
    TEST_ASSERT_TRUE(hb.state == EnemyState::Dead);
    TEST_ASSERT_EQUAL_UINT32(1000, sh.score);
    TEST_ASSERT_EQUAL_UINT8(0, sh.stompChain);
}

void test_stomp_chain_and_shell_bulldozer_chain(void) {
    // Stomp chain: two Goombas stomped without landing award 100 then 200;
    // touching the ground resets the chain.
    World w;
    w.newGame();
    w.enemyCount = 0;
    Enemy& g1 = w.enemies[w.enemyCount++];
    g1 = Enemy{};
    g1.type = EnemyType::Goomba;
    g1.state = EnemyState::Walk;
    g1.spawned = true;
    g1.w = 14;
    g1.h = 14;
    g1.x = 100.0f;
    g1.y = 13.0f * 16.0f - 14.0f;
    g1.dir = -1;
    w.player.x = g1.x;
    w.player.y = g1.y - static_cast<float>(w.player.height) + 8.0f;
    w.player.vy = 1.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(g1.state == EnemyState::Squashed);
    TEST_ASSERT_EQUAL_UINT32(100, w.score);
    TEST_ASSERT_EQUAL_UINT8(1, w.stompChain);

    Enemy& g2 = w.enemies[w.enemyCount++];
    g2 = Enemy{};
    g2.type = EnemyType::Goomba;
    g2.state = EnemyState::Walk;
    g2.spawned = true;
    g2.w = 14;
    g2.h = 14;
    g2.x = 120.0f;
    g2.y = 13.0f * 16.0f - 14.0f;
    g2.dir = -1;
    w.player.x = g2.x;
    w.player.y = g2.y - static_cast<float>(w.player.height) + 8.0f;
    w.player.vy = 1.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(g2.state == EnemyState::Squashed);
    TEST_ASSERT_EQUAL_UINT32(300, w.score);
    TEST_ASSERT_EQUAL_INT(1, popupsWithValue(w, 200));
    TEST_ASSERT_EQUAL_UINT8(2, w.stompChain);

    w.teleportPlayerFeet(40.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(0, w.stompChain);

    // Stomping a Paratroopa demotes it to a Koopa Troopa and awards the 400
    // table value flat (no stomp-chain step).
    World pw;
    pw.newGame();
    pw.enemyCount = 0;
    Enemy& para = pw.enemies[pw.enemyCount++];
    para = Enemy{};
    para.type = EnemyType::ParatroopaGreen;
    para.state = EnemyState::Walk;
    para.spawned = true;
    para.w = 14;
    para.h = 24;
    para.x = 100.0f;
    para.y = 13.0f * 16.0f - 24.0f;
    para.dir = -1;
    pw.player.x = para.x;
    pw.player.y = para.y - static_cast<float>(pw.player.height) + 12.0f;
    pw.player.vy = 1.0f;
    pw.player.onGround = false;
    pw.debugStep(InputState{});
    TEST_ASSERT_TRUE(para.type == EnemyType::Koopa);
    TEST_ASSERT_TRUE(para.state == EnemyState::Walk);
    TEST_ASSERT_EQUAL_UINT32(400, pw.score);
    TEST_ASSERT_EQUAL_INT(1, popupsWithValue(pw, 400));
    TEST_ASSERT_EQUAL_UINT8(0, pw.stompChain);

    // Shell "bulldozer" chain: one kick awards 500, 800, 1000, 2000, 4000,
    // 5000, 8000 and then a 1-UP for the eighth enemy.
    World sw;
    sw.newGame();
    sw.enemyCount = 0;
    Enemy& shell = sw.enemies[sw.enemyCount++];
    shell = Enemy{};
    shell.type = EnemyType::Koopa;
    shell.state = EnemyState::ShellMoving;
    shell.spawned = true;
    shell.w = 14;
    shell.h = 14;
    shell.x = 60.0f;
    shell.y = 13.0f * 16.0f - 14.0f;
    shell.dir = 1;
    shell.vx = 3.0f;
    const float victimX[8] = {90.0f, 120.0f, 150.0f, 180.0f,
                              210.0f, 240.0f, 270.0f, 300.0f};
    const uint32_t expect[8] = {500, 800, 1000, 2000, 4000, 5000, 8000, 0};
    for (int i = 0; i < 8; ++i) {
        Enemy& g = sw.enemies[sw.enemyCount++];
        g = Enemy{};
        g.type = EnemyType::Goomba;
        g.state = EnemyState::Walk;
        g.spawned = true;
        g.w = 14;
        g.h = 14;
        g.x = victimX[i];
        g.y = 13.0f * 16.0f - 14.0f;
        g.dir = -1;
    }
    sw.teleportPlayerFeet(34.0f, 13.0f * 16.0f);
    sw.player.onGround = true;

    uint32_t prevScore = sw.score;
    uint32_t got[8] = {};
    bool counted[8] = {};
    int killed = 0;
    for (int t = 0; t < 200 && killed < 8; ++t) {
        sw.debugStep(InputState{});
        const uint32_t now = sw.score;
        for (int i = 0; i < 8; ++i) {
            Enemy& g = sw.enemies[i + 1];
            if (!counted[i] && g.state == EnemyState::Dead) {
                counted[i] = true;
                got[i] = now - prevScore;
                prevScore = now;
                ++killed;
            }
        }
    }
    TEST_ASSERT_EQUAL_INT(8, killed);
    for (int i = 0; i < 8; ++i) {
        TEST_ASSERT_EQUAL_UINT32(expect[i], got[i]);
    }
    TEST_ASSERT_EQUAL_UINT32(21300, sw.score);
    TEST_ASSERT_EQUAL_UINT8(4, sw.lives);       // 3 + the eighth-kill 1-UP
    TEST_ASSERT_TRUE(hasOneUpPopup(sw));

    // A fresh kick starts the chain again from 500.
    World rw;
    rw.newGame();
    rw.enemyCount = 0;
    Enemy& rs = rw.enemies[rw.enemyCount++];
    rs = Enemy{};
    rs.type = EnemyType::Koopa;
    rs.state = EnemyState::ShellIdle;
    rs.spawned = true;
    rs.w = 14;
    rs.h = 14;
    rs.x = 100.0f;
    rs.y = 13.0f * 16.0f - 14.0f;
    rs.dir = -1;
    rs.shellChain = 3;
    rw.teleportPlayerFeet(rs.x - 8.0f, 13.0f * 16.0f);
    rw.player.onGround = true;
    rw.debugStep(InputState{});
    TEST_ASSERT_TRUE(rs.state == EnemyState::ShellMoving);
    TEST_ASSERT_EQUAL_UINT8(0, rs.shellChain);
}

void test_hurry_up_threshold_and_time_up_kills_big_hero(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.player.big = true;
    w.player.height = kPlayerBigHeight;

    // Hurry-up starts strictly below 100: 101 -> 100 normal, 100 -> 99 hurry.
    w.timeLeft = 101;
    TEST_ASSERT_FALSE(w.hurryUp());
    stepN(w, 24);
    TEST_ASSERT_EQUAL_UINT16(100, w.timeLeft);
    TEST_ASSERT_FALSE(w.hurryUp());
    stepN(w, 24);
    TEST_ASSERT_EQUAL_UINT16(99, w.timeLeft);
    TEST_ASSERT_TRUE(w.hurryUp());
    TEST_ASSERT_TRUE(World::kHurryTempoFactor > 1.0f);

    // Time Up ends the life (a big hero still dies instead of shrinking):
    // death sound/music, life lost on respawn and the timer reloads to 400.
    w.timeLeft = 1;
    stepN(w, 24);
    TEST_ASSERT_TRUE(w.phase == Phase::Dying);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Death));
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Death);
    int guard = 0;
    while (w.phase == Phase::Dying && guard++ < 300) w.debugStep(InputState{});
    TEST_ASSERT_TRUE(guard < 300);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_EQUAL_UINT16(World::kInitialTime, w.timeLeft);
    TEST_ASSERT_FALSE(w.hurryUp());
}

void test_pause_toggles_with_start_and_freezes_world(void) {
    World w;
    w.newGame();
    w.enemyCount = 1;
    Enemy& g = w.enemies[0];
    g = Enemy{};
    g.type = EnemyType::Goomba;
    g.state = EnemyState::Walk;
    g.spawned = true;
    g.w = 14;
    g.h = 14;
    g.x = 100.0f;
    g.y = 13.0f * 16.0f - 14.0f;
    g.dir = -1;
    w.teleportPlayerFeet(34.0f, 13.0f * 16.0f);
    w.player.onGround = true;

    InputState start;
    start.start = true;
    InputState move;
    move.right = true;
    move.run = true;
    move.jump = true;

    // A playing tick moves the Goomba.
    w.debugStep(InputState{});
    const float gx0 = g.x;
    TEST_ASSERT_TRUE(gx0 < 100.0f);
    TEST_ASSERT_FALSE(w.paused);

    // Start pauses; the toggle tick itself is frozen and plays Sfx::Pause.
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.paused);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pause));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, gx0, g.x);

    // Holding Start does not toggle again.
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.paused);
    TEST_ASSERT_FALSE(hasSfx(w, Sfx::Pause));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, gx0, g.x);

    // Held gameplay inputs do nothing while paused: time, hero and enemy
    // stay frozen.
    const uint16_t time0 = w.timeLeft;
    const float px0 = w.player.x;
    const float py0 = w.player.y;
    stepN(w, 30, move);
    TEST_ASSERT_TRUE(w.paused);
    TEST_ASSERT_EQUAL_UINT16(time0, w.timeLeft);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, px0, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, py0, w.player.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, gx0, g.x);

    // Releasing Start and pressing it again resumes (edge-triggered); the
    // resume tick itself is frozen too.
    stepN(w, 1, InputState{});
    w.debugStep(start);
    TEST_ASSERT_FALSE(w.paused);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pause));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, gx0, g.x);
    TEST_ASSERT_EQUAL_UINT16(time0, w.timeLeft);

    // Normal ticks resume: the Goomba walks and the timer counts down.
    stepN(w, 24);
    TEST_ASSERT_TRUE(g.x < gx0 - 1.0f);
    TEST_ASSERT_EQUAL_UINT16(time0 - 1, w.timeLeft);

    // Pause is playing-only: on the title Start still begins the game.
    World tw;
    tw.bootTitle();
    tw.debugStep(start);
    TEST_ASSERT_FALSE(tw.paused);
    TEST_ASSERT_TRUE(tw.phase == Phase::WorldCard);
}

void test_world21_layout_blocks_and_coins(void) {
    World w;
    w.debugStartInLevel(LevelId::World21);
    TEST_ASSERT_TRUE(w.level == LevelId::World21);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("2-1", w.def().label);
    TEST_ASSERT_EQUAL_INT(2, w.def().world);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_INT(3, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_EQUAL_INT(96, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(200, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(204, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_INT(1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(160, w.def().coinHeavenExitX);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(213, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());

    // Ground rows 13..14 across the level except the four SMB1 holes
    // (92..95, 106..108, 139..141, 152..153).
    for (int x = 0; x < 213; ++x) {
        const bool hole = (x >= 92 && x <= 95) || (x >= 106 && x <= 108) ||
                          (x >= 139 && x <= 141) || (x >= 152 && x <= 153);
        TEST_ASSERT_EQUAL_INT(hole ? 0 : 1, w.isCellSolid(x, 13) ? 1 : 0);
        TEST_ASSERT_EQUAL_INT(hole ? 0 : 1, w.isCellSolid(x, 14) ? 1 : 0);
    }
    // Tall start castle (cols 0..4, rows 2..12) is decorative/non-solid.
    TEST_ASSERT_FALSE(w.isCellSolid(0, 2));
    TEST_ASSERT_FALSE(w.isCellSolid(2, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(2, 11));
    // End castle (cols 204..208, rows 8..12) is decorative/non-solid too.
    TEST_ASSERT_FALSE(w.isCellSolid(206, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(204, 10));
    // Flagpole: base is a solid hard block; the pole itself is non-solid.
    TEST_ASSERT_TRUE(w.isCellSolid(200, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(200, 6));
    // Staircase col 20 low 4: cols 20..24, heights 1..5 above the ground.
    for (int i = 0; i < 5; ++i) {
        for (int y = 12; y >= 12 - i; --y) {
            TEST_ASSERT_TRUE(w.isCellSolid(20 + i, y));
        }
        if (12 - i - 1 >= 0) {
            TEST_ASSERT_FALSE(w.isCellSolid(20 + i, 11 - i));
        }
    }
    // Hard-block columns.
    for (int y = 9; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(34, y));
    TEST_ASSERT_FALSE(w.isCellSolid(34, 8));
    for (int y = 11; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(35, y));
    for (int y = 10; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(154, y));
    for (int x = 190; x <= 191; ++x) {
        for (int y = 3; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(x, y));
    }
    // Eight 2-tile-wide vertical pipes, solid all the way down.
    const int pipes[8][2] = {
        {46, 9}, {74, 9}, {103, 9}, {115, 11},
        {122, 9}, {126, 10}, {130, 8}, {176, 10},
    };
    for (const auto& p : pipes) {
        TEST_ASSERT_TRUE(w.isCellSolid(p[0], p[1]));
        TEST_ASSERT_TRUE(w.isCellSolid(p[0] + 1, p[1]));
        TEST_ASSERT_TRUE(w.isCellSolid(p[0], 12));
        TEST_ASSERT_TRUE(w.isCellSolid(p[0] + 1, 12));
    }

    // Rules block table: 33 bricks (27 plain + 6 item bricks), 18 ? blocks
    // (1 power + 17 coin), 2 hidden coins and 1 hidden 1-Up.
    TEST_ASSERT_EQUAL_INT(54, w.blockCount);
    TEST_ASSERT_EQUAL_INT(1, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_UINT8(0, w.def().hiddenBlocks[0].room);
    TEST_ASSERT_EQUAL_UINT8(28, w.def().hiddenBlocks[0].x);
    TEST_ASSERT_EQUAL_UINT8(5, w.def().hiddenBlocks[0].y);
    int qCoin = 0, qPower = 0, brick = 0, tenCoin = 0, star = 0;
    int powerBrick = 0, vine = 0, hiddenCoin = 0, hiddenUp = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        switch (w.blocks[i].kind) {
            case BlockKind::QuestionCoin: ++qCoin; break;
            case BlockKind::QuestionPower: ++qPower; break;
            case BlockKind::Brick: ++brick; break;
            case BlockKind::TenCoinBrick: ++tenCoin; break;
            case BlockKind::StarBrick: ++star; break;
            case BlockKind::PowerBrick: ++powerBrick; break;
            case BlockKind::VineBrick: ++vine; break;
            case BlockKind::HiddenCoin: ++hiddenCoin; break;
            case BlockKind::HiddenOneUp: ++hiddenUp; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(17, qCoin);
    TEST_ASSERT_EQUAL_INT(1, qPower);
    TEST_ASSERT_EQUAL_INT(27, brick);
    TEST_ASSERT_EQUAL_INT(1, tenCoin);
    TEST_ASSERT_EQUAL_INT(1, star);
    TEST_ASSERT_EQUAL_INT(3, powerBrick);
    TEST_ASSERT_EQUAL_INT(1, vine);
    TEST_ASSERT_EQUAL_INT(2, hiddenCoin);
    TEST_ASSERT_EQUAL_INT(1, hiddenUp);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(53, 9)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(54, 9)].kind == BlockKind::QuestionCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(170, 9)].kind == BlockKind::QuestionCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(16, 9)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(125, 5)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(172, 5)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(69, 5)].kind == BlockKind::StarBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(83, 5)].kind == BlockKind::VineBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(161, 9)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(28, 9)].kind == BlockKind::HiddenCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(186, 5)].kind == BlockKind::HiddenCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(28, 5)].kind == BlockKind::HiddenOneUp);
    // The hidden blocks are solid to the rules until hit, but their base
    // tilemap cells are blank/non-solid.
    const uint8_t* r0 = w.def().rooms[0].solid;
    TEST_ASSERT_EQUAL_UINT8(0, r0[9 * 213 + 28]);
    TEST_ASSERT_EQUAL_UINT8(0, r0[5 * 213 + 28]);
    TEST_ASSERT_EQUAL_UINT8(0, r0[5 * 213 + 186]);
    TEST_ASSERT_TRUE(w.isCellSolid(28, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(28, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(186, 5));

    // Coins: 41 in Coin Heaven (room 1) and 19 in the underground bonus
    // (room 2), none in the main room.
    TEST_ASSERT_EQUAL_INT(60, w.coinCount);
    int cloudCoins = 0, underCoins = 0, mainCoins = 0;
    bool cloudStart = false, cloudGap = false, underStart = false;
    for (int i = 0; i < w.coinCount; ++i) {
        const Coin& c = w.coins[i];
        if (c.room == 1) {
            ++cloudCoins;
            if (c.tx == 15 && c.ty == 6) cloudStart = true;
            if (c.tx == 69 && c.ty == 12) cloudGap = true;
        } else if (c.room == 2) {
            ++underCoins;
            if (c.tx == 5 && c.ty == 5) underStart = true;
        } else if (c.room == 0) {
            ++mainCoins;
        }
    }
    TEST_ASSERT_EQUAL_INT(41, cloudCoins);
    TEST_ASSERT_EQUAL_INT(19, underCoins);
    TEST_ASSERT_EQUAL_INT(0, mainCoins);
    TEST_ASSERT_TRUE(cloudStart);
    TEST_ASSERT_TRUE(cloudGap);
    TEST_ASSERT_TRUE(underStart);

    // Authored jumping board at main (188,11): base cells blank/non-solid,
    // rules cells solid; landing on the board starts the bounce cycle.
    TEST_ASSERT_EQUAL_INT(1, w.trampolineCount);
    TEST_ASSERT_EQUAL_UINT8(188, w.trampolines[0].tx);
    TEST_ASSERT_EQUAL_UINT8(11, w.trampolines[0].ty);
    TEST_ASSERT_EQUAL_UINT8(0, r0[11 * 213 + 188]);
    TEST_ASSERT_EQUAL_UINT8(0, r0[12 * 213 + 188]);
    {
        World t;
        t.debugStartInLevel(LevelId::World21);
        t.enemyCount = 0;
        t.teleportPlayerFeet(188.0f * 16.0f + 2.0f, 11.0f * 16.0f);
        t.player.onGround = true;
        t.debugStep(InputState{});
        TEST_ASSERT_EQUAL_UINT8(1, t.trampolines[0].anim);
    }

    // Coin Heaven (room 1): 80x15 athletic scrolling sub-room; cloud floor
    // on row 13 only, cols 0..3 and 5..61 (hole col 4, exit gap 62..79).
    {
        World c;
        c.debugStartInRoom(LevelId::World21, 1);
        TEST_ASSERT_EQUAL_UINT8(1, c.room);
        TEST_ASSERT_TRUE(c.inCoinHeaven());
        TEST_ASSERT_TRUE(c.roomDef().theme == RoomTheme::Athletic);
        TEST_ASSERT_TRUE(c.roomDef().subRoom);
        TEST_ASSERT_EQUAL_INT(80, c.mapWidth());
        TEST_ASSERT_EQUAL_INT(15, c.mapHeight());
        const uint8_t* cloud = c.def().rooms[1].solid;
        for (int x = 0; x < 80; ++x) {
            const bool floor = (x <= 3) || (x >= 5 && x <= 61);
            TEST_ASSERT_EQUAL_UINT8(floor ? 1 : 0, cloud[13 * 80 + x]);
            TEST_ASSERT_EQUAL_UINT8(0, cloud[14 * 80 + x]);
        }
        TEST_ASSERT_FALSE(c.isCellSolid(4, 13));
        TEST_ASSERT_TRUE(c.isCellSolid(3, 13));
        TEST_ASSERT_TRUE(c.isCellSolid(5, 13));
        TEST_ASSERT_TRUE(c.isCellSolid(61, 13));
        TEST_ASSERT_FALSE(c.isCellSolid(62, 13));
        TEST_ASSERT_EQUAL_INT(0, c.enemyCount);
        TEST_ASSERT_EQUAL_INT(1, c.platformCount);
        const Platform& p = c.platforms[0];
        TEST_ASSERT_TRUE(p.kind == PlatformKind::Right);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f * 16.0f, p.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f, p.y);
        TEST_ASSERT_EQUAL_INT(48, p.w);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, p.speed);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f * 16.0f, p.maxX);
        TEST_ASSERT_EQUAL_INT(60, c.coinCount);
    }

    // Underground bonus (room 2): 16x15 fixed-camera room; 39 breakable
    // bricks (wall col 0 rows 2..12, ceiling row 2 cols 4..10, block rows
    // 10..12 cols 4..10), ground rows 13..14 and the exit pipe cells.
    {
        World u;
        u.debugStartInRoom(LevelId::World21, 2);
        TEST_ASSERT_EQUAL_UINT8(2, u.room);
        TEST_ASSERT_TRUE(u.roomDef().theme == RoomTheme::Underground);
        TEST_ASSERT_TRUE(u.roomDef().subRoom);
        TEST_ASSERT_EQUAL_INT(16, u.mapWidth());
        TEST_ASSERT_EQUAL_INT(15, u.mapHeight());
        TEST_ASSERT_EQUAL_INT(39, u.blockCount);
        for (int i = 0; i < u.blockCount; ++i) {
            TEST_ASSERT_TRUE(u.blocks[i].kind == BlockKind::Brick);
        }
        TEST_ASSERT_EQUAL_INT(0, u.enemyCount);
        const uint8_t* sol = u.def().rooms[2].solid;
        for (int y = 2; y <= 12; ++y) TEST_ASSERT_TRUE(sol[y * 16 + 0] == 1);
        for (int x = 4; x <= 10; ++x) {
            TEST_ASSERT_TRUE(sol[2 * 16 + x] == 1);
            TEST_ASSERT_TRUE(sol[10 * 16 + x] == 1);
            TEST_ASSERT_TRUE(sol[11 * 16 + x] == 1);
            TEST_ASSERT_TRUE(sol[12 * 16 + x] == 1);
        }
        for (int x = 0; x < 16; ++x) {
            TEST_ASSERT_TRUE(sol[13 * 16 + x] == 1);
            TEST_ASSERT_TRUE(sol[14 * 16 + x] == 1);
        }
        TEST_ASSERT_TRUE(sol[11 * 16 + 13] == 1);
        TEST_ASSERT_TRUE(sol[11 * 16 + 14] == 1);
        TEST_ASSERT_TRUE(sol[12 * 16 + 13] == 1);
        TEST_ASSERT_TRUE(sol[12 * 16 + 14] == 1);
        for (int y = 2; y <= 12; ++y) TEST_ASSERT_TRUE(sol[y * 16 + 15] == 1);
    }
}

void test_world21_enemy_table_matches_original(void) {
    World w;
    w.debugStartInLevel(LevelId::World21);
    TEST_ASSERT_EQUAL_INT(33, w.enemyCount);
    int goombas = 0, koopas = 0, paratroopas = 0, piranhas = 0;
    auto has = [&](uint8_t x, uint8_t feetRow, EnemyType type, uint8_t group) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == feetRow &&
                e.type == type && e.spawnGroup == group) {
                return true;
            }
        }
        return false;
    };
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        TEST_ASSERT_EQUAL_UINT8(0, e.spawnRoom);
        if (e.type == EnemyType::Goomba) ++goombas;
        else if (e.type == EnemyType::Koopa) ++koopas;
        else if (e.type == EnemyType::ParatroopaGreen) ++paratroopas;
        else if (e.type == EnemyType::PiranhaPlant) ++piranhas;
        else TEST_FAIL_MESSAGE("2-1 unexpected enemy type");
    }
    TEST_ASSERT_EQUAL_INT(16, goombas);
    TEST_ASSERT_EQUAL_INT(6, koopas);
    TEST_ASSERT_EQUAL_INT(3, paratroopas);
    TEST_ASSERT_EQUAL_INT(8, piranhas);
    // Singles (row = SMB1 raw row + 2).
    TEST_ASSERT_TRUE(has(24, 7, EnemyType::Goomba, 0));
    TEST_ASSERT_TRUE(has(103, 9, EnemyType::Goomba, 0));
    TEST_ASSERT_TRUE(has(116, 11, EnemyType::Goomba, 0));
    TEST_ASSERT_TRUE(has(120, 13, EnemyType::Goomba, 0));
    TEST_ASSERT_TRUE(has(32, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(33, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(55, 9, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(66, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(137, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(185, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(151, 13, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(has(169, 13, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(has(171, 13, EnemyType::ParatroopaGreen, 0));
    // Groups: pairs at 45, 62, 165; triples at 71, 90 (row 13).
    TEST_ASSERT_TRUE(has(45, 13, EnemyType::Goomba, 1));
    TEST_ASSERT_TRUE(has(45, 13, EnemyType::Goomba, 2));
    TEST_ASSERT_TRUE(has(62, 13, EnemyType::Goomba, 1));
    TEST_ASSERT_TRUE(has(62, 13, EnemyType::Goomba, 2));
    TEST_ASSERT_TRUE(has(165, 13, EnemyType::Goomba, 1));
    TEST_ASSERT_TRUE(has(165, 13, EnemyType::Goomba, 2));
    TEST_ASSERT_TRUE(has(71, 13, EnemyType::Goomba, 1));
    TEST_ASSERT_TRUE(has(71, 13, EnemyType::Goomba, 2));
    TEST_ASSERT_TRUE(has(71, 13, EnemyType::Goomba, 3));
    TEST_ASSERT_TRUE(has(90, 13, EnemyType::Goomba, 1));
    TEST_ASSERT_TRUE(has(90, 13, EnemyType::Goomba, 2));
    TEST_ASSERT_TRUE(has(90, 13, EnemyType::Goomba, 3));
    // Piranha Plants on all eight pipes.
    TEST_ASSERT_TRUE(has(46, 9, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(has(74, 9, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(has(103, 9, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(has(115, 11, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(has(122, 9, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(has(126, 10, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(has(130, 8, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(has(176, 10, EnemyType::PiranhaPlant, 0));
    // Cloud Heaven and underground room carry no enemies.
    World c;
    c.debugStartInRoom(LevelId::World21, 1);
    TEST_ASSERT_EQUAL_INT(0, c.enemyCount);
    World u;
    u.debugStartInRoom(LevelId::World21, 2);
    TEST_ASSERT_EQUAL_INT(0, u.enemyCount);
}

void test_world21_warps_underground_and_return_pipe(void) {
    World w;
    w.debugStartInLevel(LevelId::World21);
    w.enemyCount = 0;  // isolate from the piranha on the pipe
    const uint8_t rev0 = w.levelRevision;

    // Stand on the main warp pipe (cols 103..104, top row 9) and press Down.
    w.teleportPlayerFeet(103.0f * 16.0f + 16.0f -
                             static_cast<float>(w.player.width) * 0.5f,
                         9.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeDown);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(2, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.levelRevision != rev0);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Underground);
    TEST_ASSERT_TRUE(w.roomDef().subRoom);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underground);
    TEST_ASSERT_EQUAL_INT(39, w.blockCount);
    TEST_ASSERT_EQUAL_UINT8(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(60, w.coinCount);

    // Walk right into the exit pipe mouth (local col 13, rows 11..12):
    // emerge standing on the main return pipe (cols 115..116, top row 11).
    w.teleportPlayerFeet(13.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         13.0f * 16.0f);
    w.player.x = 13.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f;
    w.player.onGround = true;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             116.0f * 16.0f - static_cast<float>(w.player.width) * 0.5f,
                             w.player.x);
    // Main room state restored (54 blocks saved before entering the warp).
    TEST_ASSERT_EQUAL_INT(54, w.blockCount);
    TEST_ASSERT_EQUAL_UINT8(0, w.enemyCount);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Overworld);
}

void test_world21_beanstalk_cloud_heaven_lift_and_exit(void) {
    World w;
    w.debugStartInLevel(LevelId::World21);
    w.enemyCount = 0;
    const int bi = w.findBlock(83, 5);
    TEST_ASSERT_TRUE(bi >= 0);
    TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::VineBrick);
    w.bumpBlockAt(83, 5);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Used);
    TEST_ASSERT_EQUAL_INT(1, w.vineCount);
    TEST_ASSERT_TRUE(w.vines[0].active);
    TEST_ASSERT_EQUAL_UINT8(83, w.vines[0].tx);
    TEST_ASSERT_EQUAL_UINT8(5, w.vines[0].blockTy);
    w.vines[0].height = w.vines[0].targetHeight;

    // Climb off the top of the beanstalk into Coin Heaven (room 1).
    const float cx = 83.0f * 16.0f + 8.0f -
                     static_cast<float>(w.player.width) * 0.5f;
    w.teleportPlayerFeet(cx, 5.0f * 16.0f);
    w.player.onGround = true;
    InputState up;
    up.up = true;
    int guard = 0;
    while (w.room == 0 && guard++ < 500) w.debugStep(up);
    TEST_ASSERT_TRUE(guard < 500);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.inCoinHeaven());
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Athletic);
    TEST_ASSERT_TRUE(w.roomDef().subRoom);
    TEST_ASSERT_EQUAL_INT(80, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(60, w.coinCount);
    TEST_ASSERT_EQUAL_UINT8(0, w.enemyCount);

    // Coin Heaven lift: motionless until stood on, then 1 px/tick right,
    // carries the hero, and stops at maxX without wrapping.
    TEST_ASSERT_EQUAL_INT(1, w.platformCount);
    Platform& p = w.platforms[0];
    TEST_ASSERT_TRUE(p.kind == PlatformKind::Right);
    const float x0 = p.x;
    stepN(w, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, x0, p.x);
    TEST_ASSERT_FALSE(p.triggered);
    w.teleportPlayerFeet(x0 + 8.0f, p.y);
    w.player.onGround = true;
    const float px0 = w.player.x;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(p.triggered);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, x0 + 1.0f, p.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, px0 + 1.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, p.y,
                             w.player.y + static_cast<float>(w.player.height));
    stepN(w, 5);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, x0 + 6.0f, p.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, px0 + 6.0f, w.player.x);
    p.x = p.maxX - 2.0f;
    stepN(w, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, p.maxX, p.x);
    stepN(w, 2);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, p.maxX, p.x);

    // The 80-column Coin Heaven scrolls (camera follows the hero right).
    w.teleportPlayerFeet(50.0f * 16.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    const float camBefore = w.cameraX;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.cameraX > camBefore);
    TEST_ASSERT_TRUE(w.cameraX <= 80.0f * 16.0f - 240.0f + 0.01f);

    // Falling below the cloud floor exits at SMB1 page 10: col 160 + 40 px
    // in the main room, camera on page 10, main state restored.
    w.player.y = World::kCoinHeavenExitY + 1.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_FALSE(w.inCoinHeaven());
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 160.0f * 16.0f + 40.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -static_cast<float>(w.player.height),
                             w.player.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 160.0f * 16.0f, w.cameraX);
    TEST_ASSERT_EQUAL_INT(1, w.vineCount);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, w.vines[0].targetHeight, w.vines[0].height);
    const int bj = w.findBlock(83, 5);
    TEST_ASSERT_TRUE(bj >= 0);
    TEST_ASSERT_TRUE(w.blocks[bj].state == BlockState::Used);
    TEST_ASSERT_EQUAL_INT(54, w.blockCount);
}

void test_world21_checkpoint_respawn(void) {
    World w;
    w.debugStartInLevel(LevelId::World21);
    w.enemyCount = 0;
    w.teleportPlayerFeet(110.0f * 16.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.cameraX >= 96.0f * 16.0f);
    w.hurtPlayerForTest();
    for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f, w.cameraX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
}

void test_world21_flagpole_clear_advances_to_world22(void) {
    World w;
    w.debugStartInLevel(LevelId::World21);
    w.enemyCount = 0;
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    w.player.x = 200.0f * 16.0f + 8.0f - static_cast<float>(w.player.width);
    w.player.y = 150.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::FlagSlide);
    int guard = 0;
    while (w.phase != Phase::LevelComplete && guard++ < 2000) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::LevelComplete);
    // 2-1 now advances to World 2-2 behind the WORLD 2-2 card, keeping the
    // hero's power form.
    InputState start;
    start.start = true;
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World22);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World22);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.player.big);
}

void test_world22_layout_rooms_terrain_enemies_and_coins(void) {
    World w;
    w.debugStartInLevel(LevelId::World22);
    TEST_ASSERT_TRUE(w.level == LevelId::World22);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("2-2", w.def().label);
    TEST_ASSERT_EQUAL_INT(2, w.def().world);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_INT(3, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_TRUE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_INT(80, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(22, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(26, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(1, w.def().waterFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(80, w.def().waterFrenzyStartX);
    TEST_ASSERT_EQUAL_INT(192, w.def().waterFrenzyStopX);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_EQUAL_UINT8(6, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(16, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, w.blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(28, w.coinCount);
    // Start room is the 1-2 intro copy: ground rows 13..14, side pipe at
    // cols 10..13 rows 9..12, castle decorative on the left.
    TEST_ASSERT_TRUE(w.isCellSolid(6, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(6, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(10, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(13, 9));

    World wr;
    wr.debugStartInRoom(LevelId::World22, 1);
    TEST_ASSERT_EQUAL_UINT8(1, wr.room);
    TEST_ASSERT_TRUE(wr.roomDef().theme == RoomTheme::Underwater);
    TEST_ASSERT_TRUE(wr.underwater());
    TEST_ASSERT_FALSE(wr.inSubRoom());
    TEST_ASSERT_TRUE(wr.musicCue == MusicCue::Underwater);
    TEST_ASSERT_EQUAL_INT(192, wr.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, wr.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, wr.blockCount);
    TEST_ASSERT_EQUAL_INT(6, wr.enemyCount);
    TEST_ASSERT_EQUAL_INT(3, wr.currentCount);
    TEST_ASSERT_EQUAL_INT(28, wr.coinCount);
    const struct { uint8_t tx, width; } kCurrents[3] = {
        {65, 6}, {130, 10}, {156, 8},
    };
    for (int i = 0; i < 3; ++i) {
        TEST_ASSERT_EQUAL_UINT8(kCurrents[i].tx, wr.currents[i].tx);
        TEST_ASSERT_EQUAL_UINT8(kCurrents[i].width, wr.currents[i].widthTiles);
    }
    // Ground rows 13..14 except the three whirlpool holes.
    const struct { int x, w; } kHoles[3] = {{66, 5}, {131, 9}, {157, 7}};
    for (int x = 0; x < 192; ++x) {
        bool hole = false;
        for (const auto& h : kHoles) {
            if (x >= h.x && x < h.x + h.w) hole = true;
        }
        TEST_ASSERT_EQUAL_INT(hole ? 0 : 1, wr.isCellSolid(x, 13) ? 1 : 0);
        TEST_ASSERT_EQUAL_INT(hole ? 0 : 1, wr.isCellSolid(x, 14) ? 1 : 0);
    }
    // Red coral columns (SMB1 col_bricks in water, solid).
    const struct { uint8_t x, y, h; } kCoral[11] = {
        {11, 10, 3}, {33, 8, 5}, {42, 7, 2}, {50, 9, 4}, {83, 3, 2},
        {89, 10, 3}, {102, 5, 4}, {120, 9, 4}, {147, 11, 2}, {149, 10, 3},
        {173, 3, 2},
    };
    for (const auto& c : kCoral) {
        for (int y = c.y; y < c.y + c.h; ++y) {
            TEST_ASSERT_TRUE(wr.isCellSolid(c.x, y));
        }
    }
    // Solid green block structures.
    for (int x = 18; x <= 20; ++x) TEST_ASSERT_TRUE(wr.isCellSolid(x, 9));
    TEST_ASSERT_FALSE(wr.isCellSolid(18, 8));
    for (int x = 132; x <= 139; ++x) TEST_ASSERT_TRUE(wr.isCellSolid(x, 4));
    TEST_ASSERT_FALSE(wr.isCellSolid(132, 3));
    for (int y = 10; y <= 12; ++y) TEST_ASSERT_TRUE(wr.isCellSolid(64, y));
    TEST_ASSERT_FALSE(wr.isCellSolid(64, 9));
    for (int y = 8; y <= 12; ++y) TEST_ASSERT_TRUE(wr.isCellSolid(65, y));
    // Exit wall (cols 190..191 solid rows 2..14), exit water pipe (189,7..8).
    for (int x = 190; x <= 191; ++x) {
        for (int y = 2; y <= 14; ++y) TEST_ASSERT_TRUE(wr.isCellSolid(x, y));
    }
    TEST_ASSERT_TRUE(wr.isCellSolid(189, 7));
    TEST_ASSERT_TRUE(wr.isCellSolid(189, 8));
    TEST_ASSERT_FALSE(wr.isCellSolid(189, 6));
    TEST_ASSERT_TRUE(wr.isCellSolid(188, 2));
    TEST_ASSERT_FALSE(wr.isCellSolid(188, 6));
    TEST_ASSERT_TRUE(wr.isCellSolid(188, 9));
    TEST_ASSERT_FALSE(wr.isCellSolid(0, 2));   // water wave row is non-solid
    // Coins: all 28 in the water room (11 SMB1 row_coins objects).
    int room1Coins = 0;
    bool coin14 = false, coin68 = false, coin135 = false, coin160 = false;
    for (int i = 0; i < wr.coinCount; ++i) {
        const Coin& c = wr.coins[i];
        TEST_ASSERT_EQUAL_UINT8(1, c.room);
        ++room1Coins;
        if (c.tx == 14 && c.ty == 12) coin14 = true;
        if (c.tx == 68 && c.ty == 10) coin68 = true;
        if (c.tx == 135 && c.ty == 12) coin135 = true;
        if (c.tx == 160 && c.ty == 9) coin160 = true;
    }
    TEST_ASSERT_EQUAL_INT(28, room1Coins);
    TEST_ASSERT_TRUE(coin14 && coin68 && coin135 && coin160);
    // 6 Bloopers at their SMB1 columns / feet rows (raw row + 2).
    const struct { uint8_t x, y; } kBloopers[6] = {
        {22, 13}, {46, 11}, {55, 12}, {83, 10}, {94, 5}, {105, 13},
    };
    for (int i = 0; i < wr.enemyCount; ++i) {
        const Enemy& e = wr.enemies[i];
        TEST_ASSERT_TRUE(e.type == EnemyType::Blooper);
        TEST_ASSERT_EQUAL_UINT8(1, e.spawnRoom);
    }
    for (const auto& b : kBloopers) {
        bool found = false;
        for (int i = 0; i < wr.enemyCount; ++i) {
            const Enemy& e = wr.enemies[i];
            if (e.spawnX == b.x && e.spawnFeetRow == b.y) found = true;
        }
        TEST_ASSERT_TRUE(found);
    }

    World we;
    we.debugStartInRoom(LevelId::World22, 2);
    TEST_ASSERT_EQUAL_UINT8(2, we.room);
    TEST_ASSERT_TRUE(we.roomDef().theme == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(we.inSubRoom());
    TEST_ASSERT_FALSE(we.underwater());
    TEST_ASSERT_TRUE(we.musicCue == MusicCue::Overworld);
    TEST_ASSERT_EQUAL_INT(32, we.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, we.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, we.blockCount);
    TEST_ASSERT_EQUAL_INT(1, we.enemyCount);
    TEST_ASSERT_EQUAL_INT(28, we.coinCount);
    TEST_ASSERT_TRUE(we.enemies[0].type == EnemyType::PiranhaPlant);
    TEST_ASSERT_EQUAL_UINT8(2, we.enemies[0].spawnRoom);
    TEST_ASSERT_EQUAL_UINT8(3, we.enemies[0].spawnX);
    TEST_ASSERT_EQUAL_UINT8(11, we.enemies[0].spawnFeetRow);
    for (int y = 11; y <= 12; ++y) {
        TEST_ASSERT_TRUE(we.isCellSolid(3, y));
        TEST_ASSERT_TRUE(we.isCellSolid(4, y));
    }
    for (int x = 0; x < 32; ++x) {
        TEST_ASSERT_TRUE(we.isCellSolid(x, 13));
        TEST_ASSERT_TRUE(we.isCellSolid(x, 14));
    }
    TEST_ASSERT_TRUE(we.isCellSolid(22, 12));   // flagpole base
    TEST_ASSERT_FALSE(we.isCellSolid(22, 6));   // pole shaft
    TEST_ASSERT_FALSE(we.isCellSolid(27, 9));   // end castle non-solid
    // Progression helper knows 2-1 -> 2-2 -> 2-3 -> 2-4 -> 3-1.
    TEST_ASSERT_TRUE(nextLevel(LevelId::World21) == LevelId::World22);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World22) == LevelId::World23);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World23) == LevelId::World24);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World24) == LevelId::World31);
}

void test_world22_intro_water_exit_and_flagpole(void) {
    World w;
    w.debugStartInLevel(LevelId::World22);
    TEST_ASSERT_TRUE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);

    // Intro room ignores input: the hero walks right into the side pipe.
    w.player.fire = true;
    w.player.onGround = true;
    InputState in;
    in.left = true;
    in.jump = true;
    in.run = true;
    w.debugStep(in);
    TEST_ASSERT_TRUE(w.player.vx > 0.0f);
    TEST_ASSERT_TRUE(w.player.vy >= 0.0f);
    TEST_ASSERT_FALSE(w.fireballs[0].active);
    w.teleportPlayerFeet(10.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.player.visible);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Underwater);
    TEST_ASSERT_TRUE(w.underwater());
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underwater);
    TEST_ASSERT_EQUAL_INT(6, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(28, w.coinCount);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, w.cameraX);
    TEST_ASSERT_TRUE(w.player.y < 0.0f);

    // Swim right into the exit water pipe at local col 189, rows 7..8.
    w.enemyCount = 0;
    const uint8_t rev = w.levelRevision;
    w.teleportPlayerFeet(189.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         9.0f * 16.0f);
    w.player.onGround = false;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(2, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_TRUE(w.levelRevision != rev);
    TEST_ASSERT_EQUAL_INT(1, w.enemyCount);
    TEST_ASSERT_TRUE(w.enemies[0].type == EnemyType::PiranhaPlant);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f * 16.0f,
                             w.player.x + static_cast<float>(w.player.width) * 0.5f);

    // Clear the Piranha, slide down the flagpole at local col 22, clear.
    w.enemyCount = 0;
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    w.player.x = 22.0f * 16.0f + 8.0f - static_cast<float>(w.player.width);
    w.player.y = 150.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::FlagSlide);
    int guard = 0;
    while (w.phase != Phase::LevelComplete && guard++ < 2000) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::LevelComplete);
    // 2-2 now advances to World 2-3 behind the WORLD 2-3 card, keeping the
    // hero's power form.
    InputState start;
    start.start = true;
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World23);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World23);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.player.big);
}

void test_world22_checkpoint_ending_respawn_and_hole_death(void) {
    World w;
    w.debugStartInRoom(LevelId::World22, 1);
    w.enemyCount = 0;
    // Reach the page 5 checkpoint (col 80) with the camera.
    w.teleportPlayerFeet(88.0f * 16.0f + 2.0f, 8.0f * 16.0f);
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.cameraX >= 80.0f * 16.0f);
    // Swim into the exit pipe to the ending room, then die there: the
    // sub-room respawn returns to the water checkpoint.
    w.teleportPlayerFeet(189.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         9.0f * 16.0f);
    w.player.onGround = false;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(2, w.room);
    w.enemyCount = 0;
    w.hurtPlayerForTest();
    for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Underwater);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f * 16.0f, w.cameraX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));

    // Falling through a floor hole (y > 256) kills like a pit.
    World h;
    h.debugStartInRoom(LevelId::World22, 1);
    h.enemyCount = 0;
    h.player.x = 68.0f * 16.0f + 2.0f;
    h.player.y = 257.0f;
    h.player.onGround = false;
    h.debugStep(InputState{});
    TEST_ASSERT_TRUE(h.phase == Phase::Dying);
}

void test_world22_water_cheep_frenzy(void) {
    World f;
    f.debugStartInRoom(LevelId::World22, 1);
    f.enemyCount = 0;

    // Before the camera reaches col 80 no Cheep-cheeps spawn.
    stepN(f, 10);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.teleportPlayerFeet(88.0f * 16.0f + 2.0f, 8.0f * 16.0f);
    f.player.onGround = false;
    f.debugStep(InputState{});   // camera catches up this tick
    TEST_ASSERT_TRUE(f.cameraX >= 80.0f * 16.0f);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.debugStep(InputState{});   // first spawn
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    const Enemy& e0 = f.enemies[0];
    TEST_ASSERT_TRUE(e0.type == EnemyType::CheepGray);
    TEST_ASSERT_TRUE(e0.spawned && e0.state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kWaterFrenzyYPos[0] + 8.0f, e0.baseY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             f.cameraX + 240.0f + World::kWaterFrenzyEdgeOffset -
                                 World::kCheepSwimSlow,
                             e0.x);

    // Second spawn 32 ticks later: red, next Enemy17YPosData row.
    stepN(f, 31);
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    stepN(f, 1);
    TEST_ASSERT_EQUAL_INT(2, f.enemyCount);
    const Enemy& e1 = f.enemies[1];
    TEST_ASSERT_TRUE(e1.type == EnemyType::CheepRed);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kWaterFrenzyYPos[1] + 8.0f, e1.baseY);

    // Third spawn 32 ticks later: gray, next Y row.
    stepN(f, 32);
    TEST_ASSERT_EQUAL_INT(3, f.enemyCount);
    const Enemy& e2 = f.enemies[2];
    TEST_ASSERT_TRUE(e2.type == EnemyType::CheepGray);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kWaterFrenzyYPos[2] + 8.0f, e2.baseY);

    // Cap of 3 active swimmers: another interval does not spawn a fourth.
    stepN(f, 32);
    TEST_ASSERT_EQUAL_INT(3, f.enemyCount);
    // Freeing a slot lets the next tick spawn into it (red, row 3).
    f.enemies[0].state = EnemyState::Dead;
    f.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(3, f.enemyCount);
    TEST_ASSERT_TRUE(f.enemies[0].type == EnemyType::CheepRed);
    TEST_ASSERT_TRUE(f.enemies[0].spawned &&
                     f.enemies[0].state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kWaterFrenzyYPos[3] + 8.0f,
                             f.enemies[0].baseY);
}

void test_world23_layout_room_terrain_blocks_and_coins(void) {
    World w;
    w.debugStartInLevel(LevelId::World23);
    TEST_ASSERT_TRUE(w.level == LevelId::World23);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("2-3", w.def().label);
    TEST_ASSERT_EQUAL_INT(2, w.def().world);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Athletic);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_INT(112, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(225, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(230, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().waterFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(0, w.def().flyingFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(26, w.def().flyingFrenzyStartX);
    TEST_ASSERT_EQUAL_INT(197, w.def().flyingFrenzyStopX);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(237, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(1, w.blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(35, w.coinCount);
    TEST_ASSERT_TRUE(w.blocks[0].kind == BlockKind::QuestionPower);
    TEST_ASSERT_EQUAL_UINT8(102, w.blocks[0].tx);
    TEST_ASSERT_EQUAL_UINT8(5, w.blocks[0].ty);

    // Start ground cols 0..6 and end ground cols 207..236 (rows 13..14);
    // open sky between (col 206 is before the col 206 alter takes effect).
    for (int x = 0; x <= 6; ++x) {
        TEST_ASSERT_TRUE(w.isCellSolid(x, 13));
        TEST_ASSERT_TRUE(w.isCellSolid(x, 14));
    }
    for (int x = 207; x <= 236; ++x) {
        TEST_ASSERT_TRUE(w.isCellSolid(x, 13));
        TEST_ASSERT_TRUE(w.isCellSolid(x, 14));
    }
    TEST_ASSERT_FALSE(w.isCellSolid(7, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(7, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(206, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(206, 14));

    // Tree ledges: solid green top row 13, non-solid brown shaft row 14
    // under the middle columns.
    const struct { uint8_t x, len; } kLedg[3] = {
        {8, 8}, {112, 8}, {192, 13},
    };
    for (const auto& l : kLedg) {
        for (int i = 0; i < l.len; ++i) {
            TEST_ASSERT_TRUE(w.isCellSolid(l.x + i, 13));
            if (i > 0 && i < l.len - 1) {
                TEST_ASSERT_FALSE(w.isCellSolid(l.x + i, 14));
            }
        }
    }
    // Bridges: non-solid railing row, solid deck row one below.
    const struct { uint8_t x, len, rail, deck; } kBr[8] = {
        {15, 16, 9, 10}, {100, 5, 8, 9}, {122, 3, 9, 10},
        {128, 15, 9, 10}, {147, 8, 11, 12}, {160, 8, 9, 10},
        {184, 9, 9, 10}, {32, 15, 9, 10},
    };
    for (const auto& b : kBr) {
        for (int i = 0; i < b.len; ++i) {
            TEST_ASSERT_FALSE(w.isCellSolid(b.x + i, b.rail));
            TEST_ASSERT_TRUE(w.isCellSolid(b.x + i, b.deck));
        }
    }
    // Hard-block pillars/steps, staircase and flagpole base.
    for (int y = 10; y <= 12; ++y) {
        TEST_ASSERT_TRUE(w.isCellSolid(13, y));
        TEST_ASSERT_TRUE(w.isCellSolid(14, y));
    }
    for (int y = 9; y <= 14; ++y) TEST_ASSERT_TRUE(w.isCellSolid(99, y));
    for (int y = 9; y <= 14; ++y) TEST_ASSERT_TRUE(w.isCellSolid(105, y));
    for (int y = 10; y <= 14; ++y) TEST_ASSERT_TRUE(w.isCellSolid(63, y));
    for (int y = 10; y <= 11; ++y) TEST_ASSERT_TRUE(w.isCellSolid(193, y));
    for (int x = 193; x <= 196; ++x) TEST_ASSERT_TRUE(w.isCellSolid(x, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(208, 12));
    for (int y = 4; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(216, y));
    TEST_ASSERT_FALSE(w.isCellSolid(216, 3));
    TEST_ASSERT_TRUE(w.isCellSolid(225, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(225, 6));
    // Decorative start/end castles are non-solid.
    TEST_ASSERT_FALSE(w.isCellSolid(2, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(232, 9));
    // The one power-up ? block is solid.
    TEST_ASSERT_TRUE(w.isCellSolid(102, 5));

    // 35 coins from the 13 SMB1 row_coins objects.
    bool coin369 = false, coin564 = false, coin1498 = false;
    bool coin1786 = false, coin1385 = false;
    for (int i = 0; i < w.coinCount; ++i) {
        const Coin& c = w.coins[i];
        TEST_ASSERT_EQUAL_UINT8(0, c.room);
        if (c.tx == 36 && c.ty == 5) coin369 = true;
        if (c.tx == 56 && c.ty == 6) coin564 = true;
        if (c.tx == 149 && c.ty == 8) coin1498 = true;
        if (c.tx == 178 && c.ty == 6) coin1786 = true;
        if (c.tx == 138 && c.ty == 5) coin1385 = true;
    }
    TEST_ASSERT_TRUE(coin369 && coin564 && coin1498 && coin1786 && coin1385);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World22) == LevelId::World23);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World23) == LevelId::World24);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World24) == LevelId::World31);
}

void test_world23_airborne_cheep_frenzy_stop_and_reset(void) {
    World f;
    f.debugStartInLevel(LevelId::World23);
    f.enemyCount = 0;
    stepN(f, 10);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);  // camera before col 26: no spawn

    // Stand on the first bridge deck (col 40, row 10): camera passes col 26.
    f.teleportPlayerFeet(40.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    f.player.onGround = true;
    f.debugStep(InputState{});  // camera catches up this tick
    TEST_ASSERT_TRUE(f.cameraX >= 26.0f * 16.0f);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.debugStep(InputState{});  // first spawn (then moves one tick)
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    const Enemy& e0 = f.enemies[0];
    TEST_ASSERT_TRUE(e0.type == EnemyType::CheepRed);
    TEST_ASSERT_TRUE(e0.spawned && e0.state == EnemyState::Walk);
    TEST_ASSERT_EQUAL_INT(14, e0.w);
    TEST_ASSERT_EQUAL_INT(14, e0.h);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             f.player.x + World::kFlyingFrenzyOffsets[0] -
                                 World::kCheepLeapSpeedX,
                             e0.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             World::kCheepLeapSpawnY - World::kCheepLeapSpeedUp +
                                 World::kCheepLeapGravity,
                             e0.y);
    TEST_ASSERT_FLOAT_WITHIN(0.001f,
                             -World::kCheepLeapSpeedUp + World::kCheepLeapGravity,
                             e0.vy);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -1.0f, e0.vx);

    // Second spawn after FlyCCTimerData[0] = 0x10 ticks, from the left.
    stepN(f, 15);
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    stepN(f, 1);
    TEST_ASSERT_EQUAL_INT(2, f.enemyCount);
    const Enemy& e1 = f.enemies[1];
    TEST_ASSERT_TRUE(e1.type == EnemyType::CheepRed);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             f.player.x - World::kFlyingFrenzyOffsets[1] +
                                 World::kCheepLeapSpeedX,
                             e1.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, e1.vx);

    // Third spawn after FlyCCTimerData[1] = 0x60 ticks; cap 3 active.
    stepN(f, 95);
    TEST_ASSERT_EQUAL_INT(2, f.enemyCount);
    stepN(f, 1);
    TEST_ASSERT_EQUAL_INT(3, f.enemyCount);
    const Enemy& e2 = f.enemies[2];
    TEST_ASSERT_TRUE(e2.type == EnemyType::CheepRed);
    stepN(f, 72);
    TEST_ASSERT_EQUAL_INT(3, f.enemyCount);  // fourth attempt blocked by cap

    // Hard Mode raises the airborne Cheep cap to 4.
    World h;
    h.debugSetHardMode(true);
    h.debugStartInLevel(LevelId::World23);
    h.enemyCount = 0;
    h.teleportPlayerFeet(40.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    h.player.onGround = true;
    h.debugStep(InputState{});
    stepN(h, 1);
    stepN(h, 16);
    stepN(h, 96);
    stepN(h, 32);
    TEST_ASSERT_EQUAL_INT(4, h.enemyCount);

    // Freeing a slot lets the next tick reuse it.
    f.enemies[0].state = EnemyState::Dead;
    f.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(3, f.enemyCount);
    TEST_ASSERT_TRUE(f.enemies[0].type == EnemyType::CheepRed);
    TEST_ASSERT_TRUE(f.enemies[0].spawned &&
                     f.enemies[0].state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             f.player.x - World::kFlyingFrenzyOffsets[3] +
                                 World::kCheepLeapSpeedX,
                             f.enemies[0].x);

    // Past the col 197 Stop_Frenzy camera page no new Cheeps spawn.
    f.teleportPlayerFeet(204.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    f.debugStep(InputState{});  // camera catches up past col 197
    TEST_ASSERT_TRUE(f.cameraX >= 197.0f * 16.0f);
    for (int i = 0; i < f.enemyCount; ++i) {
        f.enemies[i].state = EnemyState::Dead;
    }
    const int before = f.enemyCount;
    stepN(f, 120);
    TEST_ASSERT_EQUAL_INT(before, f.enemyCount);
    for (int i = 0; i < f.enemyCount; ++i) {
        TEST_ASSERT_FALSE(f.enemies[i].state == EnemyState::Walk);
    }

    // Re-entering the level resets the frenzy timer/state (fresh first
    // Cheep at the first offset).
    f.debugStartInLevel(LevelId::World23);
    f.enemyCount = 0;
    f.teleportPlayerFeet(40.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    f.player.onGround = true;
    f.debugStep(InputState{});
    f.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             f.player.x + World::kFlyingFrenzyOffsets[0] -
                                 World::kCheepLeapSpeedX,
                             f.enemies[0].x);
}

void test_world23_checkpoint_flagpole_and_world24_card(void) {
    // Before the col 112 checkpoint a death restarts at the level start.
    World a;
    a.debugStartInLevel(LevelId::World23);
    a.enemyCount = 0;
    a.hurtPlayerForTest();
    for (int i = 0; i < 300 && a.phase == Phase::Dying; ++i) {
        a.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(a.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, a.lives);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f * 16.0f + 2.0f, a.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, a.cameraX);

    // After the page-7 checkpoint (col 112) a death respawns at col 112 on
    // the second tree ledge.
    World w;
    w.debugStartInLevel(LevelId::World23);
    w.enemyCount = 0;
    w.teleportPlayerFeet(118.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.cameraX >= 112.0f * 16.0f);
    w.hurtPlayerForTest();
    for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 112.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 112.0f * 16.0f, w.cameraX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));

    // Flagpole clear at col 225; 2-3 advances to World 2-4 behind the WORLD
    // 2-4 card, keeping the hero's power form.
    World f;
    f.debugStartInLevel(LevelId::World23);
    f.enemyCount = 0;
    f.player.big = true;
    f.player.height = kPlayerBigHeight;
    f.player.x = 225.0f * 16.0f + 8.0f - static_cast<float>(f.player.width);
    f.player.y = 150.0f;
    f.player.onGround = false;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.phase == Phase::FlagSlide);
    int guard = 0;
    while (f.phase != Phase::LevelComplete && guard++ < 2000) {
        f.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(f.phase == Phase::LevelComplete);
    InputState start;
    start.start = true;
    f.debugStep(start);
    TEST_ASSERT_TRUE(f.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(f.cardLevel() == LevelId::World24);
    stepN(f, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(f.phase == Phase::Playing);
    TEST_ASSERT_TRUE(f.level == LevelId::World24);
    TEST_ASSERT_EQUAL_UINT8(0, f.room);
    TEST_ASSERT_TRUE(f.player.big);
}

void test_world24_layout_blocks_and_hazards(void) {
    World w;
    w.debugStartInLevel(LevelId::World24);
    TEST_ASSERT_TRUE(w.level == LevelId::World24);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("2-4", w.def().label);
    TEST_ASSERT_EQUAL_INT(2, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Castle);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Castle);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(160, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(98, w.def().flameSpawnX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().waterFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flyingFrenzyRoom);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(7, w.def().startFeetY);

    // Blocks: one power-up ? at (23,3); no hidden blocks, open coins are the
    // 6 tilemap coins, no placed enemies or trampolines.
    TEST_ASSERT_EQUAL_INT(1, w.blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(6, w.coinCount);
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(2, w.podobooCount);
    const int qi = w.findBlock(23, 3);
    TEST_ASSERT_TRUE(qi >= 0);
    TEST_ASSERT_TRUE(w.blocks[qi].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[qi].state == BlockState::Active);

    // 11 SMB1 EmptyBlocks are permanent hard terrain, not block entries.
    const int empty[11][2] = {
        {23, 7}, {43, 13}, {49, 9}, {55, 5}, {55, 13}, {61, 9},
        {67, 13}, {73, 9}, {82, 6}, {92, 10}, {103, 11},
    };
    for (const auto& e : empty) {
        TEST_ASSERT_EQUAL_INT(-1, w.findBlock(e[0], e[1]));
        TEST_ASSERT_TRUE(w.isCellSolid(e[0], e[1]));
    }

    // Terrain: 3-row ceiling, start stairs, stepping stones in the first
    // lava pool, corridor floor/bars, pit walls, bridge wall pillars.
    TEST_ASSERT_TRUE(w.isCellSolid(0, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(34, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(34, 4));
    TEST_ASSERT_TRUE(w.isCellSolid(82, 2));
    TEST_ASSERT_FALSE(w.isCellSolid(83, 2));
    TEST_ASSERT_FALSE(w.isCellSolid(0, 1));
    TEST_ASSERT_TRUE(w.isCellSolid(2, 7));      // spawn step
    TEST_ASSERT_TRUE(w.isCellSolid(0, 7));
    TEST_ASSERT_FALSE(w.isCellSolid(3, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(3, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(4, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(5, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(16, 10));   // first lava pool gap
    TEST_ASSERT_TRUE(w.isCellSolid(18, 9));     // pool stepping stones
    TEST_ASSERT_TRUE(w.isCellSolid(19, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(20, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(27, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(28, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(32, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(34, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(55, 5));     // hanging fire-bar pivot
    TEST_ASSERT_FALSE(w.isCellSolid(35, 6));
    TEST_ASSERT_TRUE(w.isCellSolid(37, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(48, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(49, 9));     // fire-bar pivot
    TEST_ASSERT_TRUE(w.isCellSolid(60, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(61, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(72, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(73, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(74, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(82, 6));     // hanging fire-bar pivot
    TEST_ASSERT_TRUE(w.isCellSolid(80, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(83, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(84, 10));   // pit before the lifts
    TEST_ASSERT_FALSE(w.isCellSolid(84, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(91, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(86, 5));    // rope is non-solid
    TEST_ASSERT_FALSE(w.isCellSolid(89, 10));   // rope under the right lift
    TEST_ASSERT_TRUE(w.isCellSolid(92, 10));    // fire-bar pivot
    TEST_ASSERT_TRUE(w.isCellSolid(92, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(98, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(99, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(99, 13));    // coin chamber floor row 13
    TEST_ASSERT_FALSE(w.isCellSolid(100, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(108, 10));   // pillar before the pit
    TEST_ASSERT_TRUE(w.isCellSolid(108, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(109, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(111, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(111, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(115, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(120, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(122, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(124, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(126, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(124, 13));   // recessed floor row 13
    TEST_ASSERT_TRUE(w.isCellSolid(127, 10));   // floor left of the bridge
    TEST_ASSERT_TRUE(w.isCellSolid(128, 10));   // bridge span
    TEST_ASSERT_TRUE(w.isCellSolid(135, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(140, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(135, 13));  // bridge lava
    TEST_ASSERT_FALSE(w.isCellSolid(135, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(141, 9));    // axe pillar
    TEST_ASSERT_FALSE(w.isCellSolid(141, 8));   // axe is not painted
    TEST_ASSERT_FALSE(w.isCellSolid(142, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(142, 3));    // hanging ledge rows 3..5
    TEST_ASSERT_TRUE(w.isCellSolid(142, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(159, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(153, 11));  // retainer cells stripped
    TEST_ASSERT_FALSE(w.isCellSolid(153, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(153, 13));   // retainer floor brick

    // Lava pools (4): the first pool top row kills like a pit.
    TEST_ASSERT_EQUAL_INT(4, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(16, w.lava[0].tx);
    TEST_ASSERT_EQUAL_INT(13, w.lava[0].ty);
    TEST_ASSERT_EQUAL_INT(16, w.lava[0].w);
    TEST_ASSERT_EQUAL_INT(2, w.lava[0].h);
    TEST_ASSERT_EQUAL_INT(109, w.lava[1].tx);
    TEST_ASSERT_EQUAL_INT(2, w.lava[1].w);
    TEST_ASSERT_EQUAL_INT(113, w.lava[2].tx);
    TEST_ASSERT_EQUAL_INT(2, w.lava[2].w);
    TEST_ASSERT_EQUAL_INT(128, w.lava[3].tx);
    TEST_ASSERT_EQUAL_INT(13, w.lava[3].w);
    {
        World lv;
        lv.debugStartInLevel(LevelId::World24);
        lv.fireBarCount = 0;
        lv.podobooCount = 0;
        lv.teleportPlayerFeet(20.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        lv.player.onGround = false;
        lv.debugStep(InputState{});
        TEST_ASSERT_TRUE(lv.phase == Phase::Dying);
    }

    // Podoboos (2): both over the first pool, lava surface row 13.
    TEST_ASSERT_EQUAL_INT(16, w.podoboos[0].tx);
    TEST_ASSERT_EQUAL_INT(13, w.podoboos[0].ty);
    TEST_ASSERT_EQUAL_INT(30, w.podoboos[1].tx);
    TEST_ASSERT_EQUAL_INT(13, w.podoboos[1].ty);

    // Fire bars: 6 short (6 balls) slow bars; 5 ccw ($1d) and 1 cw ($1b).
    TEST_ASSERT_EQUAL_INT(6, w.fireBarCount);
    const int bars[6][3] = {
        {49, 9, -1}, {55, 5, -1}, {61, 9, -1},
        {73, 9, -1}, {82, 6, -1}, {92, 10, 1},
    };
    for (int i = 0; i < 6; ++i) {
        TEST_ASSERT_EQUAL_INT(6, World::fireBarBallCount(w.fireBars[i].length));
        TEST_ASSERT_EQUAL_UINT8(World::kFireBarSpeedSlow, w.fireBars[i].speed);
        TEST_ASSERT_EQUAL_INT(bars[i][0], w.fireBars[i].tx);
        TEST_ASSERT_EQUAL_INT(bars[i][1], w.fireBars[i].ty);
        TEST_ASSERT_EQUAL_INT(bars[i][2], w.fireBars[i].dir);
    }

    // Lifts: two 2-tile vertical lifts (up at 85, down at 88, rows 1..13)
    // and the horizontal lift at (138,6) with the [135..138] window.
    TEST_ASSERT_EQUAL_INT(3, w.platformCount);
    const Platform& up = w.platforms[0];
    TEST_ASSERT_TRUE(up.kind == PlatformKind::Vertical);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 85.0f * 16.0f + 8.0f, up.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f, up.y);
    TEST_ASSERT_EQUAL_INT(32, up.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, up.minY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, up.maxY);
    TEST_ASSERT_TRUE(up.dir < 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, up.speed);
    // Centred on the rope at col 86 (the rope line sits at x 86*16 + 8).
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 86.0f * 16.0f + 8.0f,
                             up.x + static_cast<float>(up.w) * 0.5f);
    const Platform& dn = w.platforms[1];
    TEST_ASSERT_TRUE(dn.kind == PlatformKind::Vertical);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 88.0f * 16.0f + 8.0f, dn.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f, dn.y);
    TEST_ASSERT_EQUAL_INT(32, dn.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, dn.minY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, dn.maxY);
    TEST_ASSERT_TRUE(dn.dir > 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, dn.speed);
    // Centred on the rope at col 89 (x 89*16 + 8).
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 89.0f * 16.0f + 8.0f,
                             dn.x + static_cast<float>(dn.w) * 0.5f);
    const Platform& p = w.platforms[2];
    TEST_ASSERT_TRUE(p.kind == PlatformKind::Horizontal);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, p.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, p.y);
    TEST_ASSERT_EQUAL_INT(32, p.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, p.minX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, p.maxX);
    TEST_ASSERT_TRUE(p.dir < 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, p.speed);

    // Boss room: fake Bowser (world 2 -> Green Koopa), bridge, axe, flames.
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_FALSE(w.boss.real);
    TEST_ASSERT_EQUAL_UINT8(2, w.boss.fakeKind);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, w.boss.originX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f - 32.0f, w.boss.y);
    TEST_ASSERT_TRUE(w.axe.present);
    TEST_ASSERT_EQUAL_INT(141, w.axe.tx);
    TEST_ASSERT_EQUAL_INT(8, w.axe.ty);
    TEST_ASSERT_TRUE(w.bridge.present);
    TEST_ASSERT_EQUAL_UINT8(128, w.bridge.x);
    TEST_ASSERT_EQUAL_UINT8(10, w.bridge.y);
    TEST_ASSERT_EQUAL_UINT8(13, w.bridge.width);

    // 6 open coins: two rows of three at cols 102..104, rows 8 and 12.
    const int coinCells[6][2] = {
        {102, 8}, {103, 8}, {104, 8}, {102, 12}, {103, 12}, {104, 12},
    };
    for (const auto& cc : coinCells) {
        bool found = false;
        for (int i = 0; i < w.coinCount; ++i) {
            if (w.coins[i].tx == cc[0] && w.coins[i].ty == cc[1]) {
                found = true;
            }
        }
        TEST_ASSERT_TRUE(found);
    }
}

void test_world24_lifts_move_wrap_and_carry(void) {
    World w;
    w.debugStartInLevel(LevelId::World24);
    w.fireBarCount = 0;
    w.podobooCount = 0;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f - 0.5f, w.platforms[0].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f + 0.5f, w.platforms[1].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f - 0.5f, w.platforms[2].x);

    // Vertical up lift: 9 tiles to minRow (row 1) at 0.5 px/tick = 288
    // ticks, then wraps to maxRow (row 13).
    World q;
    q.debugStartInLevel(LevelId::World24);
    q.fireBarCount = 0;
    q.podobooCount = 0;
    stepN(q, 288);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, q.platforms[0].y);
    q.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, q.platforms[0].y);

    // Vertical down lift: 3 tiles to maxRow (row 13) = 96 ticks, then wraps
    // to minRow (row 1).
    World d;
    d.debugStartInLevel(LevelId::World24);
    d.fireBarCount = 0;
    d.podobooCount = 0;
    stepN(d, 96);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, d.platforms[1].y);
    d.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, d.platforms[1].y);

    // Horizontal lift wraps from minX to maxX after 96 ticks.
    World h;
    h.debugStartInLevel(LevelId::World24);
    h.fireBarCount = 0;
    h.podobooCount = 0;
    stepN(h, 96);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, h.platforms[2].x);
    h.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, h.platforms[2].x);

    // Standing on the up lift carries the hero upward with it.
    World c;
    c.debugStartInLevel(LevelId::World24);
    c.fireBarCount = 0;
    c.podobooCount = 0;
    c.player.starTicks = 30000;
    const float py = c.platforms[0].y;
    c.teleportPlayerFeet(c.platforms[0].x + 16.0f, py);
    c.player.onGround = true;
    const float startY = c.player.y;
    stepN(c, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startY - 2.0f, c.player.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, py - 2.0f, c.platforms[0].y);
}

void test_world24_flame_stream_boss_axe_and_title_flow(void) {
    World w;
    w.debugStartInLevel(LevelId::World24);
    w.fireBarCount = 0;                 // isolate from fire-bar contact
    w.podobooCount = 0;
    w.player.starTicks = 30000;         // flames pass over the test hero

    // Start screen: Bowser sleeps (no patrol/jump/breath) and no stream yet.
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_FALSE(w.bossAwake());
    TEST_ASSERT_FALSE(w.flameStreamArmed());
    const float bossX0 = w.boss.x;
    const float bossY0 = w.boss.y;
    stepN(w, 60);
    TEST_ASSERT_FALSE(w.bossAwake());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, bossX0, w.boss.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, bossY0, w.boss.y);
    for (const auto& f : w.flames) TEST_ASSERT_FALSE(f.active);

    // Camera reaches col 80 (x 1280): the $15 frenzy at col 98 arms and the
    // first flame spawns 32 px past the right screen edge at row 144.
    w.teleportPlayerFeet(100.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});          // camera catches up
    TEST_ASSERT_TRUE(w.cameraX >= 1280.0f);
    TEST_ASSERT_FALSE(w.bossAwake());
    w.debugStep(InputState{});          // arms and fires the first flame
    TEST_ASSERT_TRUE(w.flameStreamArmed());
    TEST_ASSERT_FALSE(w.bossAwake());
    const float spawnX = w.cameraX + 240.0f + World::kFlameEdgeOffset;
    Flame* first = nullptr;
    for (auto& f : w.flames) {
        if (f.active) first = &f;
    }
    TEST_ASSERT_TRUE(first != nullptr);
    TEST_ASSERT_EQUAL_INT(144, first->targetY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, spawnX - 2.0f, first->x);

    // Camera reaches Bowser (col 117+, x 1872): he wakes and the stream
    // stops.
    w.teleportPlayerFeet(131.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});          // camera catches up at end of tick
    TEST_ASSERT_FALSE(w.bossAwake());
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.bossAwake());
    TEST_ASSERT_FALSE(w.flameStreamArmed());

    // Touch the axe on the pillar (feet row 9): bridge collapse starts.
    World a;
    a.debugStartInLevel(LevelId::World24);
    a.fireBarCount = 0;
    a.podobooCount = 0;
    a.player.starTicks = 30000;
    a.teleportPlayerFeet(141.0f * 16.0f + 2.0f, 9.0f * 16.0f);
    a.player.onGround = true;
    a.debugStep(InputState{});
    TEST_ASSERT_TRUE(a.axe.collected);
    TEST_ASSERT_TRUE(a.phase == Phase::CastleVictory);
    TEST_ASSERT_TRUE(a.bridge.present);
    TEST_ASSERT_EQUAL_UINT8(13, a.bridge.width);

    // One tile every 4 ticks from the right end (col 140 first).
    stepN(a, World::kBridgeCollapseTicks);
    TEST_ASSERT_EQUAL_UINT8(1, a.bridge.removed);
    TEST_ASSERT_FALSE(a.isBridgeSolid(140, 10));
    TEST_ASSERT_TRUE(a.isBridgeSolid(139, 10));

    int guard = 0;
    while (a.phase == Phase::CastleVictory && guard++ < 600) {
        a.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(a.phase == Phase::CastleMessage);
    TEST_ASSERT_FALSE(a.castleEnding());
    TEST_ASSERT_EQUAL_UINT8(13, a.bridge.removed);
    TEST_ASSERT_FALSE(a.boss.active);
    TEST_ASSERT_FALSE(a.isCellSolid(130, 10));   // bridge gone mid-span

    // Retainer lines: 3 stages of 48 ticks each. World 2-4's message moves
    // on to World 3-1 behind the WORLD 3-1 card, keeping the hero's power
    // form.
    a.player.big = true;
    a.player.height = kPlayerBigHeight;
    TEST_ASSERT_EQUAL_UINT8(0, a.castleMessageStage());
    TEST_ASSERT_EQUAL_STRING("THANK YOU MARIO!", World::castleMessageLine(false, 0));
    stepN(a, World::kCastleMessageTicks);
    TEST_ASSERT_EQUAL_UINT8(1, a.castleMessageStage());
    stepN(a, World::kCastleMessageTicks);
    TEST_ASSERT_EQUAL_UINT8(2, a.castleMessageStage());
    stepN(a, World::kCastleMessageTicks);
    TEST_ASSERT_TRUE(a.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(a.cardLevel() == LevelId::World31);
    stepN(a, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(a.phase == Phase::Playing);
    TEST_ASSERT_TRUE(a.level == LevelId::World31);
    TEST_ASSERT_EQUAL_UINT8(0, a.room);
    TEST_ASSERT_TRUE(a.player.big);
}

void test_world31_layout_blocks_and_rooms(void) {
    World w;
    w.debugStartInLevel(LevelId::World31);
    TEST_ASSERT_TRUE(w.level == LevelId::World31);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("3-1", w.def().label);
    TEST_ASSERT_EQUAL_INT(3, w.def().world);
    TEST_ASSERT_EQUAL_INT(3, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(210, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(96, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(200, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(204, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_INT(1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(160, w.def().coinHeavenExitX);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);

    // Def: 89 blocks total = 9 ? blocks (3 power) + 45 bricks (42 plain +
    // star/vine/ten-coin) + 35 bonus-room bricks (1 power). Blocks load per
    // room, so the main room holds its 54 blocks plus the 1 hidden 1-up.
    TEST_ASSERT_EQUAL_INT(89, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(55, w.blockCount);
    int qCoin = 0, qPower = 0, brick = 0, tenCoin = 0, star = 0, vine = 0;
    int powerBrick = 0, hiddenUp2 = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        switch (w.blocks[i].kind) {
            case BlockKind::QuestionCoin: ++qCoin; break;
            case BlockKind::QuestionPower: ++qPower; break;
            case BlockKind::Brick: ++brick; break;
            case BlockKind::TenCoinBrick: ++tenCoin; break;
            case BlockKind::StarBrick: ++star; break;
            case BlockKind::VineBrick: ++vine; break;
            case BlockKind::PowerBrick: ++powerBrick; break;
            case BlockKind::HiddenOneUp: ++hiddenUp2; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(6, qCoin);
    TEST_ASSERT_EQUAL_INT(3, qPower);
    TEST_ASSERT_EQUAL_INT(42, brick);
    TEST_ASSERT_EQUAL_INT(1, tenCoin);
    TEST_ASSERT_EQUAL_INT(1, star);
    TEST_ASSERT_EQUAL_INT(1, vine);
    TEST_ASSERT_EQUAL_INT(0, powerBrick);
    TEST_ASSERT_EQUAL_INT(1, hiddenUp2);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(22, 8)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(117, 5)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(156, 9)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(16, 9)].kind == BlockKind::QuestionCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(151, 5)].kind == BlockKind::QuestionCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(90, 5)].kind == BlockKind::StarBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(131, 5)].kind == BlockKind::VineBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(167, 9)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_EQUAL_INT(1, w.def().hiddenBlockCount);
    const int hi = w.findBlock(82, 5);
    TEST_ASSERT_TRUE(hi >= 0);
    TEST_ASSERT_TRUE(w.blocks[hi].kind == BlockKind::HiddenOneUp);
    const uint8_t* r0 = w.def().rooms[0].solid;
    TEST_ASSERT_EQUAL_UINT8(0, r0[5 * 210 + 82]);

    // Coins: 12 in the bonus room + 52 in Coin Heaven = 64; none in main.
    TEST_ASSERT_EQUAL_INT(64, w.coinCount);
    int mainCoins = 0, cloudCoins = 0, bonusCoins = 0;
    bool heavenStart = false, heavenEnd = false, bonusCoin = false;
    for (int i = 0; i < w.coinCount; ++i) {
        const Coin& c = w.coins[i];
        if (c.room == 0) ++mainCoins;
        else if (c.room == 1) {
            ++cloudCoins;
            if (c.tx == 15 && c.ty == 6) heavenStart = true;
            if (c.tx == 87 && c.ty == 11) heavenEnd = true;
        } else if (c.room == 2) {
            ++bonusCoins;
            if (c.tx == 7 && c.ty == 3) bonusCoin = true;
        }
    }
    TEST_ASSERT_EQUAL_INT(0, mainCoins);
    TEST_ASSERT_EQUAL_INT(52, cloudCoins);
    TEST_ASSERT_EQUAL_INT(12, bonusCoins);
    TEST_ASSERT_TRUE(heavenStart && heavenEnd && bonusCoin);

    // Jumping board at (126,11); the main room has no platforms (the Coin
    // Heaven RightPlatform lives in room 1).
    TEST_ASSERT_EQUAL_INT(1, w.trampolineCount);
    TEST_ASSERT_EQUAL_UINT8(126, w.trampolines[0].tx);
    TEST_ASSERT_EQUAL_UINT8(11, w.trampolines[0].ty);
    TEST_ASSERT_EQUAL_INT(0, w.platformCount);

    // Main terrain: ground rows 13-14 except holes and the water pools;
    // bridge deck row 9; pillars; staircases (cap 8); pipes; flagpole.
    const int holeCols[] = {45, 46, 47, 128, 129, 130, 131, 142, 143, 177, 178, 179};
    for (int x : holeCols) {
        TEST_ASSERT_FALSE(w.isCellSolid(x, 13));
        TEST_ASSERT_FALSE(w.isCellSolid(x, 14));
    }
    const int waterCols[] = {77, 84, 86, 87};
    for (int x : waterCols) {
        TEST_ASSERT_FALSE(w.isCellSolid(x, 13));
        TEST_ASSERT_FALSE(w.isCellSolid(x, 14));
    }
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(44, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(48, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(209, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(77, 9));     // bridge deck
    TEST_ASSERT_TRUE(w.isCellSolid(84, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(77, 8));    // bridge rail
    TEST_ASSERT_TRUE(w.isCellSolid(85, 12));    // water pillar
    TEST_ASSERT_TRUE(w.isCellSolid(88, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(89, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(174, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(175, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(73, 12));    // staircase 73..76
    TEST_ASSERT_TRUE(w.isCellSolid(76, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(136, 12));   // staircase 136..141
    TEST_ASSERT_TRUE(w.isCellSolid(141, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(183, 12));   // staircase 183..191
    TEST_ASSERT_TRUE(w.isCellSolid(190, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(191, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(190, 4));   // capped at 8
    TEST_ASSERT_FALSE(w.isCellSolid(192, 5));   // flat run to the flagpole
    TEST_ASSERT_TRUE(w.isCellSolid(200, 12));   // flagpole base is the only post
    TEST_ASSERT_TRUE(w.isCellSolid(32, 10));    // pipes
    TEST_ASSERT_TRUE(w.isCellSolid(33, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(38, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(39, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(57, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(67, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(103, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(200, 2));   // flagpole ball
    for (int x = 0; x < 5; ++x) TEST_ASSERT_FALSE(w.isCellSolid(x, 9));
    for (int x = 204; x <= 208; ++x) TEST_ASSERT_FALSE(w.isCellSolid(x, 9));

    // Enemies: 14 Goombas, 7 green Koopas, 5 green Paratroopas, 2 Hammer
    // Bros, 5 Piranha Plants = 33 entries.
    TEST_ASSERT_EQUAL_INT(33, w.enemyCount);
    int goombas = 0, koopas = 0, paratroopas = 0, hammers = 0, piranhas = 0;
    auto has = [&](uint8_t x, uint8_t feetRow, EnemyType type, uint8_t group) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == feetRow &&
                e.type == type && e.spawnGroup == group) {
                return true;
            }
        }
        return false;
    };
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        TEST_ASSERT_EQUAL_UINT8(0, e.spawnRoom);
        if (e.type == EnemyType::Goomba) ++goombas;
        else if (e.type == EnemyType::Koopa) ++koopas;
        else if (e.type == EnemyType::ParatroopaGreen) ++paratroopas;
        else if (e.type == EnemyType::HammerBro) ++hammers;
        else if (e.type == EnemyType::PiranhaPlant) ++piranhas;
        else TEST_FAIL_MESSAGE("3-1 unexpected enemy type");
    }
    TEST_ASSERT_EQUAL_INT(14, goombas);
    TEST_ASSERT_EQUAL_INT(7, koopas);
    TEST_ASSERT_EQUAL_INT(5, paratroopas);
    TEST_ASSERT_EQUAL_INT(2, hammers);
    TEST_ASSERT_EQUAL_INT(5, piranhas);
    TEST_ASSERT_TRUE(has(25, 13, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(has(28, 12, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(has(37, 13, EnemyType::Goomba, 0));
    TEST_ASSERT_TRUE(has(65, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(113, 9, EnemyType::HammerBro, 0));
    TEST_ASSERT_TRUE(has(116, 13, EnemyType::HammerBro, 0));
    TEST_ASSERT_TRUE(has(139, 9, EnemyType::Goomba, 0));
    TEST_ASSERT_TRUE(has(140, 8, EnemyType::Goomba, 0));
    TEST_ASSERT_TRUE(has(152, 5, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(170, 8, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(191, 5, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(56, 13, EnemyType::Goomba, 3));
    TEST_ASSERT_TRUE(has(85, 9, EnemyType::Goomba, 2));
    TEST_ASSERT_TRUE(has(97, 13, EnemyType::Goomba, 2));
    TEST_ASSERT_TRUE(has(157, 13, EnemyType::Goomba, 3));
    TEST_ASSERT_TRUE(has(32, 10, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(has(38, 9, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(has(67, 11, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(has(103, 9, EnemyType::PiranhaPlant, 0));

    // Coin Heaven (room 1): 96x15 night sub-room, cloud floor row 13 cols
    // 0..3 / 5..82 (hole col 4), 12 solid cloud blocks, no enemies.
    {
        World c;
        c.debugStartInRoom(LevelId::World31, 1);
        TEST_ASSERT_EQUAL_UINT8(1, c.room);
        TEST_ASSERT_TRUE(c.inCoinHeaven());
        TEST_ASSERT_TRUE(c.roomDef().theme == RoomTheme::Night);
        TEST_ASSERT_TRUE(c.roomDef().subRoom);
        TEST_ASSERT_EQUAL_INT(96, c.mapWidth());
        TEST_ASSERT_EQUAL_INT(15, c.mapHeight());
        const uint8_t* cloud = c.def().rooms[1].solid;
        for (int x = 0; x < 96; ++x) {
            const bool floor = (x <= 3) || (x >= 5 && x <= 82);
            TEST_ASSERT_EQUAL_UINT8(floor ? 1 : 0, cloud[13 * 96 + x]);
            TEST_ASSERT_EQUAL_UINT8(0, cloud[14 * 96 + x]);
        }
        TEST_ASSERT_FALSE(c.isCellSolid(4, 13));
        TEST_ASSERT_TRUE(c.isCellSolid(82, 13));
        TEST_ASSERT_FALSE(c.isCellSolid(83, 13));
        const int blocks[3][2] = {{32, 8}, {51, 7}, {79, 6}};
        for (const auto& b : blocks) TEST_ASSERT_TRUE(c.isCellSolid(b[0], b[1]));
        TEST_ASSERT_EQUAL_INT(0, c.enemyCount);
        TEST_ASSERT_EQUAL_INT(1, c.platformCount);
        const Platform& p = c.platforms[0];
        TEST_ASSERT_TRUE(p.kind == PlatformKind::Right);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f * 16.0f, p.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f, p.y);
        TEST_ASSERT_EQUAL_INT(48, p.w);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, p.speed);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f, p.maxX);
        TEST_ASSERT_EQUAL_INT(64, c.coinCount);
    }

    // Underground bonus (room 2): 16x15; 35 bricks (34 + power at (5,5)),
    // floor rows 13-14, wall col 0 rows 2..12, exit pipe cells.
    {
        World u;
        u.debugStartInRoom(LevelId::World31, 2);
        TEST_ASSERT_EQUAL_UINT8(2, u.room);
        TEST_ASSERT_TRUE(u.roomDef().theme == RoomTheme::Underground);
        TEST_ASSERT_TRUE(u.roomDef().subRoom);
        TEST_ASSERT_EQUAL_INT(16, u.mapWidth());
        TEST_ASSERT_EQUAL_INT(15, u.mapHeight());
        TEST_ASSERT_EQUAL_INT(35, u.blockCount);
        TEST_ASSERT_TRUE(u.blocks[u.findBlock(5, 5)].kind == BlockKind::PowerBrick);
        int plain = 0;
        for (int i = 0; i < u.blockCount; ++i) {
            if (u.blocks[i].kind == BlockKind::Brick) ++plain;
        }
        TEST_ASSERT_EQUAL_INT(34, plain);
        const uint8_t* sol = u.def().rooms[2].solid;
        for (int y = 2; y <= 12; ++y) TEST_ASSERT_TRUE(sol[y * 16 + 0] == 1);
        for (int x = 0; x < 16; ++x) {
            TEST_ASSERT_TRUE(sol[13 * 16 + x] == 1);
            TEST_ASSERT_TRUE(sol[14 * 16 + x] == 1);
        }
        for (int y = 11; y <= 12; ++y) {
            for (int x = 13; x <= 15; ++x) TEST_ASSERT_TRUE(sol[y * 16 + x] == 1);
        }
        for (int y = 2; y <= 10; ++y) TEST_ASSERT_TRUE(sol[y * 16 + 15] == 1);
        TEST_ASSERT_EQUAL_INT(0, u.enemyCount);
    }
}

void test_world31_warps_beanstalk_and_checkpoint(void) {
    World w;
    w.debugStartInLevel(LevelId::World31);
    w.enemyCount = 0;  // isolate from the pipe piranhas
    const uint8_t rev0 = w.levelRevision;

    // Stand on the main warp pipe (cols 38..39, top row 9) and press Down.
    w.teleportPlayerFeet(38.0f * 16.0f + 16.0f -
                             static_cast<float>(w.player.width) * 0.5f,
                         9.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeDown);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(2, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.levelRevision != rev0);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Underground);
    TEST_ASSERT_TRUE(w.roomDef().subRoom);
    TEST_ASSERT_EQUAL_INT(35, w.blockCount);

    // Walk right into the exit pipe mouth (local col 13, rows 11..12):
    // emerge on the main return pipe (cols 67..68, top row 11).
    w.teleportPlayerFeet(13.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         13.0f * 16.0f);
    w.player.x = 13.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f;
    w.player.onGround = true;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             68.0f * 16.0f - static_cast<float>(w.player.width) * 0.5f,
                             w.player.x);
    TEST_ASSERT_EQUAL_INT(55, w.blockCount);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Overworld);

    // Vine brick at (131,5) -> Coin Heaven (room 1); falling off the cloud
    // exits at SMB1 page 10: col 160 + 40 px in the main room.
    const int bi = w.findBlock(131, 5);
    TEST_ASSERT_TRUE(bi >= 0);
    TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::VineBrick);
    w.bumpBlockAt(131, 5);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Used);
    TEST_ASSERT_EQUAL_INT(1, w.vineCount);
    TEST_ASSERT_EQUAL_UINT8(131, w.vines[0].tx);
    TEST_ASSERT_EQUAL_UINT8(5, w.vines[0].blockTy);
    w.vines[0].height = w.vines[0].targetHeight;
    const float cx = 131.0f * 16.0f + 8.0f -
                     static_cast<float>(w.player.width) * 0.5f;
    w.teleportPlayerFeet(cx, 5.0f * 16.0f);
    w.player.onGround = true;
    InputState up;
    up.up = true;
    int guard = 0;
    while (w.room == 0 && guard++ < 500) w.debugStep(up);
    TEST_ASSERT_TRUE(guard < 500);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.inCoinHeaven());
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Night);
    TEST_ASSERT_TRUE(w.roomDef().subRoom);
    TEST_ASSERT_EQUAL_INT(96, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(1, w.platformCount);
    TEST_ASSERT_TRUE(w.platforms[0].kind == PlatformKind::Right);

    w.player.y = World::kCoinHeavenExitY + 1.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_FALSE(w.inCoinHeaven());
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 160.0f * 16.0f + 40.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 160.0f * 16.0f, w.cameraX);
    TEST_ASSERT_EQUAL_INT(1, w.vineCount);
    TEST_ASSERT_EQUAL_INT(55, w.blockCount);

    // Checkpoint page 6 (col 96): respawn there after a death.
    World c;
    c.debugStartInLevel(LevelId::World31);
    c.enemyCount = 0;
    c.teleportPlayerFeet(110.0f * 16.0f, 13.0f * 16.0f);
    c.player.onGround = true;
    c.debugStep(InputState{});
    TEST_ASSERT_TRUE(c.cameraX >= 96.0f * 16.0f);
    c.hurtPlayerForTest();
    for (int i = 0; i < 300 && c.phase == Phase::Dying; ++i) {
        c.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(c.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, c.lives);
    TEST_ASSERT_EQUAL_UINT8(0, c.room);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f + 2.0f, c.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f, c.cameraX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             c.player.y + static_cast<float>(c.player.height));
}

void test_world31_flagpole_advances_to_world32(void) {
    World w;
    w.debugStartInLevel(LevelId::World31);
    w.enemyCount = 0;
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    w.player.x = 200.0f * 16.0f + 8.0f - static_cast<float>(w.player.width);
    w.player.y = 150.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::FlagSlide);
    int guard = 0;
    while (w.phase != Phase::LevelComplete && guard++ < 2000) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::LevelComplete);
    InputState start;
    start.start = true;
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World32);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World32);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.player.big);
}

void test_world32_layout_enemies_and_flow(void) {
    World w;
    w.debugStartInLevel(LevelId::World32);
    TEST_ASSERT_TRUE(w.level == LevelId::World32);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("3-2", w.def().label);
    TEST_ASSERT_EQUAL_INT(3, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Night);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(219, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(96, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(209, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(213, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);

    // 4 blocks: power ? at (60,6); Starman (77,5); ten-coin (77,9); plain
    // brick (126,6). 7 open coins.
    TEST_ASSERT_EQUAL_INT(4, w.blockCount);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(60, 6)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(77, 5)].kind == BlockKind::StarBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(77, 9)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(126, 6)].kind == BlockKind::Brick);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(7, w.coinCount);
    const int coinCells[7][2] = {
        {55, 9}, {56, 9}, {57, 9}, {168, 6}, {169, 6}, {170, 6}, {171, 6},
    };
    for (const auto& cc : coinCells) {
        bool found = false;
        for (int i = 0; i < w.coinCount; ++i) {
            if (w.coins[i].tx == cc[0] && w.coins[i].ty == cc[1]) found = true;
        }
        TEST_ASSERT_TRUE(found);
    }

    // Enemies: 15 Goombas, 19 green Koopas, 1 green Paratroopa, 1 Piranha
    // Plant = 36 entries (fits the kMaxEnemies budget).
    TEST_ASSERT_EQUAL_INT(36, w.enemyCount);
    int goombas = 0, koopas = 0, paratroopas = 0, piranhas = 0;
    auto has = [&](uint8_t x, uint8_t feetRow, EnemyType type, uint8_t group) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == feetRow &&
                e.type == type && e.spawnGroup == group) {
                return true;
            }
        }
        return false;
    };
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        TEST_ASSERT_EQUAL_UINT8(0, e.spawnRoom);
        if (e.type == EnemyType::Goomba) ++goombas;
        else if (e.type == EnemyType::Koopa) ++koopas;
        else if (e.type == EnemyType::ParatroopaGreen) ++paratroopas;
        else if (e.type == EnemyType::PiranhaPlant) ++piranhas;
        else TEST_FAIL_MESSAGE("3-2 unexpected enemy type");
    }
    TEST_ASSERT_EQUAL_INT(15, goombas);
    TEST_ASSERT_EQUAL_INT(19, koopas);
    TEST_ASSERT_EQUAL_INT(1, paratroopas);
    TEST_ASSERT_EQUAL_INT(1, piranhas);
    TEST_ASSERT_TRUE(has(17, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(92, 13, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(has(27, 13, EnemyType::Goomba, 3));
    TEST_ASSERT_TRUE(has(74, 13, EnemyType::Goomba, 2));
    TEST_ASSERT_TRUE(has(36, 13, EnemyType::Koopa, 3));
    TEST_ASSERT_TRUE(has(46, 13, EnemyType::Koopa, 2));
    TEST_ASSERT_TRUE(has(169, 10, EnemyType::PiranhaPlant, 0));

    // Terrain: ground rows 13-14 except the 3 pits; stone pillars; pipe;
    // staircase (cap 8); flagpole; castles.
    const int pitCols[] = {80, 81, 123, 124, 128, 129};
    for (int x : pitCols) {
        TEST_ASSERT_FALSE(w.isCellSolid(x, 13));
        TEST_ASSERT_FALSE(w.isCellSolid(x, 14));
    }
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(79, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(82, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(218, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(49, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(60, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(60, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(75, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(79, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(126, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(126, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(169, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(170, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(192, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(199, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(200, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(200, 4));
    TEST_ASSERT_TRUE(w.isCellSolid(209, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(209, 2));
    for (int x = 0; x <= 4; ++x) TEST_ASSERT_FALSE(w.isCellSolid(x, 9));
    for (int x = 213; x <= 217; ++x) TEST_ASSERT_FALSE(w.isCellSolid(x, 9));

    // Flagpole clear -> WORLD 3-3 card.
    w.enemyCount = 0;
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    w.player.x = 209.0f * 16.0f + 8.0f - static_cast<float>(w.player.width);
    w.player.y = 150.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::FlagSlide);
    int guard = 0;
    while (w.phase != Phase::LevelComplete && guard++ < 2000) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::LevelComplete);
    InputState start;
    start.start = true;
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World33);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World33);
    TEST_ASSERT_TRUE(w.player.big);
}

void test_world33_layout_enemies_and_platforms(void) {
    World w;
    w.debugStartInLevel(LevelId::World33);
    TEST_ASSERT_TRUE(w.level == LevelId::World33);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("3-3", w.def().label);
    TEST_ASSERT_EQUAL_INT(3, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Night);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(163, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(65, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(151, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(156, w.def().castleX);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);

    // One power-up ? at (49,3); 22 open coins; 7 enemies.
    TEST_ASSERT_EQUAL_INT(1, w.blockCount);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(49, 3)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(22, w.coinCount);
    const int coinCells[4][2] = {{31, 12}, {56, 2}, {81, 5}, {109, 6}};
    for (const auto& cc : coinCells) {
        bool found = false;
        for (int i = 0; i < w.coinCount; ++i) {
            if (w.coins[i].tx == cc[0] && w.coins[i].ty == cc[1]) found = true;
        }
        TEST_ASSERT_TRUE(found);
    }
    TEST_ASSERT_EQUAL_INT(7, w.enemyCount);
    int goombas = 0, redKoopas = 0, redParas = 0;
    auto has = [&](uint8_t x, uint8_t feetRow, EnemyType type) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == feetRow && e.type == type) {
                return true;
            }
        }
        return false;
    };
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        if (e.type == EnemyType::Goomba) ++goombas;
        else if (e.type == EnemyType::RedKoopa) ++redKoopas;
        else if (e.type == EnemyType::ParatroopaRed) ++redParas;
        else TEST_FAIL_MESSAGE("3-3 unexpected enemy type");
    }
    TEST_ASSERT_EQUAL_INT(1, goombas);
    TEST_ASSERT_EQUAL_INT(5, redKoopas);
    TEST_ASSERT_EQUAL_INT(1, redParas);
    TEST_ASSERT_TRUE(has(26, 7, EnemyType::Goomba));
    TEST_ASSERT_TRUE(has(52, 7, EnemyType::RedKoopa));
    TEST_ASSERT_TRUE(has(54, 11, EnemyType::RedKoopa));
    TEST_ASSERT_TRUE(has(73, 13, EnemyType::RedKoopa));
    TEST_ASSERT_TRUE(has(114, 6, EnemyType::ParatroopaRed));
    TEST_ASSERT_TRUE(has(124, 10, EnemyType::RedKoopa));
    TEST_ASSERT_TRUE(has(126, 10, EnemyType::RedKoopa));

    // Terrain: start ground cols 0..15, end ground cols 144..162, open sky
    // between; tree ledges with tall shafts; flagpole; castles.
    for (int x = 0; x <= 15; ++x) {
        TEST_ASSERT_TRUE(w.isCellSolid(x, 13));
        TEST_ASSERT_TRUE(w.isCellSolid(x, 14));
    }
    for (int x = 144; x <= 162; ++x) {
        TEST_ASSERT_TRUE(w.isCellSolid(x, 13));
        TEST_ASSERT_TRUE(w.isCellSolid(x, 14));
    }
    TEST_ASSERT_FALSE(w.isCellSolid(16, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(143, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(143, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(22, 7));     // ledge (22,7,6)
    TEST_ASSERT_TRUE(w.isCellSolid(27, 7));
    TEST_ASSERT_FALSE(w.isCellSolid(27, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(65, 13));    // long ledge (65,13,16)
    TEST_ASSERT_TRUE(w.isCellSolid(80, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(119, 10));   // ledge (119,10,12)
    TEST_ASSERT_TRUE(w.isCellSolid(130, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(66, 14));   // shaft non-solid
    TEST_ASSERT_FALSE(w.isCellSolid(19, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(151, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(151, 2));
    for (int x = 0; x <= 4; ++x) TEST_ASSERT_FALSE(w.isCellSolid(x, 9));
    for (int x = 156; x <= 160; ++x) TEST_ASSERT_FALSE(w.isCellSolid(x, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(84, 2));    // pulley bar/wheel non-solid

    // 11 platforms: 6 horizontal lifts (3 tiles wide, 3-tile left window),
    // 1 flimsy lift at (60,6), 2 balance pairs with links.
    TEST_ASSERT_EQUAL_INT(11, w.platformCount);
    const int hx[6] = {30, 33, 94, 96, 103, 132};
    const int hrow[6] = {4, 8, 9, 5, 11, 6};
    for (int i = 0; i < 6; ++i) {
        const Platform& p = w.platforms[i];
        TEST_ASSERT_TRUE(p.kind == PlatformKind::Horizontal);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, hx[i] * 16.0f, p.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, hrow[i] * 16.0f, p.y);
        TEST_ASSERT_EQUAL_INT(48, p.w);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, (hx[i] - 3) * 16.0f, p.minX);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, hx[i] * 16.0f, p.maxX);
        TEST_ASSERT_TRUE(p.dir < 0);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, p.speed);
    }
    const Platform& f = w.platforms[6];
    TEST_ASSERT_TRUE(f.kind == PlatformKind::Flimsy);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 60.0f * 16.0f, f.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, f.y);
    TEST_ASSERT_EQUAL_INT(48, f.w);

    const Platform& a1 = w.platforms[7];
    const Platform& b1 = w.platforms[8];
    const Platform& a2 = w.platforms[9];
    const Platform& b2 = w.platforms[10];
    TEST_ASSERT_TRUE(a1.kind == PlatformKind::Balance);
    TEST_ASSERT_TRUE(b1.kind == PlatformKind::Balance);
    TEST_ASSERT_TRUE(a2.kind == PlatformKind::Balance);
    TEST_ASSERT_TRUE(b2.kind == PlatformKind::Balance);
    TEST_ASSERT_EQUAL_INT(8, a1.link);
    TEST_ASSERT_EQUAL_INT(7, b1.link);
    TEST_ASSERT_EQUAL_INT(10, a2.link);
    TEST_ASSERT_EQUAL_INT(9, b2.link);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 81.0f * 16.0f, a1.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, a1.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 88.0f * 16.0f, b1.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.0f * 16.0f, b1.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 136.0f * 16.0f, a2.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.0f * 16.0f, a2.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 140.0f * 16.0f, b2.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.0f * 16.0f, b2.y);
    TEST_ASSERT_EQUAL_INT(48, a1.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.0f * 16.0f, a1.minY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 9.0f * 16.0f, a1.maxY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.0f * 16.0f, a2.minY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.0f * 16.0f, a2.maxY);

    // Horizontal lift moves left and wraps at the window edge without
    // carrying; the flimsy lift falls once stood on; balance pair 1 lowers
    // the occupied side and raises the partner.
    {
        World m;
        m.debugStartInLevel(LevelId::World33);
        m.enemyCount = 0;
        m.debugStep(InputState{});
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f * 16.0f - 0.5f, m.platforms[0].x);
        m.platforms[0].x = 27.0f * 16.0f + 0.2f;
        m.debugStep(InputState{});
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f * 16.0f, m.platforms[0].x);
        TEST_ASSERT_TRUE(m.platforms[0].wrapped);

        m.teleportPlayerFeet(60.0f * 16.0f + 24.0f, 6.0f * 16.0f);
        m.player.onGround = true;
        m.debugStep(InputState{});
        TEST_ASSERT_TRUE(m.platforms[6].triggered);
        const float fy1 = m.platforms[6].y;
        TEST_ASSERT_TRUE(fy1 > 6.0f * 16.0f);
        stepN(m, 6);
        TEST_ASSERT_TRUE(m.platforms[6].y > fy1 + 1.0f);

        m.teleportPlayerFeet(81.0f * 16.0f + 24.0f, 6.0f * 16.0f);
        m.player.onGround = true;
        stepN(m, 2);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f + 1.0f, m.platforms[7].y);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.0f * 16.0f - 1.0f, m.platforms[8].y);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f + 1.0f,
                                 m.player.y + static_cast<float>(m.player.height));
    }

    // Flagpole clear -> WORLD 3-4 card.
    w.enemyCount = 0;
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    w.player.x = 151.0f * 16.0f + 8.0f - static_cast<float>(w.player.width);
    w.player.y = 150.0f;
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::FlagSlide);
    int guard = 0;
    while (w.phase != Phase::LevelComplete && guard++ < 2000) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::LevelComplete);
    InputState start;
    start.start = true;
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World34);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World34);
    TEST_ASSERT_TRUE(w.player.big);
}

void test_world34_layout_hazards_and_boss_flow(void) {
    World w;
    w.debugStartInLevel(LevelId::World34);
    TEST_ASSERT_TRUE(w.level == LevelId::World34);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("3-4", w.def().label);
    TEST_ASSERT_EQUAL_INT(3, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Castle);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Castle);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(160, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(103, w.def().flameSpawnX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(7, w.def().startFeetY);

    // 3 ? blocks at (42..44,9), middle power-up; 3 open coins at (81..83,6).
    TEST_ASSERT_EQUAL_INT(3, w.blockCount);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(42, 9)].kind == BlockKind::QuestionCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(43, 9)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(44, 9)].kind == BlockKind::QuestionCoin);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(3, w.coinCount);
    const int coinCells[3][2] = {{81, 6}, {82, 6}, {83, 6}};
    for (const auto& cc : coinCells) {
        bool found = false;
        for (int i = 0; i < w.coinCount; ++i) {
            if (w.coins[i].tx == cc[0] && w.coins[i].ty == cc[1]) found = true;
        }
        TEST_ASSERT_TRUE(found);
    }
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);

    // 9 EmptyBlocks as permanent hard terrain.
    const int empty[9][2] = {
        {19, 11}, {24, 11}, {29, 11}, {54, 5}, {54, 11},
        {64, 5}, {64, 11}, {80, 5}, {80, 11},
    };
    for (const auto& e : empty) {
        TEST_ASSERT_EQUAL_INT(-1, w.findBlock(e[0], e[1]));
        TEST_ASSERT_TRUE(w.isCellSolid(e[0], e[1]));
    }

    // Terrain: ceiling, start stairs, 4 opening pits, platforms, pools,
    // bridge walls, bridge, axe pillar, hanging ledge, col_bricks, retainer.
    TEST_ASSERT_TRUE(w.isCellSolid(0, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(159, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(2, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(3, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(4, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(9, 10));
    for (int y = 13; y <= 14; ++y) {
        TEST_ASSERT_FALSE(w.isCellSolid(16, y));
        TEST_ASSERT_FALSE(w.isCellSolid(21, y));
        TEST_ASSERT_FALSE(w.isCellSolid(26, y));
        TEST_ASSERT_FALSE(w.isCellSolid(31, y));
    }
    TEST_ASSERT_TRUE(w.isCellSolid(18, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(20, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(23, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(28, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(46, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(47, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(53, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(55, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(63, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(79, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(82, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(88, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(89, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(90, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(95, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(99, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(101, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(115, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(127, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(117, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(120, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(128, 10));    // bridge span
    TEST_ASSERT_TRUE(w.isCellSolid(140, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(135, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(140, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(141, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(141, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(142, 3));
    TEST_ASSERT_TRUE(w.isCellSolid(143, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(132, 3));
    TEST_ASSERT_TRUE(w.isCellSolid(133, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(153, 11));
    TEST_ASSERT_FALSE(w.isCellSolid(153, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(153, 13));
    for (int x = 144; x < 160; ++x) TEST_ASSERT_TRUE(w.isCellSolid(x, 13));

    // 6 lava pools; top row kills like a pit.
    TEST_ASSERT_EQUAL_INT(6, w.lavaCount);
    const int pools[6][3] = {
        {46, 2, 13}, {88, 2, 13}, {96, 3, 13},
        {102, 3, 13}, {108, 3, 13}, {128, 13, 13},
    };
    for (int i = 0; i < 6; ++i) {
        TEST_ASSERT_EQUAL_INT(pools[i][0], w.lava[i].tx);
        TEST_ASSERT_EQUAL_INT(pools[i][2], w.lava[i].ty);
        TEST_ASSERT_EQUAL_INT(pools[i][1], w.lava[i].w);
        TEST_ASSERT_EQUAL_INT(2, w.lava[i].h);
    }
    {
        World lv;
        lv.debugStartInLevel(LevelId::World34);
        lv.fireBarCount = 0;
        lv.podobooCount = 0;
        lv.teleportPlayerFeet(46.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        lv.player.onGround = false;
        lv.debugStep(InputState{});
        TEST_ASSERT_TRUE(lv.phase == Phase::Dying);
    }

    // 6 Podoboos: cols 16, 26 (over the opening pits), 88, 97, 103, 109.
    TEST_ASSERT_EQUAL_INT(6, w.podobooCount);
    const int pods[6] = {16, 26, 88, 97, 103, 109};
    for (int i = 0; i < 6; ++i) {
        TEST_ASSERT_EQUAL_INT(pods[i], w.podoboos[i].tx);
        TEST_ASSERT_EQUAL_INT(13, w.podoboos[i].ty);
    }

    // 9 short slow fire bars: 6 ccw ($1d) and 3 cw ($1b).
    TEST_ASSERT_EQUAL_INT(9, w.fireBarCount);
    const int bars[9][3] = {
        {19, 11, -1}, {24, 11, -1}, {29, 11, -1},
        {54, 5, -1}, {54, 11, 1},
        {64, 5, -1}, {64, 11, 1},
        {80, 5, 1}, {80, 11, -1},
    };
    for (int i = 0; i < 9; ++i) {
        TEST_ASSERT_EQUAL_INT(6, World::fireBarBallCount(w.fireBars[i].length));
        TEST_ASSERT_EQUAL_UINT8(World::kFireBarSpeedSlow, w.fireBars[i].speed);
        TEST_ASSERT_EQUAL_INT(bars[i][0], w.fireBars[i].tx);
        TEST_ASSERT_EQUAL_INT(bars[i][1], w.fireBars[i].ty);
        TEST_ASSERT_EQUAL_INT(bars[i][2], w.fireBars[i].dir);
    }

    // Horizontal lift at (138,6), window [135..138], 32 px wide.
    TEST_ASSERT_EQUAL_INT(1, w.platformCount);
    const Platform& p = w.platforms[0];
    TEST_ASSERT_TRUE(p.kind == PlatformKind::Horizontal);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, p.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, p.y);
    TEST_ASSERT_EQUAL_INT(32, p.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, p.minX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, p.maxX);
    TEST_ASSERT_TRUE(p.dir < 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, p.speed);

    // Boss room: fake Bowser (world 3 -> Buzzy Beetle), bridge, axe, flames.
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_FALSE(w.boss.real);
    TEST_ASSERT_EQUAL_UINT8(3, w.boss.fakeKind);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, w.boss.originX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f - 32.0f, w.boss.y);
    TEST_ASSERT_TRUE(w.axe.present);
    TEST_ASSERT_EQUAL_INT(141, w.axe.tx);
    TEST_ASSERT_EQUAL_INT(8, w.axe.ty);
    TEST_ASSERT_TRUE(w.bridge.present);
    TEST_ASSERT_EQUAL_UINT8(128, w.bridge.x);
    TEST_ASSERT_EQUAL_UINT8(10, w.bridge.y);
    TEST_ASSERT_EQUAL_UINT8(13, w.bridge.width);
    TEST_ASSERT_FALSE(w.bossAwake());

    // Axe flow: bridge collapse, Bowser fall, retainer message, then back
    // to the title (3-4 is the last implemented level).
    World a;
    a.debugStartInLevel(LevelId::World34);
    a.fireBarCount = 0;
    a.podobooCount = 0;
    a.player.starTicks = 30000;
    a.triggerAxeForTest();
    TEST_ASSERT_TRUE(a.axe.collected);
    TEST_ASSERT_TRUE(a.phase == Phase::CastleVictory);
    stepN(a, World::kBridgeCollapseTicks);
    TEST_ASSERT_EQUAL_UINT8(1, a.bridge.removed);
    TEST_ASSERT_FALSE(a.isBridgeSolid(140, 10));
    TEST_ASSERT_TRUE(a.isBridgeSolid(139, 10));
    int guard = 0;
    while (a.phase == Phase::CastleVictory && guard++ < 600) {
        a.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(a.phase == Phase::CastleMessage);
    TEST_ASSERT_FALSE(a.castleEnding());
    TEST_ASSERT_EQUAL_UINT8(13, a.bridge.removed);
    TEST_ASSERT_FALSE(a.boss.active);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World34) == LevelId::World41);
    // World 3-4's retainer message moves on to the WORLD 4-1 card (3-4 is
    // no longer the last implemented level).
    stepN(a, World::kCastleMessageTicks * 3);
    TEST_ASSERT_TRUE(a.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(a.cardLevel() == LevelId::World41);
    stepN(a, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(a.phase == Phase::Playing);
    TEST_ASSERT_TRUE(a.level == LevelId::World41);
    TEST_ASSERT_EQUAL_UINT8(3, a.lives);
}

// ---------------------------------------------------------------------------
// World 4 tests
// ---------------------------------------------------------------------------

void test_world41_layout_blocks_and_warps(void) {
    World w;
    w.debugStartInLevel(LevelId::World41);
    TEST_ASSERT_TRUE(w.level == LevelId::World41);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("4-1", w.def().label);
    TEST_ASSERT_EQUAL_INT(4, w.def().world);
    TEST_ASSERT_EQUAL_INT(2, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(96, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(225, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(229, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(240, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(2, w.def().warpCount);

    // Main room: 18 coin ? + 2 power ? ((25,9),(148,9)) + 2 plain bricks +
    // 1 ten-coin brick (220,9); hidden 1-Up (92,5).
    TEST_ASSERT_EQUAL_INT(24, w.blockCount);  // 23 + hidden 1-Up
    int qCoin = 0, qPower = 0, bricks = 0, tenCoin = 0, hiddenUp = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        const Block& b = w.blocks[i];
        switch (b.kind) {
            case BlockKind::QuestionCoin: ++qCoin; break;
            case BlockKind::QuestionPower: ++qPower; break;
            case BlockKind::Brick: ++bricks; break;
            case BlockKind::TenCoinBrick: ++tenCoin; break;
            case BlockKind::HiddenOneUp: ++hiddenUp; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(18, qCoin);
    TEST_ASSERT_EQUAL_INT(2, qPower);
    TEST_ASSERT_EQUAL_INT(2, bricks);
    TEST_ASSERT_EQUAL_INT(1, tenCoin);
    TEST_ASSERT_EQUAL_INT(1, hiddenUp);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(25, 5)].kind == BlockKind::QuestionCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(25, 9)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(148, 9)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(149, 9)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(150, 9)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(220, 9)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(92, 5)].kind == BlockKind::HiddenOneUp);
    for (int x = 90; x <= 93; ++x)
        TEST_ASSERT_TRUE(w.blocks[w.findBlock(x, 9)].kind == BlockKind::QuestionCoin);
    for (int x = 146; x <= 147; ++x)
        TEST_ASSERT_TRUE(w.blocks[w.findBlock(x, 9)].kind == BlockKind::QuestionCoin);
    for (int x = 151; x <= 153; ++x)
        TEST_ASSERT_TRUE(w.blocks[w.findBlock(x, 9)].kind == BlockKind::QuestionCoin);
    for (int x = 148; x <= 151; ++x)
        TEST_ASSERT_TRUE(w.blocks[w.findBlock(x, 5)].kind == BlockKind::QuestionCoin);

    // 34 coins: 16 main + 18 bonus.
    TEST_ASSERT_EQUAL_INT(34, w.coinCount);
    int mainCoins = 0, bonusCoins = 0;
    for (int i = 0; i < w.coinCount; ++i) {
        if (w.coins[i].room == 0) ++mainCoins;
        else if (w.coins[i].room == 1) ++bonusCoins;
    }
    TEST_ASSERT_EQUAL_INT(16, mainCoins);
    TEST_ASSERT_EQUAL_INT(18, bonusCoins);

    // 7 enemies in the main room: 3 Lakitu + 4 Piranha Plants (one per pipe).
    TEST_ASSERT_EQUAL_INT(7, w.enemyCount);
    int lakitu = 0, piranha = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        if (w.enemies[i].type == EnemyType::Lakitu) ++lakitu;
        if (w.enemies[i].type == EnemyType::PiranhaPlant) ++piranha;
    }
    TEST_ASSERT_EQUAL_INT(3, lakitu);
    TEST_ASSERT_EQUAL_INT(4, piranha);

    // Geometry: holes, pillars, staircase cap, pipes, castles, wall.
    for (int x = 32; x <= 33; ++x)
        for (int y = 13; y <= 14; ++y)
            TEST_ASSERT_FALSE(w.isCellSolid(x, y));
    for (int x = 78; x <= 81; ++x)
        TEST_ASSERT_FALSE(w.isCellSolid(x, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(149, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(150, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(175, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(181, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(190, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(191, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(100, 13));
    for (int y = 10; y <= 12; ++y) {
        TEST_ASSERT_TRUE(w.isCellSolid(103, y));
        TEST_ASSERT_TRUE(w.isCellSolid(189, y));
    }
    TEST_ASSERT_FALSE(w.isCellSolid(103, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(208, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(216, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(216, 4));
    TEST_ASSERT_TRUE(w.isCellSolid(225, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(225, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(21, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(22, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(116, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(132, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(163, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(164, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(5, 8));    // foreground wall non-solid
    TEST_ASSERT_FALSE(w.isCellSolid(0, 10));   // start castle non-solid

    // Warp: main pipe (132,9) down -> bonus room (room 1, 16x15).
    w.enemyCount = 0;
    w.teleportPlayerFeet(132.0f * 16.0f + 16.0f -
                             static_cast<float>(w.player.width) * 0.5f,
                         9.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeDown);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.roomDef().subRoom);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Underground);
    TEST_ASSERT_EQUAL_INT(16, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(36, w.blockCount);  // 35 plain + 1 power brick
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(13, 9)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 3));   // exit shaft
    TEST_ASSERT_TRUE(w.isCellSolid(13, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 12));

    // Bonus exit mouth (col 13, rows 11..12): emerge on the return pipe
    // (cols 163..164, top row 11).
    w.teleportPlayerFeet(13.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         13.0f * 16.0f);
    w.player.onGround = true;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             164.0f * 16.0f - static_cast<float>(w.player.width) * 0.5f,
                             w.player.x);
    TEST_ASSERT_EQUAL_INT(24, w.blockCount);

    // Checkpoint page 6 (col 96): respawn there after a death.
    {
        World c;
        c.debugStartInLevel(LevelId::World41);
        c.enemyCount = 0;
        c.teleportPlayerFeet(110.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        c.player.onGround = true;
        c.debugStep(InputState{});
        TEST_ASSERT_TRUE(c.cameraX >= 96.0f * 16.0f);
        c.hurtPlayerForTest();
        for (int i = 0; i < 300 && c.phase == Phase::Dying; ++i) {
            c.debugStep(InputState{});
        }
        TEST_ASSERT_TRUE(c.phase == Phase::Playing);
        TEST_ASSERT_EQUAL_UINT8(2, c.lives);
        TEST_ASSERT_EQUAL_UINT8(0, c.room);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f + 2.0f, c.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f, c.cameraX);
    }

    // Flagpole (col 225) -> WORLD 4-2 card.
    {
        World f;
        f.debugStartInLevel(LevelId::World41);
        f.enemyCount = 0;
        f.player.big = true;
        f.player.height = kPlayerBigHeight;
        f.player.x = 225.0f * 16.0f + 8.0f - static_cast<float>(f.player.width);
        f.player.y = 150.0f;
        f.player.onGround = false;
        f.debugStep(InputState{});
        TEST_ASSERT_TRUE(f.phase == Phase::FlagSlide);
        int guard = 0;
        while (f.phase != Phase::LevelComplete && guard++ < 2000) {
            f.debugStep(InputState{});
        }
        TEST_ASSERT_TRUE(f.phase == Phase::LevelComplete);
        InputState start;
        start.start = true;
        f.debugStep(start);
        TEST_ASSERT_TRUE(f.phase == Phase::WorldCard);
        TEST_ASSERT_TRUE(f.cardLevel() == LevelId::World42);
        stepN(f, World::kWorldCardTicks);
        TEST_ASSERT_TRUE(f.level == LevelId::World42);
        TEST_ASSERT_TRUE(f.player.big);
    }
}

void test_world42_layout_rooms_warps_and_enemies(void) {
    World w;
    w.debugStartInLevel(LevelId::World42);
    TEST_ASSERT_TRUE(w.level == LevelId::World42);
    TEST_ASSERT_EQUAL_STRING("4-2", w.def().label);
    TEST_ASSERT_EQUAL_INT(4, w.def().world);
    TEST_ASSERT_EQUAL_INT(5, w.def().roomCount);
    TEST_ASSERT_TRUE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_INT(96, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(4, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(22, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(26, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(5, w.def().warpCount);
    TEST_ASSERT_EQUAL_UINT8(6, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Overworld);

    // Intro pipe: the hero auto-walks into the mouth and drops into the
    // underground main room at column 2.
    w.teleportPlayerFeet(10.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Underground);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underground);
    TEST_ASSERT_EQUAL_INT(224, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());

    // Main room blocks: 7 ? (power at (55,9)) + 49 bricks (3 power, 1 vine,
    // 1 star, 2 ten-coin) + 4 hidden coin blocks = 60.
    TEST_ASSERT_EQUAL_INT(60, w.blockCount);
    int qs = 0, qPower = 0, bricks = 0, power = 0, tenCoins = 0, stars = 0;
    int vines = 0, hiddenCoins = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        const Block& b = w.blocks[i];
        switch (b.kind) {
            case BlockKind::QuestionCoin: ++qs; break;
            case BlockKind::QuestionPower: ++qs; ++qPower; break;
            case BlockKind::Brick: ++bricks; break;
            case BlockKind::PowerBrick: ++bricks; ++power; break;
            case BlockKind::TenCoinBrick: ++bricks; ++tenCoins; break;
            case BlockKind::StarBrick: ++bricks; ++stars; break;
            case BlockKind::VineBrick: ++bricks; ++vines; break;
            case BlockKind::HiddenCoin: ++hiddenCoins; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(7, qs);
    TEST_ASSERT_EQUAL_INT(1, qPower);
    TEST_ASSERT_EQUAL_INT(49, bricks);
    TEST_ASSERT_EQUAL_INT(3, power);
    TEST_ASSERT_EQUAL_INT(2, tenCoins);
    TEST_ASSERT_EQUAL_INT(1, stars);
    TEST_ASSERT_EQUAL_INT(1, vines);
    TEST_ASSERT_EQUAL_INT(4, hiddenCoins);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(55, 9)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(50, 5)].kind == BlockKind::QuestionCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(64, 5)].kind == BlockKind::VineBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(81, 9)].kind == BlockKind::StarBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(28, 9)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(120, 5)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(161, 9)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(43, 4)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(77, 9)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(20, 3)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(171, 9)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(63, 8)].kind == BlockKind::HiddenCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(66, 9)].kind == BlockKind::HiddenCoin);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);

    // 42 coins: 13 main + 19 warp zone + 10 bonus.
    TEST_ASSERT_EQUAL_INT(42, w.coinCount);
    int cMain = 0, cWarp = 0, cBonus = 0;
    for (int i = 0; i < w.coinCount; ++i) {
        if (w.coins[i].room == 1) ++cMain;
        else if (w.coins[i].room == 2) ++cWarp;
        else if (w.coins[i].room == 3) ++cBonus;
    }
    TEST_ASSERT_EQUAL_INT(13, cMain);
    TEST_ASSERT_EQUAL_INT(19, cWarp);
    TEST_ASSERT_EQUAL_INT(10, cBonus);

    // Main enemies: 3 Goombas (group), 6 green Koopas, 4 Buzzy, 10 Piranhas.
    TEST_ASSERT_EQUAL_INT(23, w.enemyCount);
    int goomba = 0, koopa = 0, buzzy = 0, piranha = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        switch (w.enemies[i].type) {
            case EnemyType::Goomba: ++goomba; break;
            case EnemyType::Koopa: ++koopa; break;
            case EnemyType::Buzzy: ++buzzy; break;
            case EnemyType::PiranhaPlant: ++piranha; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(3, goomba);
    TEST_ASSERT_EQUAL_INT(6, koopa);
    TEST_ASSERT_EQUAL_INT(4, buzzy);
    TEST_ASSERT_EQUAL_INT(10, piranha);

    // 7 large vertical lifts in the main room (rows 1..13, 4 tiles wide).
    TEST_ASSERT_EQUAL_INT(7, w.platformCount);
    for (int i = 0; i < w.platformCount; ++i) {
        const Platform& p = w.platforms[i];
        TEST_ASSERT_TRUE(p.kind == PlatformKind::Vertical);
        TEST_ASSERT_EQUAL_INT(64, p.w);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, p.minY);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, p.maxY);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, p.speed);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 58.0f * 16.0f, w.platforms[0].x);
    TEST_ASSERT_TRUE(w.platforms[0].dir > 0);
    TEST_ASSERT_TRUE(w.platforms[3].dir < 0);

    // Geometry: fully solid cols 0, 191..208, 222..223; floor gaps; stairs;
    // pipes; exit elbow + raised floor; warp zone ledges/pipes; bonus room.
    for (int y = 2; y <= 14; ++y) {
        TEST_ASSERT_TRUE(w.isCellSolid(0, y));
        TEST_ASSERT_TRUE(w.isCellSolid(191, y));
        TEST_ASSERT_TRUE(w.isCellSolid(208, y));
        TEST_ASSERT_TRUE(w.isCellSolid(222, y));
    }
    TEST_ASSERT_FALSE(w.isCellSolid(11, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(19, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(60, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(106, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(116, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(125, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(145, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(157, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(183, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(100, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(152, 12));   // staircase x152
    TEST_ASSERT_TRUE(w.isCellSolid(154, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(176, 9));    // staircase x173
    TEST_ASSERT_TRUE(w.isCellSolid(72, 10));    // pipe
    TEST_ASSERT_TRUE(w.isCellSolid(73, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(78, 6));     // tall pipe
    TEST_ASSERT_TRUE(w.isCellSolid(79, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(84, 10));    // warp pipe
    TEST_ASSERT_TRUE(w.isCellSolid(85, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(214, 10));   // final pipe
    TEST_ASSERT_TRUE(w.isCellSolid(215, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(185, 10));   // raised exit floor
    TEST_ASSERT_TRUE(w.isCellSolid(190, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(187, 8));    // exit arm
    TEST_ASSERT_TRUE(w.isCellSolid(188, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(189, 2));    // exit shaft
    TEST_ASSERT_TRUE(w.isCellSolid(190, 9));

    // Warp: main pipe (84,10) down -> bonus room (room 3).
    w.enemyCount = 0;
    w.teleportPlayerFeet(84.0f * 16.0f + 16.0f -
                             static_cast<float>(w.player.width) * 0.5f,
                         10.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeDown);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(3, w.room);
    TEST_ASSERT_TRUE(w.roomDef().subRoom);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Underground);
    TEST_ASSERT_EQUAL_INT(16, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(26, w.blockCount);  // 25 plain + 1 ten-coin
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(14, 7)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(0, 5)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.isCellSolid(15, 3));   // exit shaft
    TEST_ASSERT_TRUE(w.isCellSolid(13, 11));

    // Bonus exit pipe: emerge on the raised floor (col 185..190, row 10),
    // centred on tile 186.
    w.teleportPlayerFeet(13.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         13.0f * 16.0f);
    w.player.onGround = true;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             186.0f * 16.0f - static_cast<float>(w.player.width) * 0.5f,
                             w.player.x);
    TEST_ASSERT_EQUAL_INT(60, w.blockCount);

    // Final pipe (214,10) down -> ending room (room 4, 32x15 sub-room) with
    // the arrival pipe at cols 3..4 and one Piranha Plant.
    w.teleportPlayerFeet(214.0f * 16.0f + 16.0f -
                             static_cast<float>(w.player.width) * 0.5f,
                         10.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeDown);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(4, w.room);
    TEST_ASSERT_TRUE(w.roomDef().subRoom);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Overworld);
    TEST_ASSERT_EQUAL_INT(32, w.mapWidth());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             4.0f * 16.0f - static_cast<float>(w.player.width) * 0.5f,
                             w.player.x);
    TEST_ASSERT_EQUAL_INT(1, w.enemyCount);
    TEST_ASSERT_TRUE(w.enemies[0].type == EnemyType::PiranhaPlant);
    TEST_ASSERT_EQUAL_UINT8(3, w.enemies[0].spawnX);

    // Vine brick (64,5) -> warp zone (room 2, 64x15 Athletic).
    {
        World v;
        v.debugStartInRoom(LevelId::World42, 1);
        v.enemyCount = 0;
        const int bi = v.findBlock(64, 5);
        TEST_ASSERT_TRUE(bi >= 0);
        TEST_ASSERT_TRUE(v.blocks[bi].kind == BlockKind::VineBrick);
        v.bumpBlockAt(64, 5);
        TEST_ASSERT_EQUAL_INT(1, v.vineCount);
        v.vines[0].height = v.vines[0].targetHeight;
        const float cx = 64.0f * 16.0f + 8.0f -
                         static_cast<float>(v.player.width) * 0.5f;
        v.teleportPlayerFeet(cx, 5.0f * 16.0f);
        v.player.onGround = true;
        InputState up;
        up.up = true;
        int guard = 0;
        while (v.room == 1 && guard++ < 500) v.debugStep(up);
        TEST_ASSERT_TRUE(guard < 500);
        TEST_ASSERT_EQUAL_UINT8(2, v.room);
        TEST_ASSERT_TRUE(v.phase == Phase::Playing);
        TEST_ASSERT_TRUE(v.roomDef().theme == RoomTheme::Athletic);
        TEST_ASSERT_EQUAL_INT(64, v.mapWidth());
        TEST_ASSERT_EQUAL_INT(0, v.enemyCount);
        TEST_ASSERT_TRUE(v.isCellSolid(50, 10));   // warp pipe
        TEST_ASSERT_TRUE(v.isCellSolid(58, 12));
        TEST_ASSERT_TRUE(v.isCellSolid(48, 4));    // row_solid
        TEST_ASSERT_TRUE(v.isCellSolid(59, 4));
        TEST_ASSERT_TRUE(v.isCellSolid(62, 2));    // wall
        TEST_ASSERT_TRUE(v.isCellSolid(63, 12));
        TEST_ASSERT_FALSE(v.isCellSolid(4, 13));   // hole col 4
        TEST_ASSERT_TRUE(v.isCellSolid(16, 5));    // mushroom ledge cap
        TEST_ASSERT_FALSE(v.isCellSolid(17, 6));   // stem non-solid
        TEST_ASSERT_TRUE(v.isCellSolid(48, 12));   // staircase cap
    }

    // Checkpoint page 6 (col 96) in the main room: respawn there.
    {
        World c;
        c.debugStartInRoom(LevelId::World42, 1);
        c.enemyCount = 0;
        c.teleportPlayerFeet(112.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        c.player.onGround = true;
        c.debugStep(InputState{});
        TEST_ASSERT_TRUE(c.cameraX >= 96.0f * 16.0f);
        c.hurtPlayerForTest();
        for (int i = 0; i < 300 && c.phase == Phase::Dying; ++i) {
            c.debugStep(InputState{});
        }
        TEST_ASSERT_TRUE(c.phase == Phase::Playing);
        TEST_ASSERT_EQUAL_UINT8(2, c.lives);
        TEST_ASSERT_EQUAL_UINT8(1, c.room);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f + 2.0f, c.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f, c.cameraX);
    }

    // Ending flagpole (room 4, col 22) -> WORLD 4-3 card.
    {
        World f;
        f.debugStartInRoom(LevelId::World42, 4);
        f.enemyCount = 0;
        f.player.big = true;
        f.player.height = kPlayerBigHeight;
        f.player.x = 22.0f * 16.0f + 8.0f - static_cast<float>(f.player.width);
        f.player.y = 150.0f;
        f.player.onGround = false;
        f.debugStep(InputState{});
        TEST_ASSERT_TRUE(f.phase == Phase::FlagSlide);
        int guard = 0;
        while (f.phase != Phase::LevelComplete && guard++ < 2000) {
            f.debugStep(InputState{});
        }
        TEST_ASSERT_TRUE(f.phase == Phase::LevelComplete);
        InputState start;
        start.start = true;
        f.debugStep(start);
        TEST_ASSERT_TRUE(f.phase == Phase::WorldCard);
        TEST_ASSERT_TRUE(f.cardLevel() == LevelId::World43);
    }
}

void test_world43_layout_enemies_and_platforms(void) {
    World w;
    w.debugStartInLevel(LevelId::World43);
    TEST_ASSERT_TRUE(w.level == LevelId::World43);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("4-3", w.def().label);
    TEST_ASSERT_EQUAL_INT(4, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Athletic);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(65, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(147, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(152, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(159, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());

    // One power-up ? block at (43,2); 27 open coins; no hidden blocks.
    TEST_ASSERT_EQUAL_INT(1, w.blockCount);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(43, 2)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(27, w.coinCount);

    // 6 enemies: 5 red Koopas + 1 red Paratroopa.
    TEST_ASSERT_EQUAL_INT(6, w.enemyCount);
    int redKoopa = 0, redPara = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        if (w.enemies[i].type == EnemyType::RedKoopa) ++redKoopa;
        if (w.enemies[i].type == EnemyType::ParatroopaRed) ++redPara;
    }
    TEST_ASSERT_EQUAL_INT(5, redKoopa);
    TEST_ASSERT_EQUAL_INT(1, redPara);

    // Ground cols 0..14 and 141..158; the rest is sky (ledge caps only).
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(14, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(15, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(141, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(158, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(140, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(100, 14));

    // Mushroom ledges: solid caps, non-solid stems, pulleys non-solid.
    TEST_ASSERT_TRUE(w.isCellSolid(16, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(20, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(19, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(23, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(21, 6));   // stem under (19,5,5)
    TEST_ASSERT_TRUE(w.isCellSolid(70, 3));
    TEST_ASSERT_TRUE(w.isCellSolid(130, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(134, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(49, 2));   // pulley wheel
    TEST_ASSERT_FALSE(w.isCellSolid(52, 2));   // pulley bar
    TEST_ASSERT_FALSE(w.isCellSolid(109, 2));
    TEST_ASSERT_FALSE(w.isCellSolid(147, 2));  // flagpole ball
    TEST_ASSERT_TRUE(w.isCellSolid(147, 12));  // flagpole base
    TEST_ASSERT_FALSE(w.isCellSolid(152, 2));  // end castle non-solid
    TEST_ASSERT_FALSE(w.isCellSolid(150, 7));  // end wall non-solid
    TEST_ASSERT_FALSE(w.isCellSolid(158, 10));

    // 11 platforms: 8 balance (4 linked pairs) + 3 vertical lifts.
    TEST_ASSERT_EQUAL_INT(11, w.platformCount);
    int balance = 0, vertical = 0;
    for (int i = 0; i < w.platformCount; ++i) {
        const Platform& p = w.platforms[i];
        if (p.kind == PlatformKind::Balance) ++balance;
        if (p.kind == PlatformKind::Vertical) ++vertical;
        TEST_ASSERT_EQUAL_INT(48, p.w);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, p.speed);
    }
    TEST_ASSERT_EQUAL_INT(8, balance);
    TEST_ASSERT_EQUAL_INT(3, vertical);
    // Pairs: 0<->1 (rows 5..8), 4<->5, 6<->7, 8<->9 (rows 5..9).
    TEST_ASSERT_EQUAL_INT(1, w.platforms[0].link);
    TEST_ASSERT_EQUAL_INT(0, w.platforms[1].link);
    TEST_ASSERT_EQUAL_INT(5, w.platforms[4].link);
    TEST_ASSERT_EQUAL_INT(4, w.platforms[5].link);
    TEST_ASSERT_EQUAL_INT(7, w.platforms[6].link);
    TEST_ASSERT_EQUAL_INT(6, w.platforms[7].link);
    TEST_ASSERT_EQUAL_INT(9, w.platforms[8].link);
    TEST_ASSERT_EQUAL_INT(8, w.platforms[9].link);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.0f * 16.0f, w.platforms[0].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.0f * 16.0f, w.platforms[1].y);
    TEST_ASSERT_TRUE(w.platforms[2].kind == PlatformKind::Vertical);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 58.0f * 16.0f, w.platforms[2].x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, w.platforms[2].y);
    TEST_ASSERT_EQUAL_INT(-1, w.platforms[2].link);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, w.platforms[2].minY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, w.platforms[2].maxY);

    // Balance dynamics: standing on platform A (48,5) lowers A and raises B.
    {
        World b;
        b.debugStartInLevel(LevelId::World43);
        b.enemyCount = 0;
        b.teleportPlayerFeet(49.0f * 16.0f + 2.0f, 5.0f * 16.0f);
        b.player.onGround = true;
        for (int i = 0; i < 20; ++i) b.debugStep(InputState{});
        TEST_ASSERT_TRUE(b.platforms[0].y > 5.0f * 16.0f + 4.0f);
        TEST_ASSERT_TRUE(b.platforms[1].y < 8.0f * 16.0f - 4.0f);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                                 b.platforms[0].y + b.platforms[1].y);
    }

    // Checkpoint page 4 (col 65): respawn on the (65,13,5) ledge.
    {
        World c;
        c.debugStartInLevel(LevelId::World43);
        c.enemyCount = 0;
        c.teleportPlayerFeet(73.0f * 16.0f + 2.0f, 9.0f * 16.0f);
        c.player.onGround = true;
        c.debugStep(InputState{});
        TEST_ASSERT_TRUE(c.cameraX >= 65.0f * 16.0f);
        c.hurtPlayerForTest();
        for (int i = 0; i < 300 && c.phase == Phase::Dying; ++i) {
            c.debugStep(InputState{});
        }
        TEST_ASSERT_TRUE(c.phase == Phase::Playing);
        TEST_ASSERT_EQUAL_UINT8(2, c.lives);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 65.0f * 16.0f + 2.0f, c.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 65.0f * 16.0f, c.cameraX);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                                 c.player.y + static_cast<float>(c.player.height));
    }

    // Flagpole (col 147) -> WORLD 4-4 card.
    {
        World f;
        f.debugStartInLevel(LevelId::World43);
        f.enemyCount = 0;
        f.player.big = true;
        f.player.height = kPlayerBigHeight;
        f.player.x = 147.0f * 16.0f + 8.0f - static_cast<float>(f.player.width);
        f.player.y = 150.0f;
        f.player.onGround = false;
        f.debugStep(InputState{});
        TEST_ASSERT_TRUE(f.phase == Phase::FlagSlide);
        int guard = 0;
        while (f.phase != Phase::LevelComplete && guard++ < 2000) {
            f.debugStep(InputState{});
        }
        TEST_ASSERT_TRUE(f.phase == Phase::LevelComplete);
        InputState start;
        start.start = true;
        f.debugStep(start);
        TEST_ASSERT_TRUE(f.phase == Phase::WorldCard);
        TEST_ASSERT_TRUE(f.cardLevel() == LevelId::World44);
        stepN(f, World::kWorldCardTicks);
        TEST_ASSERT_TRUE(f.level == LevelId::World44);
    }
}

void test_world44_layout_loops_and_boss_flow(void) {
    World w;
    w.debugStartInLevel(LevelId::World44);
    TEST_ASSERT_TRUE(w.level == LevelId::World44);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("4-4", w.def().label);
    TEST_ASSERT_EQUAL_INT(4, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Castle);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Castle);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(-1, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(132, w.def().flameSpawnX);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(7, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(192, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, w.blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(0, w.coinCount);
    TEST_ASSERT_EQUAL_INT(1, w.enemyCount);
    TEST_ASSERT_TRUE(w.enemies[0].type == EnemyType::PiranhaPlant);
    TEST_ASSERT_EQUAL_UINT8(40, w.enemies[0].spawnX);
    TEST_ASSERT_EQUAL_UINT8(10, w.enemies[0].spawnFeetRow);

    // Two loops: loop 1 at col 74 requires the row-6 plateau; loop 2 at
    // col 142 requires the row-13 tunnel floor.
    TEST_ASSERT_EQUAL_INT(2, w.def().loopCount);
    TEST_ASSERT_TRUE(w.def().loops != nullptr);
    TEST_ASSERT_EQUAL_UINT8(0, w.def().loops[0].room);
    TEST_ASSERT_EQUAL_UINT8(74, w.def().loops[0].triggerTileX);
    TEST_ASSERT_EQUAL_UINT8(6, w.def().loops[0].reqFeetRow);
    TEST_ASSERT_EQUAL_UINT8(14, w.def().loops[0].destTileX);
    TEST_ASSERT_EQUAL_UINT8(10, w.def().loops[0].destFeetRow);
    TEST_ASSERT_EQUAL_UINT8(142, w.def().loops[1].triggerTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().loops[1].reqFeetRow);
    TEST_ASSERT_EQUAL_UINT8(81, w.def().loops[1].destTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().loops[1].destFeetRow);

    // Castle geometry (gray bricks, deco pipe, loop plateau/tunnel, boss).
    TEST_ASSERT_TRUE(w.isCellSolid(0, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(191, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(0, 7));     // start stair top
    TEST_ASSERT_TRUE(w.isCellSolid(4, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(7, 13));   // lava pool
    TEST_ASSERT_FALSE(w.isCellSolid(11, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(9, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(40, 10));   // decorative pipe
    TEST_ASSERT_TRUE(w.isCellSolid(41, 12));
    for (int x = 44; x <= 74; ++x) {
        TEST_ASSERT_TRUE(w.isCellSolid(x, 6));
        TEST_ASSERT_TRUE(w.isCellSolid(x, 9));
    }
    TEST_ASSERT_TRUE(w.isCellSolid(53, 6));    // fire bar pivot (partner)
    TEST_ASSERT_TRUE(w.isCellSolid(60, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(75, 10));  // plateau end drop
    TEST_ASSERT_TRUE(w.isCellSolid(77, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(78, 6));   // hanging pillar window
    TEST_ASSERT_TRUE(w.isCellSolid(78, 4));
    TEST_ASSERT_TRUE(w.isCellSolid(86, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(89, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(94, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(96, 6));
    for (int x = 96; x <= 143; ++x) {
        TEST_ASSERT_TRUE(w.isCellSolid(x, 10));   // loop 2 walkway
        TEST_ASSERT_TRUE(w.isCellSolid(x, 13));   // loop 2 tunnel floor
    }
    for (int y = 5; y <= 9; ++y) TEST_ASSERT_TRUE(w.isCellSolid(144, y));
    TEST_ASSERT_TRUE(w.isCellSolid(115, 6));   // fire bars (pivots)
    TEST_ASSERT_TRUE(w.isCellSolid(122, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(152, 10));  // raised block (152..155)
    TEST_ASSERT_FALSE(w.isCellSolid(156, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(158, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(160, 10));   // bridge solid when intact
    TEST_ASSERT_FALSE(w.isCellSolid(160, 13));  // lava under the bridge
    TEST_ASSERT_TRUE(w.isCellSolid(173, 10));   // axe pillar
    TEST_ASSERT_FALSE(w.isCellSolid(173, 8));   // axe cell
    TEST_ASSERT_FALSE(w.isCellSolid(185, 11));  // retainer cell
    TEST_ASSERT_TRUE(w.isCellSolid(185, 13));

    // 5 lava pools, 4 short slow clockwise fire bars, 1 Podoboo.
    TEST_ASSERT_EQUAL_INT(5, w.lavaCount);
    TEST_ASSERT_EQUAL_UINT8(7, w.lava[0].tx);
    TEST_ASSERT_EQUAL_UINT8(11, w.lava[1].tx);
    TEST_ASSERT_EQUAL_UINT8(88, w.lava[2].tx);
    TEST_ASSERT_EQUAL_UINT8(91, w.lava[3].tx);
    TEST_ASSERT_EQUAL_UINT8(4, w.lava[3].w);
    TEST_ASSERT_EQUAL_UINT8(160, w.lava[4].tx);
    TEST_ASSERT_EQUAL_UINT8(13, w.lava[4].w);
    TEST_ASSERT_EQUAL_INT(4, w.fireBarCount);
    const int barPivots[4][2] = {{53, 6}, {60, 9}, {115, 6}, {122, 10}};
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_EQUAL_INT(6, World::fireBarBallCount(w.fireBars[i].length));
        TEST_ASSERT_EQUAL_UINT8(World::kFireBarSpeedSlow, w.fireBars[i].speed);
        TEST_ASSERT_EQUAL_INT(1, w.fireBars[i].dir);  // clockwise ($1b)
        TEST_ASSERT_EQUAL_INT(barPivots[i][0], w.fireBars[i].tx);
        TEST_ASSERT_EQUAL_INT(barPivots[i][1], w.fireBars[i].ty);
    }
    TEST_ASSERT_EQUAL_INT(1, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(165, w.podoboos[0].tx);
    TEST_ASSERT_EQUAL_INT(13, w.podoboos[0].ty);

    // Boss room: fake Bowser = world 4 (Spiny), bridge/axe.
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_FALSE(w.boss.real);
    TEST_ASSERT_EQUAL_UINT8(4, w.boss.fakeKind);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 167.0f * 16.0f, w.boss.originX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f - 32.0f, w.boss.y);
    TEST_ASSERT_TRUE(w.axe.present);
    TEST_ASSERT_EQUAL_INT(173, w.axe.tx);
    TEST_ASSERT_EQUAL_INT(8, w.axe.ty);
    TEST_ASSERT_TRUE(w.bridge.present);
    TEST_ASSERT_EQUAL_UINT8(160, w.bridge.x);
    TEST_ASSERT_EQUAL_UINT8(10, w.bridge.y);
    TEST_ASSERT_EQUAL_UINT8(13, w.bridge.width);
    TEST_ASSERT_FALSE(w.bossAwake());

    // The host suite does not run the engine mover, so the loop checks
    // stage the hero on the trigger column directly (the bench scenarios
    // drive the real walk/run paths).

    // Loop 1 pass: standing on the row-6 plateau at col 74 passes.
    {
        World p;
        p.debugStartInLevel(LevelId::World44);
        p.enemyCount = 0;
        p.teleportPlayerFeet(74.0f * 16.0f + 2.0f, 6.0f * 16.0f);
        p.player.onGround = true;
        const float x0 = p.player.x;
        p.debugStep(InputState{});
        TEST_ASSERT_FLOAT_WITHIN(0.01f, x0, p.player.x);
        TEST_ASSERT_TRUE(p.room == 0);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f,
                                 p.player.y + static_cast<float>(p.player.height));
    }

    // Loop 1 fail: the lower corridor at ground row 13 is sent back to the
    // marker A block (col 14, feet row 10) with the camera rewound and the
    // room's objects reloaded.
    {
        World p;
        p.debugStartInLevel(LevelId::World44);
        TEST_ASSERT_EQUAL_INT(1, p.enemyCount);
        p.enemyCount = 0;  // prove the loop reloads the room enemy table
        p.teleportPlayerFeet(74.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        p.player.onGround = true;
        p.debugStep(InputState{});
        TEST_ASSERT_FLOAT_WITHIN(0.01f,
                                 14.0f * 16.0f + 8.0f -
                                     static_cast<float>(p.player.width) * 0.5f,
                                 p.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f,
                                 p.player.y + static_cast<float>(p.player.height));
        TEST_ASSERT_TRUE(p.player.onGround);
        TEST_ASSERT_TRUE(p.cameraX < 74.0f * 16.0f);
        TEST_ASSERT_EQUAL_UINT8(0, p.room);
        TEST_ASSERT_EQUAL_INT(1, p.enemyCount);  // piranha table reloaded
    }

    // Loop 2 pass: the row-13 tunnel floor at col 142 passes.
    {
        World p;
        p.debugStartInLevel(LevelId::World44);
        p.enemyCount = 0;
        // Disarm loop 1 by passing it on the plateau first.
        p.teleportPlayerFeet(74.0f * 16.0f + 2.0f, 6.0f * 16.0f);
        p.player.onGround = true;
        p.debugStep(InputState{});
        p.teleportPlayerFeet(142.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        p.player.onGround = true;
        const float x0 = p.player.x;
        p.debugStep(InputState{});
        TEST_ASSERT_FLOAT_WITHIN(0.01f, x0, p.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                                 p.player.y + static_cast<float>(p.player.height));
    }

    // Loop 2 fail: the middle walkway at row 10 is sent back to the marker
    // B ground (col 81, feet row 13).
    {
        World p;
        p.debugStartInLevel(LevelId::World44);
        p.enemyCount = 0;
        // Disarm loop 1 by passing it on the plateau first.
        p.teleportPlayerFeet(74.0f * 16.0f + 2.0f, 6.0f * 16.0f);
        p.player.onGround = true;
        p.debugStep(InputState{});
        p.teleportPlayerFeet(142.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        p.player.onGround = true;
        p.debugStep(InputState{});
        TEST_ASSERT_FLOAT_WITHIN(0.01f,
                                 81.0f * 16.0f + 8.0f -
                                     static_cast<float>(p.player.width) * 0.5f,
                                 p.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                                 p.player.y + static_cast<float>(p.player.height));
        TEST_ASSERT_TRUE(p.player.onGround);
        TEST_ASSERT_TRUE(p.cameraX < 142.0f * 16.0f);
    }

    // Axe flow: bridge collapse, Bowser fall, retainer message, then on to
    // World 5-1 behind the WORLD 5-1 card, keeping the hero's power form.
    World a;
    a.debugStartInLevel(LevelId::World44);
    a.enemyCount = 0;
    a.player.starTicks = 30000;
    a.triggerAxeForTest();
    TEST_ASSERT_TRUE(a.axe.collected);
    TEST_ASSERT_TRUE(a.phase == Phase::CastleVictory);
    int guard = 0;
    while (a.phase == Phase::CastleVictory && guard++ < 600) {
        a.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(a.phase == Phase::CastleMessage);
    TEST_ASSERT_FALSE(a.castleEnding());
    TEST_ASSERT_EQUAL_UINT8(13, a.bridge.removed);
    TEST_ASSERT_FALSE(a.boss.active);
    a.player.big = true;
    a.player.height = kPlayerBigHeight;
    stepN(a, World::kCastleMessageTicks * 3);
    TEST_ASSERT_TRUE(a.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(a.cardLevel() == LevelId::World51);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World44) == LevelId::World51);
    stepN(a, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(a.phase == Phase::Playing);
    TEST_ASSERT_TRUE(a.level == LevelId::World51);
    TEST_ASSERT_EQUAL_UINT8(0, a.room);
    TEST_ASSERT_TRUE(a.player.big);
}

// ---------------------------------------------------------------------------
// World 5 tests
// ---------------------------------------------------------------------------

void test_world51_layout_blocks_and_warps(void) {
    World w;
    w.debugStartInLevel(LevelId::World51);
    TEST_ASSERT_TRUE(w.level == LevelId::World51);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("5-1", w.def().label);
    TEST_ASSERT_EQUAL_INT(5, w.def().world);
    TEST_ASSERT_EQUAL_INT(2, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(96, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(199, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(203, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(208, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(2, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bulletFrenzyRoom);
    TEST_ASSERT_FALSE(w.def().secondaryHardMode);
    // Bonus sub-room (room 1): 16x15 Underground.
    TEST_ASSERT_TRUE(w.def().rooms[1].theme == RoomTheme::Underground);
    TEST_ASSERT_EQUAL_INT(16, w.def().rooms[1].width);
    TEST_ASSERT_EQUAL_INT(15, w.def().rooms[1].height);
    TEST_ASSERT_TRUE(w.def().rooms[1].subRoom);

    // Main blocks: 4 plain bricks + 1 StarBrick (91,5) + hidden 1-Up
    // (148,9); no ? blocks. Bonus blocks: 25 plain + 1 ten-coin.
    TEST_ASSERT_EQUAL_INT(31, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(1, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(6, w.blockCount);
    int bricks = 0, stars = 0, hiddenUp = 0, questions = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        switch (w.blocks[i].kind) {
            case BlockKind::Brick: ++bricks; break;
            case BlockKind::StarBrick: ++stars; break;
            case BlockKind::HiddenOneUp: ++hiddenUp; break;
            case BlockKind::QuestionCoin:
            case BlockKind::QuestionPower: ++questions; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(4, bricks);
    TEST_ASSERT_EQUAL_INT(1, stars);
    TEST_ASSERT_EQUAL_INT(1, hiddenUp);
    TEST_ASSERT_EQUAL_INT(0, questions);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(90, 5)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(91, 5)].kind == BlockKind::StarBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(92, 5)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(149, 9)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(150, 9)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(148, 9)].kind == BlockKind::HiddenOneUp);

    // 10 coins, all in the bonus room.
    TEST_ASSERT_EQUAL_INT(10, w.coinCount);
    for (int i = 0; i < w.coinCount; ++i) {
        TEST_ASSERT_EQUAL_UINT8(1, w.coins[i].room);
    }

    // 35 enemies: 21 Goomba (7 triples), 6 green Koopa (2 singles + 2 pairs),
    // 4 green Paratroopa, 4 Piranha Plants.
    TEST_ASSERT_EQUAL_INT(35, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(35, w.enemyCount);
    auto hasEnemy = [&](uint8_t x, uint8_t y, EnemyType t, uint8_t g) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnRoom == 0 && e.spawnX == x && e.spawnFeetRow == y &&
                e.type == t && e.spawnGroup == g) {
                return true;
            }
        }
        return false;
    };
    int goombas = 0, koopas = 0, paras = 0, piranhas = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        switch (w.enemies[i].type) {
            case EnemyType::Goomba: ++goombas; break;
            case EnemyType::Koopa: ++koopas; break;
            case EnemyType::ParatroopaGreen: ++paras; break;
            case EnemyType::PiranhaPlant: ++piranhas; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(21, goombas);
    TEST_ASSERT_EQUAL_INT(6, koopas);
    TEST_ASSERT_EQUAL_INT(4, paras);
    TEST_ASSERT_EQUAL_INT(4, piranhas);
    const uint8_t triples[7] = {22, 33, 68, 79, 106, 124, 138};
    for (uint8_t col : triples) {
        TEST_ASSERT_TRUE(hasEnemy(col, 13, EnemyType::Goomba, 1));
        TEST_ASSERT_TRUE(hasEnemy(col, 13, EnemyType::Goomba, 2));
        TEST_ASSERT_TRUE(hasEnemy(col, 13, EnemyType::Goomba, 3));
    }
    TEST_ASSERT_TRUE(hasEnemy(16, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(hasEnemy(127, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(hasEnemy(44, 13, EnemyType::Koopa, 1));
    TEST_ASSERT_TRUE(hasEnemy(44, 13, EnemyType::Koopa, 2));
    TEST_ASSERT_TRUE(hasEnemy(147, 13, EnemyType::Koopa, 1));
    TEST_ASSERT_TRUE(hasEnemy(147, 13, EnemyType::Koopa, 2));
    TEST_ASSERT_TRUE(hasEnemy(61, 13, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(hasEnemy(87, 13, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(hasEnemy(178, 13, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(hasEnemy(182, 9, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(hasEnemy(44, 10, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(hasEnemy(51, 10, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(hasEnemy(156, 7, EnemyType::PiranhaPlant, 0));
    TEST_ASSERT_TRUE(hasEnemy(163, 11, EnemyType::PiranhaPlant, 0));

    // 3 Turtle Cannons, no platforms/trampolines/hazards.
    TEST_ASSERT_EQUAL_INT(3, w.cannonCount);
    TEST_ASSERT_EQUAL_UINT8(111, w.cannons[0].tx);
    TEST_ASSERT_EQUAL_UINT8(11, w.cannons[0].ty);
    TEST_ASSERT_EQUAL_UINT8(2, w.cannons[0].heightTiles);
    TEST_ASSERT_EQUAL_UINT8(159, w.cannons[1].tx);
    TEST_ASSERT_EQUAL_UINT8(170, w.cannons[2].tx);
    TEST_ASSERT_TRUE(w.isCannonSolid(111, 11));
    TEST_ASSERT_TRUE(w.isCannonSolid(111, 12));
    TEST_ASSERT_FALSE(w.isCannonSolid(111, 10));
    TEST_ASSERT_TRUE(w.isCannonSolid(159, 12));
    TEST_ASSERT_TRUE(w.isCannonSolid(170, 11));
    TEST_ASSERT_EQUAL_INT(0, w.platformCount);
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(0, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.coralCount);

    // 4 holes clear rows 10..14.
    const int holes[4][2] = {{49, 2}, {92, 4}, {114, 2}, {152, 3}};
    for (const auto& h : holes) {
        for (int x = h[0]; x < h[0] + h[1]; ++x) {
            TEST_ASSERT_FALSE(w.isCellSolid(x, 13));
            TEST_ASSERT_FALSE(w.isCellSolid(x, 14));
        }
    }
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(207, 14));
    // Hard-block structures.
    for (int x = 89; x <= 93; ++x) TEST_ASSERT_TRUE(w.isCellSolid(x, 9));
    for (int y = 10; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(89, y));
    for (int y = 10; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(116, y));
    for (int y = 9; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(147, y));
    TEST_ASSERT_TRUE(w.isCellSolid(156, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(157, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(89, 8));
    // Staircase x=182 low=4: cols 182..186 heights 1..5.
    TEST_ASSERT_TRUE(w.isCellSolid(182, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(182, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(183, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(186, 8));
    TEST_ASSERT_FALSE(w.isCellSolid(186, 7));
    // Floating pillar cols 189..190 rows 5..10.
    for (int x = 189; x <= 190; ++x) {
        for (int y = 5; y <= 10; ++y) TEST_ASSERT_TRUE(w.isCellSolid(x, y));
        TEST_ASSERT_FALSE(w.isCellSolid(x, 4));
        TEST_ASSERT_FALSE(w.isCellSolid(x, 11));
    }
    TEST_ASSERT_TRUE(w.isCellSolid(199, 12));   // flagpole hard base
    // Pipes solid (2 cols x height), castles and flagpole art non-solid.
    TEST_ASSERT_TRUE(w.isCellSolid(44, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(45, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(51, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(52, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(156, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(157, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(163, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(164, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(2, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(205, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(199, 2));
    TEST_ASSERT_FALSE(w.isCellSolid(198, 3));

    // Warp: main pipe (156,7) down -> bonus room (16x15).
    w.enemyCount = 0;
    w.cannonCount = 0;
    w.teleportPlayerFeet(156.0f * 16.0f + 16.0f -
                             static_cast<float>(w.player.width) * 0.5f,
                         7.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeDown);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.roomDef().subRoom);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Underground);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underground);
    TEST_ASSERT_EQUAL_INT(16, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(26, w.blockCount);   // 25 plain + 1 ten-coin
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(14, 7)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(0, 5)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.isCellSolid(15, 3));    // exit shaft
    TEST_ASSERT_TRUE(w.isCellSolid(13, 11));
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    for (int x = 4; x <= 10; ++x) {
        TEST_ASSERT_TRUE(w.isCellSolid(x, 2));   // terrain brick ceiling
        TEST_ASSERT_EQUAL_INT(-1, w.findBlock(x, 2));
    }
    int bonusCoins = 0;
    for (int i = 0; i < w.coinCount; ++i) {
        if (w.coins[i].room == 1 && !w.coins[i].collected) ++bonusCoins;
    }
    TEST_ASSERT_EQUAL_INT(10, bonusCoins);

    // Bonus exit mouth (13,11): emerge on the main return pipe (163..164,
    // top row 11), centred on tile 164.
    w.teleportPlayerFeet(13.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         13.0f * 16.0f);
    w.player.onGround = true;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             164.0f * 16.0f - static_cast<float>(w.player.width) * 0.5f,
                             w.player.x);
    TEST_ASSERT_EQUAL_INT(6, w.blockCount);
}

void test_world51_hidden_one_up_and_checkpoint_flagpole(void) {
    // D4: the hidden 1-Up at (148,9) is always active.
    World w;
    w.debugStartInLevel(LevelId::World51);
    w.enemyCount = 0;
    w.cannonCount = 0;
    const int bi = w.findBlock(148, 9);
    TEST_ASSERT_TRUE(bi >= 0);
    TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::HiddenOneUp);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Active);
    TEST_ASSERT_TRUE(w.isCellSolid(148, 9));
    w.bumpBlockAt(148, 9);
    TEST_ASSERT_EQUAL_INT(1, activeItems(w));
    Item* item = nullptr;
    for (auto& it : w.items) {
        if (it.active) item = &it;
    }
    TEST_ASSERT_TRUE(item != nullptr);
    TEST_ASSERT_TRUE(item->type == ItemType::OneUp);
    stepN(w, 20);
    w.teleportPlayerFeet(item->x, item->y + 14.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(4, w.lives);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::OneUp));
    TEST_ASSERT_TRUE(hasOneUpPopup(w));

    // Checkpoint page 6 (col 96): respawn there after a death.
    World c;
    c.debugStartInLevel(LevelId::World51);
    c.enemyCount = 0;
    c.cannonCount = 0;
    c.teleportPlayerFeet(110.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    c.player.onGround = true;
    c.debugStep(InputState{});
    TEST_ASSERT_TRUE(c.cameraX >= 96.0f * 16.0f);
    c.hurtPlayerForTest();
    for (int i = 0; i < 300 && c.phase == Phase::Dying; ++i) {
        c.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(c.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, c.lives);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f + 2.0f, c.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f, c.cameraX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             c.player.y + static_cast<float>(c.player.height));

    // Flagpole (col 199) -> WORLD 5-2 card, keeping the hero's power form.
    World f;
    f.debugStartInLevel(LevelId::World51);
    f.enemyCount = 0;
    f.cannonCount = 0;
    f.player.big = true;
    f.player.height = kPlayerBigHeight;
    f.player.x = 199.0f * 16.0f + 8.0f - static_cast<float>(f.player.width);
    f.player.y = 150.0f;
    f.player.onGround = false;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.phase == Phase::FlagSlide);
    int guard = 0;
    while (f.phase != Phase::LevelComplete && guard++ < 2000) {
        f.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(f.phase == Phase::LevelComplete);
    InputState start;
    start.start = true;
    f.debugStep(start);
    TEST_ASSERT_TRUE(f.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(f.cardLevel() == LevelId::World52);
    stepN(f, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(f.phase == Phase::Playing);
    TEST_ASSERT_TRUE(f.level == LevelId::World52);
    TEST_ASSERT_TRUE(f.player.big);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World51) == LevelId::World52);
}

void test_world52_layout_rooms_blocks_and_warps(void) {
    World w;
    w.debugStartInLevel(LevelId::World52);
    TEST_ASSERT_TRUE(w.level == LevelId::World52);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("5-2", w.def().label);
    TEST_ASSERT_EQUAL_INT(5, w.def().world);
    TEST_ASSERT_EQUAL_INT(3, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(96, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(200, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(204, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_INT(2, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(128, w.def().coinHeavenExitX);
    TEST_ASSERT_EQUAL_INT(1, w.def().waterFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(32, w.def().waterFrenzyStartX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().waterFrenzyStopX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bulletFrenzyRoom);
    TEST_ASSERT_FALSE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(213, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(3, w.def().warpCount);
    // Room 1: water (64x15 Underwater sub-room). Room 2: Coin Heaven
    // (80x15 Athletic sub-room).
    TEST_ASSERT_TRUE(w.def().rooms[1].theme == RoomTheme::Underwater);
    TEST_ASSERT_EQUAL_INT(64, w.def().rooms[1].width);
    TEST_ASSERT_TRUE(w.def().rooms[1].subRoom);
    TEST_ASSERT_TRUE(w.def().rooms[2].theme == RoomTheme::Athletic);
    TEST_ASSERT_EQUAL_INT(80, w.def().rooms[2].width);
    TEST_ASSERT_TRUE(w.def().rooms[2].subRoom);

    // 55 blocks: 5 ?-coin (78..82 row 9), 43 bricks, 3 power bricks, 1 star,
    // 1 vine, 1 ten-coin, 1 hidden coin (84,9); no hidden 1-Up.
    TEST_ASSERT_EQUAL_INT(55, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(55, w.blockCount);
    int qCoin = 0, qPower = 0, plain = 0, power = 0, star = 0, vine = 0;
    int tenCoin = 0, hiddenCoin = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        switch (w.blocks[i].kind) {
            case BlockKind::QuestionCoin: ++qCoin; break;
            case BlockKind::QuestionPower: ++qPower; break;
            case BlockKind::Brick: ++plain; break;
            case BlockKind::PowerBrick: ++power; break;
            case BlockKind::StarBrick: ++star; break;
            case BlockKind::VineBrick: ++vine; break;
            case BlockKind::TenCoinBrick: ++tenCoin; break;
            case BlockKind::HiddenCoin: ++hiddenCoin; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(5, qCoin);
    TEST_ASSERT_EQUAL_INT(0, qPower);
    TEST_ASSERT_EQUAL_INT(43, plain);
    TEST_ASSERT_EQUAL_INT(3, power);
    TEST_ASSERT_EQUAL_INT(1, star);
    TEST_ASSERT_EQUAL_INT(1, vine);
    TEST_ASSERT_EQUAL_INT(1, tenCoin);
    TEST_ASSERT_EQUAL_INT(1, hiddenCoin);
    for (int x = 78; x <= 82; ++x) {
        TEST_ASSERT_TRUE(w.blocks[w.findBlock(x, 9)].kind == BlockKind::QuestionCoin);
    }
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(34, 5)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(142, 11)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(168, 9)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(125, 5)].kind == BlockKind::StarBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(85, 5)].kind == BlockKind::VineBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(141, 11)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(84, 9)].kind == BlockKind::HiddenCoin);

    // 73 coins: 12 main + 20 water + 41 Coin Heaven.
    TEST_ASSERT_EQUAL_INT(73, w.coinCount);
    int cMain = 0, cWater = 0, cHeaven = 0;
    for (int i = 0; i < w.coinCount; ++i) {
        if (w.coins[i].room == 0) ++cMain;
        else if (w.coins[i].room == 1) ++cWater;
        else if (w.coins[i].room == 2) ++cHeaven;
    }
    TEST_ASSERT_EQUAL_INT(12, cMain);
    TEST_ASSERT_EQUAL_INT(20, cWater);
    TEST_ASSERT_EQUAL_INT(41, cHeaven);

    // 24 EnemyDefs: 21 in the main room (18 stream entries + 3 Piranha).
    TEST_ASSERT_EQUAL_INT(24, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(21, w.enemyCount);
    auto hasEnemy = [&](uint8_t room, uint8_t x, uint8_t y, EnemyType t) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnRoom == room && e.spawnX == x && e.spawnFeetRow == y &&
                e.type == t) {
                return true;
            }
        }
        return false;
    };
    int goombas = 0, koopas = 0, redKoopas = 0, paras = 0, hammerBros = 0;
    int buzzies = 0, piranhas = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        switch (w.enemies[i].type) {
            case EnemyType::Goomba: ++goombas; break;
            case EnemyType::Koopa: ++koopas; break;
            case EnemyType::RedKoopa: ++redKoopas; break;
            case EnemyType::ParatroopaGreen: ++paras; break;
            case EnemyType::HammerBro: ++hammerBros; break;
            case EnemyType::Buzzy: ++buzzies; break;
            case EnemyType::PiranhaPlant: ++piranhas; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(4, goombas);
    TEST_ASSERT_EQUAL_INT(1, koopas);
    TEST_ASSERT_EQUAL_INT(1, redKoopas);
    TEST_ASSERT_EQUAL_INT(5, paras);
    TEST_ASSERT_EQUAL_INT(4, hammerBros);
    TEST_ASSERT_EQUAL_INT(3, buzzies);
    TEST_ASSERT_EQUAL_INT(3, piranhas);
    TEST_ASSERT_TRUE(hasEnemy(0, 23, 13, EnemyType::Koopa));
    TEST_ASSERT_TRUE(hasEnemy(0, 40, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(hasEnemy(0, 46, 10, EnemyType::HammerBro));
    TEST_ASSERT_TRUE(hasEnemy(0, 63, 11, EnemyType::Goomba));
    TEST_ASSERT_TRUE(hasEnemy(0, 65, 9, EnemyType::Goomba));
    TEST_ASSERT_TRUE(hasEnemy(0, 81, 8, EnemyType::HammerBro));
    TEST_ASSERT_TRUE(hasEnemy(0, 106, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(hasEnemy(0, 120, 9, EnemyType::HammerBro));
    TEST_ASSERT_TRUE(hasEnemy(0, 124, 5, EnemyType::HammerBro));
    TEST_ASSERT_TRUE(hasEnemy(0, 136, 13, EnemyType::Buzzy));
    TEST_ASSERT_TRUE(hasEnemy(0, 137, 13, EnemyType::Buzzy));
    TEST_ASSERT_TRUE(hasEnemy(0, 138, 13, EnemyType::Buzzy));
    TEST_ASSERT_TRUE(hasEnemy(0, 155, 13, EnemyType::Goomba));
    TEST_ASSERT_TRUE(hasEnemy(0, 156, 13, EnemyType::Goomba));
    TEST_ASSERT_TRUE(hasEnemy(0, 157, 5, EnemyType::RedKoopa));
    TEST_ASSERT_TRUE(hasEnemy(0, 163, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(hasEnemy(0, 166, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(hasEnemy(0, 186, 9, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(hasEnemy(0, 55, 10, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(hasEnemy(0, 115, 11, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(hasEnemy(0, 173, 11, EnemyType::PiranhaPlant));

    // 2 cannons, 1 trampoline (25,11), no platforms/currents in the main.
    TEST_ASSERT_EQUAL_INT(2, w.cannonCount);
    TEST_ASSERT_EQUAL_UINT8(17, w.cannons[0].tx);
    TEST_ASSERT_EQUAL_UINT8(7, w.cannons[0].ty);
    TEST_ASSERT_EQUAL_UINT8(2, w.cannons[0].heightTiles);
    TEST_ASSERT_EQUAL_UINT8(107, w.cannons[1].tx);
    TEST_ASSERT_EQUAL_UINT8(11, w.cannons[1].ty);
    TEST_ASSERT_TRUE(w.isCannonSolid(17, 7));
    TEST_ASSERT_TRUE(w.isCannonSolid(17, 8));
    TEST_ASSERT_FALSE(w.isCannonSolid(17, 6));
    TEST_ASSERT_TRUE(w.isCannonSolid(107, 11));
    TEST_ASSERT_TRUE(w.isCannonSolid(107, 12));
    TEST_ASSERT_EQUAL_INT(1, w.trampolineCount);
    TEST_ASSERT_EQUAL_UINT8(25, w.trampolines[0].tx);
    TEST_ASSERT_EQUAL_UINT8(11, w.trampolines[0].ty);
    TEST_ASSERT_TRUE(w.isCellSolid(25, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(25, 12));
    TEST_ASSERT_EQUAL_INT(0, w.platformCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);

    // Main terrain: 9 holes, ground, staircases, hard columns/rows, pipes,
    // castles non-solid, flagpole base hard.
    const int holes[9][2] = {
        {26, 3}, {66, 2}, {92, 4}, {127, 2}, {144, 7},
        {170, 3}, {175, 2}, {185, 1}, {188, 1},
    };
    for (const auto& h : holes) {
        for (int x = h[0]; x < h[0] + h[1]; ++x) {
            TEST_ASSERT_FALSE(w.isCellSolid(x, 13));
            TEST_ASSERT_FALSE(w.isCellSolid(x, 14));
        }
    }
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(212, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(12, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(12, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(15, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(44, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(44, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(47, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(47, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(62, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(65, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(65, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(183, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(183, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(184, 11));
    TEST_ASSERT_FALSE(w.isCellSolid(184, 10));
    for (int x = 16; x <= 18; ++x) TEST_ASSERT_TRUE(w.isCellSolid(x, 9));
    for (int y = 9; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(48, y));
    TEST_ASSERT_FALSE(w.isCellSolid(48, 8));
    for (int y = 11; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(49, y));
    TEST_ASSERT_FALSE(w.isCellSolid(49, 10));
    for (int y = 8; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(68, y));
    TEST_ASSERT_FALSE(w.isCellSolid(68, 7));
    for (int y = 7; y <= 12; ++y) {
        TEST_ASSERT_TRUE(w.isCellSolid(69, y));
        TEST_ASSERT_TRUE(w.isCellSolid(70, y));
    }
    for (int y = 10; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(129, y));
    TEST_ASSERT_FALSE(w.isCellSolid(129, 9));
    for (int y = 9; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(186, y));
    for (int y = 8; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(187, y));
    for (int y = 6; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(189, y));
    for (int y = 5; y <= 12; ++y) {
        TEST_ASSERT_TRUE(w.isCellSolid(190, y));
        TEST_ASSERT_TRUE(w.isCellSolid(191, y));
    }
    TEST_ASSERT_TRUE(w.isCellSolid(55, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(56, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(115, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(116, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(173, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(174, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(55, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(2, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(206, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(200, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(200, 2));

    // Warp 1: main pipe (55,10) down -> water room (room 1, 64x15).
    w.enemyCount = 0;
    w.cannonCount = 0;
    w.trampolineCount = 0;
    w.teleportPlayerFeet(55.0f * 16.0f + 16.0f -
                             static_cast<float>(w.player.width) * 0.5f,
                         10.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeDown);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.roomDef().subRoom);
    TEST_ASSERT_TRUE(w.roomDef().theme == RoomTheme::Underwater);
    TEST_ASSERT_TRUE(w.underwater());
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underwater);
    TEST_ASSERT_EQUAL_INT(64, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    // 3 Bloopers; 4 currents; 2 LargeLiftDown lifts.
    TEST_ASSERT_EQUAL_INT(3, w.enemyCount);
    for (int i = 0; i < w.enemyCount; ++i) {
        TEST_ASSERT_TRUE(w.enemies[i].type == EnemyType::Blooper);
        TEST_ASSERT_EQUAL_UINT8(13, w.enemies[i].spawnFeetRow);
    }
    TEST_ASSERT_EQUAL_INT(4, w.currentCount);
    const int cur[4][2] = {{21, 5}, {27, 5}, {37, 3}, {41, 3}};
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_EQUAL_UINT8(cur[i][0], w.currents[i].tx);
        TEST_ASSERT_EQUAL_UINT8(cur[i][1], w.currents[i].widthTiles);
    }
    TEST_ASSERT_EQUAL_INT(2, w.platformCount);
    const Platform& liftA = w.platforms[0];
    const Platform& liftB = w.platforms[1];
    TEST_ASSERT_TRUE(liftA.kind == PlatformKind::Vertical);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 22.0f * 16.0f, liftA.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, liftA.y);
    TEST_ASSERT_EQUAL_INT(64, liftA.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, liftA.minY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, liftA.maxY);
    TEST_ASSERT_TRUE(liftA.dir > 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, liftA.speed);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 28.0f * 16.0f, liftB.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 12.0f * 16.0f, liftB.y);
    TEST_ASSERT_EQUAL_INT(64, liftB.w);
    TEST_ASSERT_TRUE(liftB.dir > 0);
    // Water terrain: terrain controls, whirlpools, coral/water blocks,
    // water exit pipe (62,7..8).
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(21, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(22, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(25, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(26, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(27, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(27, 4));
    TEST_ASSERT_FALSE(w.isCellSolid(27, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(28, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(31, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(32, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(32, 4));
    TEST_ASSERT_TRUE(w.isCellSolid(32, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(37, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(38, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(39, 6));
    TEST_ASSERT_TRUE(w.isCellSolid(38, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(43, 8));
    TEST_ASSERT_FALSE(w.isCellSolid(42, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(44, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(50, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(53, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(54, 6));
    TEST_ASSERT_TRUE(w.isCellSolid(57, 6));
    TEST_ASSERT_TRUE(w.isCellSolid(59, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(60, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(62, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(62, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(61, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(63, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(0, 10));

    // Warp 2: water pipe mouth (62,7..8) -> emerge on the main return pipe
    // (cols 115..116, top row 11).
    w.teleportPlayerFeet(62.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         9.0f * 16.0f);
    w.player.onGround = false;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             116.0f * 16.0f - static_cast<float>(w.player.width) * 0.5f,
                             w.player.x);
}

void test_world52_vine_coin_heaven_exit(void) {
    World v;
    v.debugStartInLevel(LevelId::World52);
    v.enemyCount = 0;
    v.cannonCount = 0;
    v.trampolineCount = 0;
    const int bi = v.findBlock(85, 5);
    TEST_ASSERT_TRUE(bi >= 0);
    TEST_ASSERT_TRUE(v.blocks[bi].kind == BlockKind::VineBrick);
    v.bumpBlockAt(85, 5);
    TEST_ASSERT_TRUE(v.blocks[bi].state == BlockState::Used);
    TEST_ASSERT_EQUAL_INT(1, v.vineCount);
    TEST_ASSERT_TRUE(v.vines[0].active);
    v.vines[0].height = v.vines[0].targetHeight;

    // Warp 3: climb the vine at col 85 -> Coin Heaven (room 2).
    const float cx = 85.0f * 16.0f + 8.0f -
                     static_cast<float>(v.player.width) * 0.5f;
    v.teleportPlayerFeet(cx, 5.0f * 16.0f);
    v.player.onGround = true;
    InputState up;
    up.up = true;
    int guard = 0;
    while (v.room == 0 && guard++ < 500) v.debugStep(up);
    TEST_ASSERT_TRUE(guard < 500);
    TEST_ASSERT_EQUAL_UINT8(2, v.room);
    TEST_ASSERT_TRUE(v.inCoinHeaven());
    TEST_ASSERT_TRUE(v.phase == Phase::Playing);
    TEST_ASSERT_TRUE(v.roomDef().theme == RoomTheme::Athletic);
    TEST_ASSERT_TRUE(v.roomDef().subRoom);
    TEST_ASSERT_EQUAL_INT(80, v.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, v.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, v.enemyCount);
    TEST_ASSERT_EQUAL_INT(0, v.blockCount);
    // Cloud-block floor row 13 cols 0..61, entry hole col 4, exit gap 62..79.
    TEST_ASSERT_TRUE(v.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(v.isCellSolid(3, 13));
    TEST_ASSERT_FALSE(v.isCellSolid(4, 13));
    TEST_ASSERT_FALSE(v.isCellSolid(4, 14));
    TEST_ASSERT_TRUE(v.isCellSolid(5, 13));
    TEST_ASSERT_TRUE(v.isCellSolid(61, 13));
    TEST_ASSERT_FALSE(v.isCellSolid(62, 13));
    TEST_ASSERT_FALSE(v.isCellSolid(79, 13));
    int heavenCoins = 0;
    for (int i = 0; i < v.coinCount; ++i) {
        if (v.coins[i].room == 2) ++heavenCoins;
    }
    TEST_ASSERT_EQUAL_INT(41, heavenCoins);
    // RightPlatform at (16,10), 3 tiles wide, slides right to col 80.
    TEST_ASSERT_EQUAL_INT(1, v.platformCount);
    const Platform& rp = v.platforms[0];
    TEST_ASSERT_TRUE(rp.kind == PlatformKind::Right);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f * 16.0f, rp.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f, rp.y);
    TEST_ASSERT_EQUAL_INT(48, rp.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f * 16.0f, rp.minX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f * 16.0f, rp.maxX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, rp.speed);
    TEST_ASSERT_TRUE(rp.dir > 0);

    // Falling out of the cloud room uses coinHeavenExitX 128 (main col 128
    // + 40 px, camera on col 128); main blocks/vine state restored.
    v.player.y = World::kCoinHeavenExitY + 1.0f;
    v.player.onGround = false;
    v.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(0, v.room);
    TEST_ASSERT_FALSE(v.inCoinHeaven());
    TEST_ASSERT_TRUE(v.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 128.0f * 16.0f + 40.0f, v.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -static_cast<float>(v.player.height), v.player.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 128.0f * 16.0f, v.cameraX);
    TEST_ASSERT_EQUAL_INT(55, v.blockCount);
    TEST_ASSERT_EQUAL_INT(1, v.vineCount);
    const int bj = v.findBlock(85, 5);
    TEST_ASSERT_TRUE(bj >= 0);
    TEST_ASSERT_TRUE(v.blocks[bj].state == BlockState::Used);
}

void test_world52_water_frenzy_and_lift_carry(void) {
    // Water Cheep-cheep frenzy from col 32 (stop column -1: unreached).
    World f;
    f.debugStartInRoom(LevelId::World52, 1);
    f.enemyCount = 0;
    f.player.starTicks = 30000;
    stepN(f, 10);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.teleportPlayerFeet(44.0f * 16.0f + 2.0f, 8.0f * 16.0f);
    f.player.onGround = false;
    f.debugStep(InputState{});   // camera catches up
    TEST_ASSERT_TRUE(f.cameraX >= 32.0f * 16.0f);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.debugStep(InputState{});   // first spawn
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    const Enemy& e0 = f.enemies[0];
    TEST_ASSERT_TRUE(e0.type == EnemyType::CheepGray);
    TEST_ASSERT_TRUE(e0.spawned && e0.state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kWaterFrenzyYPos[0] + 8.0f, e0.baseY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             f.cameraX + 240.0f + World::kWaterFrenzyEdgeOffset -
                                 World::kCheepSwimSlow,
                             e0.x);
    stepN(f, 31);
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    stepN(f, 1);
    TEST_ASSERT_EQUAL_INT(2, f.enemyCount);
    TEST_ASSERT_TRUE(f.enemies[1].type == EnemyType::CheepRed);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kWaterFrenzyYPos[1] + 8.0f,
                             f.enemies[1].baseY);
    // Camera clamps at the right edge (col 49 < the SMB1 stop col 71): the
    // frenzy keeps spawning.
    f.teleportPlayerFeet(60.0f * 16.0f + 2.0f, 8.0f * 16.0f);
    f.player.onGround = false;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.cameraX >= 49.0f * 16.0f - 0.01f);
    TEST_ASSERT_TRUE(f.cameraX < 71.0f * 16.0f);
    f.enemies[0].state = EnemyState::Dead;
    f.enemies[1].state = EnemyState::Dead;
    stepN(f, 40);
    int active = 0;
    for (int i = 0; i < f.enemyCount; ++i) {
        if (f.enemies[i].state == EnemyState::Walk &&
            (f.enemies[i].type == EnemyType::CheepGray ||
             f.enemies[i].type == EnemyType::CheepRed)) {
            ++active;
        }
    }
    TEST_ASSERT_EQUAL_INT(1, active);

    // A swimming hero (onGround false) is carried/pushed by the water lift.
    World l;
    l.debugStartInRoom(LevelId::World52, 1);
    l.enemyCount = 0;
    l.player.starTicks = 30000;
    const Platform& p = l.platforms[0];
    l.teleportPlayerFeet(p.x + 24.0f, p.y);
    l.player.onGround = false;
    l.player.vy = 0.0f;
    const float feet0 = l.player.y + static_cast<float>(l.player.height);
    stepN(l, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f,
                             l.player.y + static_cast<float>(l.player.height) - feet0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, p.y,
                             l.player.y + static_cast<float>(l.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f + 2.0f, p.y);
    TEST_ASSERT_FALSE(l.player.onGround);

    // Land lifts keep requiring a grounded rider: an airborne hero is not
    // carried by the 1-3 horizontal lift.
    World land;
    land.debugStartInLevel(LevelId::World13);
    land.enemyCount = 0;
    const float lpx = land.platforms[1].x;
    land.teleportPlayerFeet(lpx + 24.0f, land.platforms[1].y);
    land.player.onGround = false;
    const float lx0 = land.player.x;
    stepN(land, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, lx0, land.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, lpx - 2.0f, land.platforms[1].x);
}

void test_world53_layout_blocks_and_coins(void) {
    World w;
    w.debugStartInLevel(LevelId::World53);
    TEST_ASSERT_TRUE(w.level == LevelId::World53);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("5-3", w.def().label);
    TEST_ASSERT_EQUAL_INT(5, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Athletic);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(65, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(152, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(157, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(164, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().bulletFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(18, w.def().bulletFrenzyStartX);
    TEST_ASSERT_EQUAL_INT(141, w.def().bulletFrenzyStopX);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);

    // One power-up ? at (59,10); 23 open coins; no hidden blocks.
    TEST_ASSERT_EQUAL_INT(1, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(1, w.blockCount);
    TEST_ASSERT_TRUE(w.blocks[0].kind == BlockKind::QuestionPower);
    TEST_ASSERT_EQUAL_INT(59, w.blocks[0].tx);
    TEST_ASSERT_EQUAL_INT(10, w.blocks[0].ty);
    TEST_ASSERT_TRUE(w.findBlock(59, 10) >= 0);
    TEST_ASSERT_EQUAL_INT(23, w.coinCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);

    // Terrain samples: start/end ground, gap at 16..128, islands, hard
    // staircase 138..143, flagpole base, non-solid decorative art.
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(16, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(16, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(128, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(128, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(129, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(163, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(40, 4));
    TEST_ASSERT_FALSE(w.isCellSolid(40, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(41, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(45, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(59, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(138, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(139, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(140, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(141, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(142, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(143, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(143, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(138, 8));
    TEST_ASSERT_FALSE(w.isCellSolid(140, 6));
    TEST_ASSERT_FALSE(w.isCellSolid(142, 4));
    TEST_ASSERT_FALSE(w.isCellSolid(2, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(152, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(18, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(152, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(152, 13));
    // Ledges.
    TEST_ASSERT_TRUE(w.isCellSolid(59, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(60, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(24, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(26, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(31, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(70, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(116, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(122, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(98, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(104, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(76, 6));
    TEST_ASSERT_TRUE(w.isCellSolid(50, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(65, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(113, 13));
}

void test_world53_enemies_and_two_tile_lifts(void) {
    World w;
    w.debugStartInLevel(LevelId::World53);
    TEST_ASSERT_EQUAL_INT(8, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(8, w.enemyCount);
    int goombas = 0, reds = 0, paras = 0;
    auto hasEnemy = [&](uint8_t x, uint8_t y, EnemyType t) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == y && e.type == t) return true;
        }
        return false;
    };
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        TEST_ASSERT_EQUAL_UINT8(0, e.spawnRoom);
        TEST_ASSERT_EQUAL_UINT8(0, e.spawnGroup);
        if (e.type == EnemyType::Goomba) ++goombas;
        if (e.type == EnemyType::RedKoopa) ++reds;
        if (e.type == EnemyType::ParatroopaRed) ++paras;
    }
    TEST_ASSERT_EQUAL_INT(3, goombas);
    TEST_ASSERT_EQUAL_INT(3, reds);
    TEST_ASSERT_EQUAL_INT(2, paras);
    TEST_ASSERT_TRUE(hasEnemy(30, 5, EnemyType::RedKoopa));
    TEST_ASSERT_TRUE(hasEnemy(44, 4, EnemyType::Goomba));
    TEST_ASSERT_TRUE(hasEnemy(46, 4, EnemyType::Goomba));
    TEST_ASSERT_TRUE(hasEnemy(74, 5, EnemyType::ParatroopaRed));
    TEST_ASSERT_TRUE(hasEnemy(80, 5, EnemyType::Goomba));
    TEST_ASSERT_TRUE(hasEnemy(110, 7, EnemyType::RedKoopa));
    TEST_ASSERT_TRUE(hasEnemy(114, 6, EnemyType::ParatroopaRed));
    TEST_ASSERT_TRUE(hasEnemy(133, 13, EnemyType::RedKoopa));

    // The 4 lifts are 2 tiles wide (32 px) in Normal and Hard Mode.
    TEST_ASSERT_EQUAL_INT(4, w.platformCount);
    const Platform& v = w.platforms[0];
    TEST_ASSERT_TRUE(v.kind == PlatformKind::Vertical);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 55.0f * 16.0f, v.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, v.y);
    TEST_ASSERT_EQUAL_INT(32, v.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, v.minY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, v.maxY);
    TEST_ASSERT_TRUE(v.dir > 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, v.speed);
    const int hx[3] = {86, 94, 131};
    const int hr[3] = {8, 9, 6};
    for (int i = 0; i < 3; ++i) {
        const Platform& p = w.platforms[1 + i];
        TEST_ASSERT_TRUE(p.kind == PlatformKind::Horizontal);
        TEST_ASSERT_EQUAL_INT(32, p.w);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(hx[i]) * 16.0f, p.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(hr[i]) * 16.0f, p.y);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(hx[i] - 3) * 16.0f, p.minX);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(hx[i]) * 16.0f, p.maxX);
        TEST_ASSERT_TRUE(p.dir < 0);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, p.speed);
    }

    // Hard Mode: Goombas load as Buzzy, lifts stay 32 px wide.
    World h;
    h.debugSetHardMode(true);
    h.debugStartInLevel(LevelId::World53);
    TEST_ASSERT_EQUAL_INT(8, h.enemyCount);
    int buzzies = 0, hGoombas = 0;
    for (int i = 0; i < h.enemyCount; ++i) {
        if (h.enemies[i].type == EnemyType::Buzzy) ++buzzies;
        if (h.enemies[i].type == EnemyType::Goomba) ++hGoombas;
    }
    TEST_ASSERT_EQUAL_INT(3, buzzies);
    TEST_ASSERT_EQUAL_INT(0, hGoombas);
    TEST_ASSERT_EQUAL_INT(4, h.platformCount);
    for (int i = 0; i < h.platformCount; ++i) {
        TEST_ASSERT_EQUAL_INT(32, h.platforms[i].w);
    }

    // Motion, wrap and carry match 1-3 (same window/speed).
    World o;
    o.debugStartInLevel(LevelId::World53);
    o.enemyCount = 0;
    o.player.starTicks = 30000;
    o.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f + 0.5f, o.platforms[0].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 86.0f * 16.0f - 0.5f, o.platforms[1].x);

    World hz;
    hz.debugStartInLevel(LevelId::World53);
    hz.enemyCount = 0;
    hz.player.starTicks = 30000;
    stepN(hz, 96);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 83.0f * 16.0f, hz.platforms[1].x);
    hz.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 86.0f * 16.0f, hz.platforms[1].x);

    World vq;
    vq.debugStartInLevel(LevelId::World53);
    vq.enemyCount = 0;
    vq.player.starTicks = 30000;
    stepN(vq, 224);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, vq.platforms[0].y);
    vq.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, vq.platforms[0].y);

    World c;
    c.debugStartInLevel(LevelId::World53);
    c.enemyCount = 0;
    c.player.starTicks = 30000;
    const float px = c.platforms[1].x;
    c.teleportPlayerFeet(px + 24.0f, c.platforms[1].y);
    c.player.onGround = true;
    const float startX = c.player.x;
    stepN(c, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startX - 2.0f, c.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, px - 2.0f, c.platforms[1].x);
}

void test_world53_bullet_bill_frenzy(void) {
    World f;
    f.debugStartInLevel(LevelId::World53);
    f.enemyCount = 0;
    f.player.starTicks = 30000;

    // Camera before col 18: no Bullet Bill.
    stepN(f, 10);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);

    // Stand on the (26..30,5) ledge: camera reaches col 23 >= the col 18
    // activation page.
    f.teleportPlayerFeet(30.0f * 16.0f + 2.0f, 5.0f * 16.0f);
    f.player.onGround = true;
    f.debugStep(InputState{});   // camera catches up this tick
    TEST_ASSERT_TRUE(f.cameraX >= 18.0f * 16.0f);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.debugStep(InputState{});   // first spawn (then moves this tick)
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    Enemy& e0 = f.enemies[0];
    TEST_ASSERT_TRUE(e0.type == EnemyType::BulletBill);
    TEST_ASSERT_TRUE(e0.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(e0.spawned);
    TEST_ASSERT_EQUAL_INT(14, e0.w);
    TEST_ASSERT_EQUAL_INT(14, e0.h);
    TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(e0.dir));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -World::kBulletBillSpeed, e0.vx);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, e0.vy);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        World::kBulletBillFrenzyYPos[0] + 8.0f + World::kBulletBillBarrelCenterOffset,
        e0.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, e0.y, e0.baseY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        f.cameraX + 240.0f + World::kBulletBillFrenzyEdgeOffset -
            World::kBulletBillSpeed,
        e0.x);
    TEST_ASSERT_TRUE(hasSfx(f, Sfx::Firework));

    // At most one frenzy bill: 60 ticks later still exactly one active.
    stepN(f, 60);
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    int active = 0;
    for (int i = 0; i < f.enemyCount; ++i) {
        if (f.enemies[i].state == EnemyState::Walk &&
            f.enemies[i].type == EnemyType::BulletBill) {
            ++active;
        }
    }
    TEST_ASSERT_EQUAL_INT(1, active);

    // Killing it lets the next one spawn on the next tick (the timer already
    // expired while the first bill was flying) with the next Y table entry.
    f.enemies[0].state = EnemyState::Dead;
    f.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    TEST_ASSERT_TRUE(f.enemies[0].state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        World::kBulletBillFrenzyYPos[1] + 8.0f + World::kBulletBillBarrelCenterOffset,
        f.enemies[0].y);

    // Past the col 141 Stop_Frenzy camera page no new bill spawns.
    f.enemyCount = 0;
    f.teleportPlayerFeet(148.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    f.player.onGround = true;
    f.debugStep(InputState{});   // camera catches up past col 141
    TEST_ASSERT_TRUE(f.cameraX >= 141.0f * 16.0f);
    f.enemyCount = 0;
    for (int i = 0; i < 120; ++i) f.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);

    // Y table cycles through all 8 entries without an immediate repeat and
    // restarts at the first entry when the level is re-entered.
    World y;
    y.debugStartInLevel(LevelId::World53);
    y.enemyCount = 0;
    y.player.starTicks = 30000;
    y.teleportPlayerFeet(30.0f * 16.0f + 2.0f, 5.0f * 16.0f);
    y.player.onGround = true;
    y.debugStep(InputState{});   // camera catches up
    float prevY = -1.0f;
    for (int k = 0; k < 9; ++k) {
        y.debugStep(InputState{});   // spawn (k = 0..7, then wrap)
        TEST_ASSERT_EQUAL_INT(1, y.enemyCount);
        Enemy& e = y.enemies[0];
        TEST_ASSERT_TRUE(e.state == EnemyState::Walk);
        const int idx = k & 7;
        const float expectY =
            World::kBulletBillFrenzyYPos[idx] + 8.0f +
            World::kBulletBillBarrelCenterOffset;
        TEST_ASSERT_FLOAT_WITHIN(0.01f, expectY, e.y);
        if (prevY >= 0.0f) {
            TEST_ASSERT_TRUE(std::fabs(e.y - prevY) > 1.0f);
        }
        prevY = e.y;
        stepN(y, 32);          // run the 32-tick timer out with the bill alive
        TEST_ASSERT_EQUAL_INT(1, y.enemyCount);
        y.enemies[0].state = EnemyState::Dead;
    }

    // Re-entering the level resets the timer/Y sequence.
    y.debugStartInLevel(LevelId::World53);
    y.enemyCount = 0;
    y.player.starTicks = 30000;
    y.teleportPlayerFeet(30.0f * 16.0f + 2.0f, 5.0f * 16.0f);
    y.player.onGround = true;
    y.debugStep(InputState{});
    y.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, y.enemyCount);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        World::kBulletBillFrenzyYPos[0] + 8.0f + World::kBulletBillBarrelCenterOffset,
        y.enemies[0].y);
}

void test_world53_checkpoint_flagpole_and_world54_card(void) {
    World w;
    w.debugStartInLevel(LevelId::World53);
    w.enemyCount = 0;
    w.player.starTicks = 30000;
    w.teleportPlayerFeet(78.0f * 16.0f, 6.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.cameraX >= 65.0f * 16.0f);
    w.player.starTicks = 0;   // allow the hurt test to cost a life
    w.hurtPlayerForTest();
    for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 65.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 65.0f * 16.0f, w.cameraX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));

    // Flagpole (col 152) -> WORLD 5-4 card, keeping power form.
    World f;
    f.debugStartInLevel(LevelId::World53);
    f.enemyCount = 0;
    f.player.starTicks = 30000;
    f.player.big = true;
    f.player.height = kPlayerBigHeight;
    f.player.x = 152.0f * 16.0f + 8.0f - static_cast<float>(f.player.width);
    f.player.y = 150.0f;
    f.player.onGround = false;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.phase == Phase::FlagSlide);
    int guard = 0;
    while (f.phase != Phase::LevelComplete && guard++ < 2000) {
        f.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(f.phase == Phase::LevelComplete);
    InputState start;
    start.start = true;
    f.debugStep(start);
    TEST_ASSERT_TRUE(f.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(f.cardLevel() == LevelId::World54);
    stepN(f, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(f.phase == Phase::Playing);
    TEST_ASSERT_TRUE(f.level == LevelId::World54);
    TEST_ASSERT_TRUE(f.player.big);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World53) == LevelId::World54);
}

void test_world54_layout_blocks_and_hazards(void) {
    World w;
    w.debugStartInLevel(LevelId::World54);
    TEST_ASSERT_TRUE(w.level == LevelId::World54);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("5-4", w.def().label);
    TEST_ASSERT_EQUAL_INT(5, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Castle);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Castle);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(-1, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(7, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(160, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bulletFrenzyRoom);

    // Counts: 1 power ? (23,3), 0 hidden, 0 enemies, 6 coins, 3 lifts,
    // 11 fire bars, 6 Podoboos, 4 lava pools.
    TEST_ASSERT_EQUAL_INT(1, w.blockCount);
    TEST_ASSERT_TRUE(w.blocks[0].kind == BlockKind::QuestionPower);
    TEST_ASSERT_EQUAL_INT(23, w.blocks[0].tx);
    TEST_ASSERT_EQUAL_INT(3, w.blocks[0].ty);
    TEST_ASSERT_TRUE(w.findBlock(23, 3) >= 0);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(6, w.coinCount);
    TEST_ASSERT_EQUAL_INT(3, w.platformCount);
    TEST_ASSERT_EQUAL_INT(11, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(6, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(4, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.coralCount);
    TEST_ASSERT_EQUAL_INT(0, w.cannonCount);
    const int coinCells[6][2] = {
        {102, 8}, {103, 8}, {104, 8}, {102, 12}, {103, 12}, {104, 12},
    };
    for (const auto& cc : coinCells) {
        bool found = false;
        for (int i = 0; i < w.coinCount; ++i) {
            if (w.coins[i].tx == cc[0] && w.coins[i].ty == cc[1]) found = true;
        }
        TEST_ASSERT_TRUE(found);
    }

    // Solidity samples from the castle map.
    TEST_ASSERT_TRUE(w.isCellSolid(0, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 2));
    TEST_ASSERT_FALSE(w.isCellSolid(16, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(34, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(82, 2));
    TEST_ASSERT_FALSE(w.isCellSolid(83, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(93, 2));
    TEST_ASSERT_FALSE(w.isCellSolid(99, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(115, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(159, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(0, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(2, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(3, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(4, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(16, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(18, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(19, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(27, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(28, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(23, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(32, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(33, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(34, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(34, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(37, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(73, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(37, 8));
    TEST_ASSERT_FALSE(w.isCellSolid(73, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(80, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(81, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(83, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(84, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(86, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(88, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(91, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(92, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(92, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(99, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(99, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(108, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(108, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(109, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(110, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(111, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(112, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(113, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(115, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(119, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(120, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(120, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(127, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(128, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(128, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(133, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(134, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(128, 10));    // bridge span
    TEST_ASSERT_TRUE(w.isCellSolid(140, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(128, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(140, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(141, 8));    // axe cell
    TEST_ASSERT_TRUE(w.isCellSolid(141, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(142, 3));
    TEST_ASSERT_TRUE(w.isCellSolid(142, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(142, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(143, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(144, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(144, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(153, 11));
    TEST_ASSERT_FALSE(w.isCellSolid(153, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(153, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(159, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(86, 2));     // rope lines non-solid
    TEST_ASSERT_FALSE(w.isCellSolid(86, 14));

    // 11 EmptyBlock hard fire-bar pivots (solid, not interactive blocks).
    const int empty[11][2] = {
        {23, 7}, {43, 13}, {49, 9}, {55, 5}, {55, 13}, {61, 9},
        {67, 13}, {73, 9}, {82, 6}, {92, 10}, {103, 11},
    };
    for (const auto& e : empty) {
        TEST_ASSERT_EQUAL_INT(-1, w.findBlock(e[0], e[1]));
        TEST_ASSERT_TRUE(w.isCellSolid(e[0], e[1]));
    }

    // All 23 E_CastleArea3 entries: 11 fire bars (incl. long (23,7) and fast
    // (103,11)), 6 Podoboos, 3 lifts, flame col 98, Bowser (world 5 ->
    // Lakitu) at (135,10), bridge 128/10/13, axe 141/8.
    const struct { uint8_t x, y, length, speed, dir; } bars[11] = {
        {49, 9, 0, 0, 1}, {55, 5, 0, 0, 1}, {61, 9, 0, 0, 1},
        {73, 9, 0, 0, 1}, {82, 6, 0, 0, 1}, {92, 10, 0, 0, 0},
        {23, 7, 1, 0, 0}, {43, 13, 0, 0, 0}, {55, 13, 0, 0, 0},
        {67, 13, 0, 0, 1}, {103, 11, 0, 1, 0},
    };
    for (int i = 0; i < 11; ++i) {
        TEST_ASSERT_EQUAL_INT(bars[i].length ? 12 : 6,
                              World::fireBarBallCount(w.fireBars[i].length));
        TEST_ASSERT_EQUAL_UINT8(
            bars[i].speed ? World::kFireBarSpeedFast : World::kFireBarSpeedSlow,
            w.fireBars[i].speed);
        TEST_ASSERT_EQUAL_INT(bars[i].dir ? -1 : 1, w.fireBars[i].dir);
        TEST_ASSERT_EQUAL_INT(bars[i].x, w.fireBars[i].tx);
        TEST_ASSERT_EQUAL_INT(bars[i].y, w.fireBars[i].ty);
    }
    const int pods[6][2] = {
        {16, 13}, {20, 13}, {30, 13}, {109, 13}, {113, 13}, {131, 13},
    };
    for (int i = 0; i < 6; ++i) {
        TEST_ASSERT_EQUAL_INT(pods[i][0], w.podoboos[i].tx);
        TEST_ASSERT_EQUAL_INT(pods[i][1], w.podoboos[i].ty);
    }
    const struct { uint8_t x, y, w, h; } pools[4] = {
        {16, 13, 16, 2}, {109, 13, 2, 2}, {113, 13, 2, 2}, {128, 13, 13, 2},
    };
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_EQUAL_UINT8(pools[i].x, w.lava[i].tx);
        TEST_ASSERT_EQUAL_UINT8(pools[i].y, w.lava[i].ty);
        TEST_ASSERT_EQUAL_UINT8(pools[i].w, w.lava[i].w);
        TEST_ASSERT_EQUAL_UINT8(pools[i].h, w.lava[i].h);
    }
    const Platform& up = w.platforms[0];
    const Platform& down = w.platforms[1];
    const Platform& hori = w.platforms[2];
    TEST_ASSERT_TRUE(up.kind == PlatformKind::Vertical);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 85.0f * 16.0f + 8.0f, up.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f, up.y);
    TEST_ASSERT_EQUAL_INT(32, up.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, up.minY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, up.maxY);
    TEST_ASSERT_TRUE(up.dir < 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, up.speed);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 88.0f * 16.0f + 8.0f, down.x);
    TEST_ASSERT_TRUE(down.dir > 0);
    TEST_ASSERT_EQUAL_INT(32, down.w);
    TEST_ASSERT_TRUE(hori.kind == PlatformKind::Horizontal);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, hori.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, hori.y);
    TEST_ASSERT_EQUAL_INT(32, hori.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, hori.minX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, hori.maxX);
    TEST_ASSERT_TRUE(hori.dir < 0);

    TEST_ASSERT_EQUAL_INT(98, w.def().flameSpawnX);
    TEST_ASSERT_EQUAL_INT(0, w.def().bossRoom);
    TEST_ASSERT_EQUAL_INT(135, w.def().bossX);
    TEST_ASSERT_EQUAL_INT(10, w.def().bossY);
    TEST_ASSERT_EQUAL_INT(141, w.def().axeX);
    TEST_ASSERT_EQUAL_INT(8, w.def().axeY);
    TEST_ASSERT_EQUAL_INT(128, w.def().bridgeX);
    TEST_ASSERT_EQUAL_INT(10, w.def().bridgeY);
    TEST_ASSERT_EQUAL_INT(13, w.def().bridgeWidth);
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_FALSE(w.boss.real);
    TEST_ASSERT_EQUAL_UINT8(5, w.boss.fakeKind);     // world 5 = Lakitu
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, w.boss.originX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f - 32.0f, w.boss.y);
    TEST_ASSERT_TRUE(w.axe.present);
    TEST_ASSERT_EQUAL_INT(141, w.axe.tx);
    TEST_ASSERT_EQUAL_INT(8, w.axe.ty);
    TEST_ASSERT_TRUE(w.bridge.present);
    TEST_ASSERT_EQUAL_UINT8(128, w.bridge.x);
    TEST_ASSERT_EQUAL_UINT8(10, w.bridge.y);
    TEST_ASSERT_EQUAL_UINT8(13, w.bridge.width);
    TEST_ASSERT_FALSE(w.bossAwake());
    TEST_ASSERT_FALSE(w.flameStreamArmed());

    // Coin pickup (6 cells) and the power-up block at (23,3).
    World p;
    p.debugStartInLevel(LevelId::World54);
    p.fireBarCount = 0;
    p.podobooCount = 0;
    p.lavaCount = 0;
    p.player.starTicks = 30000;
    p.bumpBlockAt(23, 3);
    TEST_ASSERT_EQUAL_INT(1, activeItems(p));
    for (auto& it : p.items) {
        if (it.active) TEST_ASSERT_TRUE(it.type == ItemType::Mushroom);
    }
    for (const auto& cc : coinCells) {
        p.teleportPlayerFeet(static_cast<float>(cc[0]) * 16.0f,
                             static_cast<float>(cc[1] + 1) * 16.0f);
        p.player.onGround = false;
        p.debugStep(InputState{});
    }
    TEST_ASSERT_EQUAL_UINT16(6, p.coinsCollected);
    TEST_ASSERT_TRUE(p.score >= 1200);
}

void test_world54_lifts_move_wrap_and_carry(void) {
    World w;
    w.debugStartInLevel(LevelId::World54);
    w.fireBarCount = 0;
    w.podobooCount = 0;
    w.lavaCount = 0;
    w.player.starTicks = 30000;
    w.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f - 0.5f, w.platforms[0].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f + 0.5f, w.platforms[1].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f - 0.5f, w.platforms[2].x);

    World q;
    q.debugStartInLevel(LevelId::World54);
    q.fireBarCount = 0;
    q.podobooCount = 0;
    q.lavaCount = 0;
    q.player.starTicks = 30000;
    stepN(q, 288);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, q.platforms[0].y);
    q.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, q.platforms[0].y);

    World d;
    d.debugStartInLevel(LevelId::World54);
    d.fireBarCount = 0;
    d.podobooCount = 0;
    d.lavaCount = 0;
    d.player.starTicks = 30000;
    stepN(d, 96);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, d.platforms[1].y);
    d.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, d.platforms[1].y);

    World h;
    h.debugStartInLevel(LevelId::World54);
    h.fireBarCount = 0;
    h.podobooCount = 0;
    h.lavaCount = 0;
    h.player.starTicks = 30000;
    stepN(h, 96);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, h.platforms[2].x);
    h.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, h.platforms[2].x);

    World c;
    c.debugStartInLevel(LevelId::World54);
    c.fireBarCount = 0;
    c.podobooCount = 0;
    c.lavaCount = 0;
    c.player.starTicks = 30000;
    const float py = c.platforms[0].y;
    c.teleportPlayerFeet(c.platforms[0].x + 16.0f, py);
    c.player.onGround = true;
    const float startY = c.player.y;
    stepN(c, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startY - 2.0f, c.player.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, py - 2.0f, c.platforms[0].y);
}

void test_world54_secondary_hard_flame_params(void) {
    // Only 5-3/5-4 carry the SMB1 SecondaryHardMode flag; 2-4/4-4 keep the
    // primary-only parameters.
    TEST_ASSERT_TRUE(levelDef(LevelId::World53).secondaryHardMode);
    TEST_ASSERT_TRUE(levelDef(LevelId::World54).secondaryHardMode);
    TEST_ASSERT_FALSE(levelDef(LevelId::World24).secondaryHardMode);
    TEST_ASSERT_FALSE(levelDef(LevelId::World44).secondaryHardMode);
    TEST_ASSERT_FALSE(levelDef(LevelId::World14).secondaryHardMode);

    // 5-4 Normal Mode still has secondary on: breath timer $40 - $10 = $30.
    World w;
    w.debugStartInLevel(LevelId::World54);
    w.fireBarCount = 0;
    w.podobooCount = 0;
    w.lavaCount = 0;
    w.player.starTicks = 30000;
    TEST_ASSERT_FALSE(w.hardMode());
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks - World::kFlameTimerHardCut,
                            w.boss.breathTimer);

    // Edge stream: first flame row 144, moved by the $60 force (0 - $60 =
    // $A0; 11 px over 8 ticks vs 10 px with $40).
    w.teleportPlayerFeet(100.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});   // camera catches up (col 80)
    TEST_ASSERT_TRUE(w.cameraX >= 1280.0f);
    w.debugStep(InputState{});   // stream arms and fires the first flame
    TEST_ASSERT_TRUE(w.flameStreamArmed());
    Flame* first = nullptr;
    for (auto& f : w.flames) {
        if (f.active) first = &f;
    }
    TEST_ASSERT_TRUE(first != nullptr);
    TEST_ASSERT_EQUAL_INT(144, first->targetY);
    const float spawnX = w.cameraX + 240.0f + World::kFlameEdgeOffset;
    TEST_ASSERT_FLOAT_WITHIN(0.01f, spawnX - 2.0f, first->x);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(0 - 0x60), first->moveForce);
    stepN(w, 7);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, spawnX - 11.0f, first->x);

    // Cadence: FlameTimerData[0] + $20 - $10 = 207 ticks between stream
    // flames.
    World c;
    c.debugStartInLevel(LevelId::World54);
    c.fireBarCount = 0;
    c.podobooCount = 0;
    c.lavaCount = 0;
    c.player.starTicks = 30000;
    c.teleportPlayerFeet(100.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    c.player.onGround = true;
    c.debugStep(InputState{});
    c.debugStep(InputState{});
    const int hardTimer = static_cast<int>(World::kFlameTimerData[0]) +
                          static_cast<int>(World::kFlameTimerBase) -
                          static_cast<int>(World::kFlameTimerHardCut);
    TEST_ASSERT_EQUAL_INT(207, hardTimer);
    stepN(c, hardTimer);
    int second = 0;
    for (const auto& f : c.flames) {
        if (f.active && f.targetY == 128) ++second;
    }
    TEST_ASSERT_EQUAL_INT(0, second);
    c.debugStep(InputState{});
    for (const auto& f : c.flames) {
        if (f.active && f.targetY == 128) ++second;
    }
    TEST_ASSERT_EQUAL_INT(1, second);

    // Boss breath timing: wakes with the cut timer ($30 -> $2F) and breathes
    // after 48 ticks, reloading $30.
    World b;
    b.debugStartInLevel(LevelId::World54);
    b.fireBarCount = 0;
    b.podobooCount = 0;
    b.lavaCount = 0;
    b.player.starTicks = 30000;
    b.teleportPlayerFeet(124.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    b.player.onGround = true;
    b.debugStep(InputState{});   // camera catches up
    TEST_ASSERT_FALSE(b.bossAwake());
    b.debugStep(InputState{});   // wakes Bowser; stream cleared
    TEST_ASSERT_TRUE(b.bossAwake());
    TEST_ASSERT_FALSE(b.flameStreamArmed());
    TEST_ASSERT_EQUAL_UINT8(
        World::kBossBreathTicks - World::kFlameTimerHardCut - 1,
        b.boss.breathTimer);
    for (auto& f : b.flames) f.active = false;
    stepN(b, 46);
    bool breath = false;
    for (const auto& f : b.flames) {
        if (f.active) breath = true;
    }
    TEST_ASSERT_FALSE(breath);
    b.debugStep(InputState{});
    for (const auto& f : b.flames) {
        if (f.active) breath = true;
    }
    TEST_ASSERT_TRUE(breath);
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks - World::kFlameTimerHardCut,
                            b.boss.breathTimer);

    // Normal 2-4 is unaffected: $40 breath timer, $40 move force (10 px over
    // 8 ticks) and the uncut 223-tick stream cadence.
    World n;
    n.debugStartInLevel(LevelId::World24);
    n.fireBarCount = 0;
    n.podobooCount = 0;
    n.player.starTicks = 30000;
    TEST_ASSERT_FALSE(n.hardMode());
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks, n.boss.breathTimer);
    n.teleportPlayerFeet(100.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    n.player.onGround = true;
    n.debugStep(InputState{});
    n.debugStep(InputState{});
    Flame* nf = nullptr;
    for (auto& f : n.flames) {
        if (f.active) nf = &f;
    }
    TEST_ASSERT_TRUE(nf != nullptr);
    const float nSpawnX = n.cameraX + 240.0f + World::kFlameEdgeOffset;
    TEST_ASSERT_FLOAT_WITHIN(0.01f, nSpawnX - 2.0f, nf->x);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(0 - 0x40), nf->moveForce);
    stepN(n, 7);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, nSpawnX - 10.0f, nf->x);

    World nc;
    nc.debugStartInLevel(LevelId::World24);
    nc.fireBarCount = 0;
    nc.podobooCount = 0;
    nc.player.starTicks = 30000;
    nc.teleportPlayerFeet(100.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    nc.player.onGround = true;
    nc.debugStep(InputState{});
    nc.debugStep(InputState{});
    const int normalTimer = static_cast<int>(World::kFlameTimerData[0]) +
                            static_cast<int>(World::kFlameTimerBase);
    TEST_ASSERT_EQUAL_INT(223, normalTimer);
    stepN(nc, normalTimer);
    int nSecond = 0;
    for (const auto& f : nc.flames) {
        if (f.active && f.targetY == 128) ++nSecond;
    }
    TEST_ASSERT_EQUAL_INT(0, nSecond);
    nc.debugStep(InputState{});
    for (const auto& f : nc.flames) {
        if (f.active && f.targetY == 128) ++nSecond;
    }
    TEST_ASSERT_EQUAL_INT(1, nSecond);

    // Normal 4-4: flag false, uncut breath timer.
    World q;
    q.debugStartInLevel(LevelId::World44);
    q.player.starTicks = 30000;
    TEST_ASSERT_FALSE(q.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks, q.boss.breathTimer);
}

void test_world54_boss_axe_and_world61_card_keeping_power(void) {
    // Unlock the session world select (world 8 ending dismissed with B) and
    // pick world 5, then play 5-4 without clearing the session state.
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugStartBossRoom(8, 30, 11, 33, 10, 26, 11, 8);
    w.triggerAxeForTest();
    for (int i = 0; i < 400 && w.phase == Phase::CastleVictory; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    stepN(w, World::kCastleMessageTicks * 5);
    TEST_ASSERT_EQUAL_UINT8(4, w.castleMessageStage());
    InputState bIn;
    bIn.run = true;
    w.debugStep(bIn);
    TEST_ASSERT_TRUE(w.phase == Phase::Title);
    TEST_ASSERT_TRUE(w.hardModeUnlocked());
    w.debugStep(InputState{});   // release B
    for (int i = 0; i < 4; ++i) {  // world select 1 -> 5
        w.debugStep(bIn);
        w.debugStep(InputState{});
    }
    TEST_ASSERT_EQUAL_UINT8(5, w.worldSelect());

    w.debugStartInLevel(LevelId::World54);
    TEST_ASSERT_TRUE(w.hardModeUnlocked());
    TEST_ASSERT_EQUAL_UINT8(5, w.worldSelect());
    w.fireBarCount = 0;
    w.podobooCount = 0;
    w.lavaCount = 0;
    w.player.starTicks = 30000;
    TEST_ASSERT_TRUE(w.level == LevelId::World54);
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_FALSE(w.boss.real);
    TEST_ASSERT_EQUAL_UINT8(5, w.boss.fakeKind);
    TEST_ASSERT_FALSE(w.bossAwake());
    TEST_ASSERT_FALSE(w.flameStreamArmed());

    // Touch the axe from the pillar top (feet row 9): collapse, fall,
    // 3-line retainer message, then the WORLD 6-1 card keeping the hero's
    // power form (SMB1 moves on to world 6).
    w.teleportPlayerFeet(141.0f * 16.0f + 2.0f, 9.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.axe.collected);
    TEST_ASSERT_TRUE(w.phase == Phase::CastleVictory);
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    stepN(w, World::kBridgeCollapseTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.bridge.removed);
    TEST_ASSERT_FALSE(w.isBridgeSolid(140, 10));
    TEST_ASSERT_TRUE(w.isBridgeSolid(139, 10));
    int guard = 0;
    while (w.phase == Phase::CastleVictory && guard++ < 600) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    TEST_ASSERT_FALSE(w.castleEnding());
    TEST_ASSERT_EQUAL_UINT8(13, w.bridge.removed);
    TEST_ASSERT_FALSE(w.boss.active);
    TEST_ASSERT_EQUAL_UINT8(0, w.castleMessageStage());
    w.score = 4321;
    w.coinsCollected = 13;
    w.lives = 2;
    stepN(w, World::kCastleMessageTicks);
    stepN(w, World::kCastleMessageTicks);
    stepN(w, World::kCastleMessageTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_FALSE(w.castleEnding());
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World61);
    // The run state is kept across the retainer message.
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_EQUAL_UINT32(4321, w.score);
    TEST_ASSERT_EQUAL_UINT16(13, w.coinsCollected);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World61);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("6-1", w.def().label);
    TEST_ASSERT_TRUE(w.player.big);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World54) == LevelId::World61);
    // Session Hard Mode unlock and world selection survive.
    TEST_ASSERT_TRUE(w.hardModeUnlocked());
    TEST_ASSERT_EQUAL_UINT8(5, w.worldSelect());
}

void test_world5_world_select_launches_world51(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugStartBossRoom(8, 30, 11, 33, 10, 26, 11, 8);
    w.triggerAxeForTest();
    for (int i = 0; i < 400 && w.phase == Phase::CastleVictory; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    stepN(w, World::kCastleMessageTicks * 5);
    TEST_ASSERT_EQUAL_UINT8(4, w.castleMessageStage());
    InputState bIn;
    bIn.run = true;
    w.debugStep(bIn);
    TEST_ASSERT_TRUE(w.phase == Phase::Title);
    TEST_ASSERT_TRUE(w.hardModeUnlocked());
    w.debugStep(InputState{});   // release B
    for (int i = 0; i < 4; ++i) {  // 1 -> 5
        w.debugStep(bIn);
        w.debugStep(InputState{});
    }
    TEST_ASSERT_EQUAL_UINT8(5, w.worldSelect());
    InputState startIn;
    startIn.start = true;
    w.debugStep(startIn);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World51);
    TEST_ASSERT_TRUE(w.hardMode());
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World51);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("5-1", w.def().label);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World44) == LevelId::World51);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World51) == LevelId::World52);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World52) == LevelId::World53);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World53) == LevelId::World54);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World54) == LevelId::World61);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World61) == LevelId::World62);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World62) == LevelId::World63);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World63) == LevelId::World64);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World64) == LevelId::World71);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World71) == LevelId::World72);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World72) == LevelId::World73);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World73) == LevelId::World74);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World74) == LevelId::World81);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World81) == LevelId::World82);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World82) == LevelId::World83);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World83) == LevelId::World84);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World84) == LevelId::World11);
}

// ---------------------------------------------------------------------------
// World 6: 6-1, 6-2, 6-3, 6-4 (S1-S7, D1-D9)
// ---------------------------------------------------------------------------

void test_world6_progression_ids_and_capacities(void) {
    TEST_ASSERT_EQUAL_INT(20, static_cast<int>(LevelId::World61));
    TEST_ASSERT_EQUAL_INT(21, static_cast<int>(LevelId::World62));
    TEST_ASSERT_EQUAL_INT(22, static_cast<int>(LevelId::World63));
    TEST_ASSERT_EQUAL_INT(23, static_cast<int>(LevelId::World64));
    TEST_ASSERT_EQUAL_INT(32, static_cast<int>(LevelId::Count));

    const LevelId w6[4] = {LevelId::World61, LevelId::World62,
                           LevelId::World63, LevelId::World64};
    const char* labels[4] = {"6-1", "6-2", "6-3", "6-4"};
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_EQUAL_STRING(labels[i], levelDef(w6[i]).label);
        TEST_ASSERT_EQUAL_INT(6, levelDef(w6[i]).world);
        TEST_ASSERT_TRUE(levelDef(w6[i]).secondaryHardMode);
    }
    TEST_ASSERT_EQUAL_INT(184, levelDef(LevelId::World61).lakituStopX);
    TEST_ASSERT_EQUAL_INT(-1, levelDef(LevelId::World62).lakituStopX);
    TEST_ASSERT_EQUAL_INT(-1, levelDef(LevelId::World63).lakituStopX);
    TEST_ASSERT_EQUAL_INT(-1, levelDef(LevelId::World64).lakituStopX);
    TEST_ASSERT_FALSE(levelDef(LevelId::World51).secondaryHardMode);
    TEST_ASSERT_FALSE(levelDef(LevelId::World52).secondaryHardMode);
    TEST_ASSERT_TRUE(levelDef(LevelId::World53).secondaryHardMode);
    TEST_ASSERT_TRUE(levelDef(LevelId::World54).secondaryHardMode);

    TEST_ASSERT_TRUE(nextLevel(LevelId::World54) == LevelId::World61);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World61) == LevelId::World62);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World62) == LevelId::World63);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World63) == LevelId::World64);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World64) == LevelId::World71);

    // D2 capacities: 6-3 has 16 platforms, 6-2 main needs 39 enemies
    // (42 total) and 100 open coins.
    TEST_ASSERT_EQUAL_INT(16, World::kMaxPlatforms);
    TEST_ASSERT_EQUAL_INT(64, World::kMaxEnemies);
    TEST_ASSERT_EQUAL_INT(100, World::kMaxCoins);
    TEST_ASSERT_EQUAL_INT(42, levelDef(LevelId::World62).enemyCount);
    TEST_ASSERT_TRUE(World::kMaxEnemies >= 62);   // 8-1 main room table size
    TEST_ASSERT_TRUE(levelDef(LevelId::World62).coinCount <= World::kMaxCoins);
    TEST_ASSERT_TRUE(levelDef(LevelId::World63).platformCount <= World::kMaxPlatforms);
}

void test_world61_layout_blocks_and_coins(void) {
    World w;
    w.debugStartInLevel(LevelId::World61);
    TEST_ASSERT_TRUE(w.level == LevelId::World61);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("6-1", w.def().label);
    TEST_ASSERT_EQUAL_INT(6, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Night);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(199, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(96, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(186, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(192, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(0, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(184, w.def().lakituStopX);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);

    // 31 kBlocks (4 ?: 3 coin + 1 power; 22 plain bricks; PowerBrick (36,5);
    // 2 TenCoinBrick; 2 HiddenCoin) + 1 hidden 1-Up (90,8).
    TEST_ASSERT_EQUAL_INT(31, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(32, w.blockCount);
    int qCoin = 0, qPower = 0, plain = 0, power = 0, ten = 0, hidden = 0;
    int oneUp = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        switch (w.blocks[i].kind) {
            case BlockKind::QuestionCoin: ++qCoin; break;
            case BlockKind::QuestionPower: ++qPower; break;
            case BlockKind::Brick: ++plain; break;
            case BlockKind::PowerBrick: ++power; break;
            case BlockKind::TenCoinBrick: ++ten; break;
            case BlockKind::HiddenCoin: ++hidden; break;
            case BlockKind::HiddenOneUp: ++oneUp; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(3, qCoin);
    TEST_ASSERT_EQUAL_INT(1, qPower);
    TEST_ASSERT_EQUAL_INT(22, plain);
    TEST_ASSERT_EQUAL_INT(1, power);
    TEST_ASSERT_EQUAL_INT(2, ten);
    TEST_ASSERT_EQUAL_INT(2, hidden);
    TEST_ASSERT_EQUAL_INT(1, oneUp);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(16, 9)].kind == BlockKind::QuestionCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(17, 9)].kind == BlockKind::QuestionCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(131, 8)].kind == BlockKind::QuestionCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(130, 8)].kind == BlockKind::QuestionPower);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(36, 5)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(37, 5)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(43, 9)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(152, 9)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(113, 5)].kind == BlockKind::HiddenCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(113, 9)].kind == BlockKind::HiddenCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(90, 8)].kind == BlockKind::HiddenOneUp);
    TEST_ASSERT_EQUAL_INT(1, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_UINT8(0, w.def().hiddenBlocks[0].room);
    TEST_ASSERT_EQUAL_UINT8(90, w.def().hiddenBlocks[0].x);
    TEST_ASSERT_EQUAL_UINT8(8, w.def().hiddenBlocks[0].y);

    // 8 open-air coins.
    TEST_ASSERT_EQUAL_INT(8, w.coinCount);
    const int coinCells[8][2] = {
        {62, 9}, {63, 9}, {64, 9}, {76, 7}, {77, 7},
        {105, 8}, {106, 8}, {107, 8},
    };
    for (const auto& cc : coinCells) {
        bool found = false;
        for (int i = 0; i < w.coinCount; ++i) {
            if (w.coins[i].tx == cc[0] && w.coins[i].ty == cc[1]) found = true;
        }
        TEST_ASSERT_TRUE(found);
    }
    TEST_ASSERT_EQUAL_INT(0, w.platformCount);
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(0, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.coralCount);
    TEST_ASSERT_EQUAL_INT(0, w.cannonCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().textCount);

    // Terrain samples (ground, holes, hard steps/columns/stairs, brick rows,
    // the 102 pipe, non-solid castle/flag/hill/cloud art).
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(19, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(22, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(37, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(155, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(198, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(20, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(20, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(31, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(36, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(149, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(154, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(127, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(133, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(174, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(175, 14));
    const int hard[12][2] = {
        {26, 12}, {29, 11}, {32, 10}, {35, 9}, {37, 9}, {73, 9},
        {89, 6}, {176, 5}, {177, 12}, {69, 12}, {126, 8}, {186, 12},
    };
    for (const auto& hc : hard) TEST_ASSERT_TRUE(w.isCellSolid(hc[0], hc[1]));
    const int hardAbove[12][2] = {
        {26, 11}, {29, 10}, {32, 9}, {35, 8}, {37, 8}, {73, 8},
        {89, 5}, {176, 4}, {69, 11}, {126, 7}, {143, 11}, {186, 11},
    };
    for (const auto& hc : hardAbove) TEST_ASSERT_FALSE(w.isCellSolid(hc[0], hc[1]));
    for (int x = 130; x <= 134; ++x) TEST_ASSERT_TRUE(w.isCellSolid(x, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(129, 12));
    for (int x = 102; x <= 103; ++x) {
        for (int y = 10; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(x, y));
    }
    TEST_ASSERT_FALSE(w.isCellSolid(101, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(104, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(0, 5));      // start castle art
    TEST_ASSERT_FALSE(w.isCellSolid(5, 8));      // foreground wall art
    TEST_ASSERT_FALSE(w.isCellSolid(186, 2));    // flag ball
    TEST_ASSERT_FALSE(w.isCellSolid(186, 5));    // flag pole
    TEST_ASSERT_FALSE(w.isCellSolid(192, 8));    // end castle art
    TEST_ASSERT_FALSE(w.isCellSolid(49, 11));    // hill art
    TEST_ASSERT_FALSE(w.isCellSolid(19, 2));     // cloud art
    // Hidden blocks are solid once loaded.
    TEST_ASSERT_TRUE(w.isCellSolid(90, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(113, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(113, 9));
}

void test_world61_enemies_lakitu_stop_and_checkpoint_flagpole(void) {
    World w;
    w.debugStartInLevel(LevelId::World61);
    TEST_ASSERT_EQUAL_INT(3, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(3, w.enemyCount);
    for (int i = 0; i < w.enemyCount; ++i) {
        TEST_ASSERT_EQUAL_UINT8(0, w.enemies[i].spawnRoom);
        TEST_ASSERT_EQUAL_UINT8(0, w.enemies[i].spawnGroup);
    }
    TEST_ASSERT_TRUE(w.enemies[0].type == EnemyType::Lakitu);
    TEST_ASSERT_EQUAL_UINT8(32, w.enemies[0].spawnX);
    TEST_ASSERT_EQUAL_UINT8(4, w.enemies[0].spawnFeetRow);
    TEST_ASSERT_TRUE(w.enemies[1].type == EnemyType::Lakitu);
    TEST_ASSERT_EQUAL_UINT8(112, w.enemies[1].spawnX);
    TEST_ASSERT_EQUAL_UINT8(4, w.enemies[1].spawnFeetRow);
    TEST_ASSERT_TRUE(w.enemies[2].type == EnemyType::PiranhaPlant);
    TEST_ASSERT_EQUAL_UINT8(102, w.enemies[2].spawnX);
    TEST_ASSERT_EQUAL_UINT8(10, w.enemies[2].spawnFeetRow);
    for (int x = 102; x <= 103; ++x) {
        for (int y = 10; y <= 12; ++y) TEST_ASSERT_TRUE(w.isCellSolid(x, y));
    }

    // No Lakitu at camera 0 (trigger: cameraX + 240 + 48 >= col 32 * 16 =
    // 512, i.e. camera >= 224 px).
    stepN(w, 5);
    TEST_ASSERT_FALSE(w.enemies[0].spawned);
    TEST_ASSERT_FALSE(w.enemies[1].spawned);
    w.teleportPlayerFeet(21.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});           // camera catches up (col 15)
    TEST_ASSERT_TRUE(w.cameraX >= 224.0f);
    TEST_ASSERT_FALSE(w.enemies[0].spawned);
    w.debugStep(InputState{});           // first Lakitu spawns
    TEST_ASSERT_TRUE(w.enemies[0].spawned);
    TEST_ASSERT_TRUE(w.enemies[0].state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        w.cameraX + 240.0f + World::kLakituEdgeOffset, w.enemies[0].x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, World::kLakituTopY, w.enemies[0].y);
    TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(w.enemies[0].dir));
    TEST_ASSERT_FALSE(w.enemies[1].spawned);

    // Second Lakitu triggers once camera >= col 94 (col 112 * 16 - 288).
    w.teleportPlayerFeet(100.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});           // camera catches up
    TEST_ASSERT_TRUE(w.cameraX >= 94.0f * 16.0f);
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.enemies[1].spawned);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        w.cameraX + 240.0f + World::kLakituEdgeOffset, w.enemies[1].x);

    // D7 lakituStopX 184: past cameraX + 240 + 48 >= 184 * 16 = 2944 no
    // unspawned Lakitu ever appears.
    World s;
    s.debugStartInLevel(LevelId::World61);
    s.teleportPlayerFeet(190.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    s.player.onGround = true;
    s.debugStep(InputState{});
    TEST_ASSERT_TRUE(s.cameraX + 240.0f + 48.0f >= 184.0f * 16.0f);
    stepN(s, 200);
    TEST_ASSERT_FALSE(s.enemies[0].spawned);
    TEST_ASSERT_FALSE(s.enemies[1].spawned);
    TEST_ASSERT_TRUE(s.enemies[0].state == EnemyState::Inactive);
    TEST_ASSERT_TRUE(s.enemies[1].state == EnemyState::Inactive);

    // An already spawned Lakitu keeps its behaviour past the stop, and a
    // defeated one does not respawn there.
    World k;
    k.debugStartInLevel(LevelId::World61);
    k.teleportPlayerFeet(21.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    k.player.onGround = true;
    k.debugStep(InputState{});
    k.debugStep(InputState{});
    TEST_ASSERT_TRUE(k.enemies[0].spawned);
    k.player.x = 190.0f * 16.0f + 2.0f;
    k.player.y = 13.0f * 16.0f - static_cast<float>(k.player.height);
    k.player.vx = 0.0f;
    k.player.vy = 0.0f;
    k.player.onGround = true;
    k.enemies[0].x = k.player.x;  // the active Lakitu follows to the new screen
    k.debugStep(InputState{});
    TEST_ASSERT_TRUE(k.cameraX + 240.0f + 48.0f >= 184.0f * 16.0f);
    const float lx = k.enemies[0].x;
    k.enemies[0].lakituEggTimer = 1;
    stepN(k, 2);
    TEST_ASSERT_TRUE(k.enemies[0].state == EnemyState::Walk);
    TEST_ASSERT_TRUE(k.enemies[0].x != lx);
    TEST_ASSERT_EQUAL_INT(4, k.enemyCount);   // a Spiny Egg still dropped
    TEST_ASSERT_FALSE(k.enemies[1].spawned);

    // Defeat the active Lakitu past the stop: it falls, goes Inactive and
    // never respawns.
    k.enemies[0].state = EnemyState::Squashed;
    k.enemies[0].vx = 0.0f;
    k.enemies[0].vy = 0.0f;
    k.enemies[0].x = k.player.x;  // keep the falling Lakitu on screen
    k.enemies[0].y = 40.0f;
    int guard = 0;
    while (k.enemies[0].state == EnemyState::Squashed && guard++ < 300) {
        k.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(k.enemies[0].state == EnemyState::Inactive);
    TEST_ASSERT_TRUE(k.enemies[0].lakituRespawnTimer > 0);
    stepN(k, 300);
    TEST_ASSERT_TRUE(k.enemies[0].state == EnemyState::Inactive);

    // Checkpoint at col 96: death past it respawns at 96*16 + 2, feet row 13.
    World c;
    c.debugStartInLevel(LevelId::World61);
    c.enemyCount = 0;
    c.player.starTicks = 30000;
    c.teleportPlayerFeet(104.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    c.player.onGround = true;
    c.debugStep(InputState{});
    TEST_ASSERT_TRUE(c.cameraX >= 96.0f * 16.0f);
    c.player.starTicks = 0;
    c.hurtPlayerForTest();
    for (int i = 0; i < 300 && c.phase == Phase::Dying; ++i) {
        c.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(c.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, c.lives);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f + 2.0f, c.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 96.0f * 16.0f, c.cameraX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             c.player.y + static_cast<float>(c.player.height));

    // Flagpole col 186 -> WORLD 6-2 card, keeping the power form.
    World f;
    f.debugStartInLevel(LevelId::World61);
    f.enemyCount = 0;
    f.player.starTicks = 30000;
    f.player.big = true;
    f.player.height = kPlayerBigHeight;
    f.player.x = 186.0f * 16.0f + 8.0f - static_cast<float>(f.player.width);
    f.player.y = 150.0f;
    f.player.onGround = false;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.phase == Phase::FlagSlide);
    guard = 0;
    while (f.phase != Phase::LevelComplete && guard++ < 2000) {
        f.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(f.phase == Phase::LevelComplete);
    InputState start;
    start.start = true;
    f.debugStep(start);
    TEST_ASSERT_TRUE(f.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(f.cardLevel() == LevelId::World62);
    stepN(f, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(f.phase == Phase::Playing);
    TEST_ASSERT_TRUE(f.level == LevelId::World62);
    TEST_ASSERT_TRUE(f.player.big);
}

void test_world62_layout_blocks_and_enemies(void) {
    World w;
    w.debugStartInLevel(LevelId::World62);
    TEST_ASSERT_TRUE(w.level == LevelId::World62);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("6-2", w.def().label);
    TEST_ASSERT_EQUAL_INT(6, w.def().world);
    TEST_ASSERT_EQUAL_INT(5, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Night);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(227, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(96, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(216, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(220, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(7, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_EQUAL_INT(3, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(160, w.def().coinHeavenExitX);
    TEST_ASSERT_EQUAL_INT(2, w.def().waterFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(32, w.def().waterFrenzyStartX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().waterFrenzyStopX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flyingFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bulletFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bossRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flameSpawnX);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(-1, w.def().lakituStopX);

    // Tables: 109 blocks (main 47, bonus1 26, bonus2 36), 100 coins, 42
    // enemies (main 39, water 3), 3 platforms, 4 currents.
    TEST_ASSERT_EQUAL_INT(109, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(42, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(100, w.def().coinCount);
    TEST_ASSERT_EQUAL_INT(3, w.def().platformCount);
    TEST_ASSERT_EQUAL_INT(4, w.def().currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().fireBarCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().podobooCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().coralCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().cannonCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().textCount);

    // Main room: 47 blocks, 39 enemies (28 Piranhas + 11 stream), 0 coins.
    TEST_ASSERT_EQUAL_INT(47, w.blockCount);
    int plain = 0, ten = 0, star = 0, power = 0, vine = 0, hiddenCoin = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        switch (w.blocks[i].kind) {
            case BlockKind::Brick: ++plain; break;
            case BlockKind::TenCoinBrick: ++ten; break;
            case BlockKind::StarBrick: ++star; break;
            case BlockKind::PowerBrick: ++power; break;
            case BlockKind::VineBrick: ++vine; break;
            case BlockKind::HiddenCoin: ++hiddenCoin; break;
            default: break;
        }
    }
    TEST_ASSERT_EQUAL_INT(41, plain);
    TEST_ASSERT_EQUAL_INT(1, ten);
    TEST_ASSERT_EQUAL_INT(1, star);
    TEST_ASSERT_EQUAL_INT(1, power);
    TEST_ASSERT_EQUAL_INT(1, vine);
    TEST_ASSERT_EQUAL_INT(2, hiddenCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(24, 5)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(140, 5)].kind == BlockKind::StarBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(52, 9)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(81, 5)].kind == BlockKind::VineBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(24, 9)].kind == BlockKind::HiddenCoin);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(82, 9)].kind == BlockKind::HiddenCoin);
    TEST_ASSERT_TRUE(w.isCellSolid(24, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(82, 9));
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(10, 9)].kind == BlockKind::Brick);

    // 0 open coins in the main room (all 100 belong to the sub-rooms).
    for (int i = 0; i < w.coinCount; ++i) {
        TEST_ASSERT_TRUE(w.coins[i].room != 0);
    }
    TEST_ASSERT_EQUAL_INT(100, w.coinCount);

    // 39 main enemies.
    TEST_ASSERT_EQUAL_INT(39, w.enemyCount);
    auto hasEnemy = [&](uint8_t x, uint8_t y, EnemyType t, uint8_t g) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnRoom == 0 && e.spawnX == x && e.spawnFeetRow == y &&
                e.type == t && e.spawnGroup == g) {
                return true;
            }
        }
        return false;
    };
    int goombas = 0, koopas = 0, paras = 0, buzzies = 0, piranhas = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        if (e.type == EnemyType::Goomba) ++goombas;
        else if (e.type == EnemyType::Koopa) ++koopas;
        else if (e.type == EnemyType::ParatroopaGreen) ++paras;
        else if (e.type == EnemyType::Buzzy) ++buzzies;
        else if (e.type == EnemyType::PiranhaPlant) ++piranhas;
        else TEST_FAIL_MESSAGE("6-2 main unexpected enemy type");
    }
    TEST_ASSERT_EQUAL_INT(4, goombas);
    TEST_ASSERT_EQUAL_INT(1, koopas);
    TEST_ASSERT_EQUAL_INT(2, paras);
    TEST_ASSERT_EQUAL_INT(4, buzzies);
    TEST_ASSERT_EQUAL_INT(28, piranhas);
    TEST_ASSERT_TRUE(hasEnemy(26, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(hasEnemy(43, 13, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(hasEnemy(54, 13, EnemyType::Buzzy, 0));
    TEST_ASSERT_TRUE(hasEnemy(67, 5, EnemyType::Goomba, 0));
    TEST_ASSERT_TRUE(hasEnemy(68, 5, EnemyType::Goomba, 0));
    TEST_ASSERT_TRUE(hasEnemy(92, 13, EnemyType::Buzzy, 0));
    TEST_ASSERT_TRUE(hasEnemy(120, 5, EnemyType::Buzzy, 0));
    TEST_ASSERT_TRUE(hasEnemy(163, 13, EnemyType::Buzzy, 0));
    TEST_ASSERT_TRUE(hasEnemy(172, 13, EnemyType::Goomba, 1));
    TEST_ASSERT_TRUE(hasEnemy(172, 13, EnemyType::Goomba, 2));
    TEST_ASSERT_TRUE(hasEnemy(206, 5, EnemyType::ParatroopaGreen, 0));
    const int pipes[28][2] = {
        {19, 9}, {28, 9}, {32, 6}, {35, 11}, {37, 11}, {46, 9}, {56, 8},
        {62, 7}, {67, 11}, {74, 11}, {80, 10}, {84, 11}, {87, 7}, {94, 10},
        {102, 9}, {105, 11}, {111, 6}, {115, 11}, {131, 11}, {135, 11},
        {153, 10}, {167, 6}, {174, 9}, {179, 11}, {181, 10}, {183, 9},
        {189, 10}, {201, 9},
    };
    for (const auto& pp : pipes) {
        TEST_ASSERT_TRUE(hasEnemy(static_cast<uint8_t>(pp[0]),
                                  static_cast<uint8_t>(pp[1]),
                                  EnemyType::PiranhaPlant, 0));
        TEST_ASSERT_TRUE(w.isCellSolid(pp[0], pp[1]));
        TEST_ASSERT_TRUE(w.isCellSolid(pp[0] + 1, pp[1]));
    }

    // Main terrain: ground except holes 123..128, 141, 143, 152; stairs
    // 149..151 / 199..200; hard rows and stone columns; pipes; castles and
    // flagpole art non-solid.
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(122, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(123, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(128, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(141, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(143, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(152, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(129, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(144, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(153, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(149, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(150, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(151, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(199, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(200, 11));
    for (int x = 32; x <= 33; ++x) TEST_ASSERT_TRUE(w.isCellSolid(x, 8));
    for (int x = 62; x <= 63; ++x) TEST_ASSERT_TRUE(w.isCellSolid(x, 9));
    for (int x = 111; x <= 112; ++x) TEST_ASSERT_TRUE(w.isCellSolid(x, 9));
    for (int x = 167; x <= 168; ++x) TEST_ASSERT_TRUE(w.isCellSolid(x, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(156, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(156, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(157, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(203, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(204, 7));
    TEST_ASSERT_FALSE(w.isCellSolid(203, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(205, 6));
    TEST_ASSERT_TRUE(w.isCellSolid(206, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(206, 4));
    TEST_ASSERT_TRUE(w.isCellSolid(207, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(216, 12));   // flagpole hard base
    TEST_ASSERT_FALSE(w.isCellSolid(2, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(222, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(0, 8));
}

void test_world62_rooms_warps_platforms_and_coin_heaven(void) {
    World w;
    w.debugStartInLevel(LevelId::World62);

    // 7 WarpDefs (S3 / 6-2.md §6.5).
    TEST_ASSERT_EQUAL_STRING("6-2", w.def().label);
    TEST_ASSERT_EQUAL_INT(7, w.def().warpCount);
    const WarpDef* wp = w.def().warps;
    TEST_ASSERT_TRUE(wp[0].fromRoom == 0 && wp[0].trigger == WarpTrigger::DownOnPipe &&
                     wp[0].x == 19 && wp[0].topY == 9 && wp[0].toRoom == 1 &&
                     wp[0].arrival == WarpArrival::DropFromTop &&
                     wp[0].toX == 2 && wp[0].toFeetY == 0);
    TEST_ASSERT_TRUE(wp[1].fromRoom == 1 && wp[1].trigger == WarpTrigger::RightIntoMouth &&
                     wp[1].x == 13 && wp[1].topY == 11 && wp[1].rows == 2 &&
                     wp[1].toRoom == 0 && wp[1].arrival == WarpArrival::EmergeStanding &&
                     wp[1].toX == 36 && wp[1].toFeetY == 11);
    TEST_ASSERT_TRUE(wp[2].fromRoom == 0 && wp[2].trigger == WarpTrigger::DownOnPipe &&
                     wp[2].x == 56 && wp[2].topY == 8 && wp[2].toRoom == 2 &&
                     wp[2].arrival == WarpArrival::DropFromTop &&
                     wp[2].toX == 2 && wp[2].toFeetY == 0);
    TEST_ASSERT_TRUE(wp[3].fromRoom == 2 && wp[3].trigger == WarpTrigger::RightIntoMouth &&
                     wp[3].x == 62 && wp[3].topY == 7 && wp[3].rows == 2 &&
                     wp[3].toRoom == 0 && wp[3].arrival == WarpArrival::EmergeStanding &&
                     wp[3].toX == 116 && wp[3].toFeetY == 11);
    TEST_ASSERT_TRUE(wp[4].fromRoom == 0 && wp[4].trigger == WarpTrigger::VineTop &&
                     wp[4].toRoom == 3 && wp[4].arrival == WarpArrival::DropFromTop &&
                     wp[4].toX == 2 && wp[4].toFeetY == 0);
    TEST_ASSERT_TRUE(wp[5].fromRoom == 0 && wp[5].trigger == WarpTrigger::DownOnPipe &&
                     wp[5].x == 153 && wp[5].topY == 10 && wp[5].toRoom == 4 &&
                     wp[5].arrival == WarpArrival::DropFromTop &&
                     wp[5].toX == 2 && wp[5].toFeetY == 0);
    TEST_ASSERT_TRUE(wp[6].fromRoom == 4 && wp[6].trigger == WarpTrigger::RightIntoMouth &&
                     wp[6].x == 13 && wp[6].topY == 11 && wp[6].rows == 2 &&
                     wp[6].toRoom == 0 && wp[6].arrival == WarpArrival::EmergeStanding &&
                     wp[6].toX == 180 && wp[6].toFeetY == 11);

    // Room metadata order: main Night, bonus1 Underground, water Underwater,
    // heaven Night, bonus2 Underground.
    TEST_ASSERT_TRUE(w.def().rooms[0].theme == RoomTheme::Night);
    TEST_ASSERT_EQUAL_INT(227, w.def().rooms[0].width);
    TEST_ASSERT_FALSE(w.def().rooms[0].subRoom);
    TEST_ASSERT_TRUE(w.def().rooms[1].theme == RoomTheme::Underground);
    TEST_ASSERT_EQUAL_INT(16, w.def().rooms[1].width);
    TEST_ASSERT_TRUE(w.def().rooms[1].subRoom);
    TEST_ASSERT_TRUE(w.def().rooms[2].theme == RoomTheme::Underwater);
    TEST_ASSERT_EQUAL_INT(64, w.def().rooms[2].width);
    TEST_ASSERT_TRUE(w.def().rooms[2].subRoom);
    TEST_ASSERT_TRUE(w.def().rooms[3].theme == RoomTheme::Night);
    TEST_ASSERT_EQUAL_INT(94, w.def().rooms[3].width);
    TEST_ASSERT_TRUE(w.def().rooms[3].subRoom);
    TEST_ASSERT_TRUE(w.def().rooms[4].theme == RoomTheme::Underground);
    TEST_ASSERT_EQUAL_INT(16, w.def().rooms[4].width);
    TEST_ASSERT_TRUE(w.def().rooms[4].subRoom);

    // Live warp: pipe (19,9) Down -> bonus1, exit mouth -> main pipe 35.
    {
        World m;
        m.debugStartInLevel(LevelId::World62);
        m.enemyCount = 0;
        m.teleportPlayerFeet(19.0f * 16.0f + 16.0f -
                                 static_cast<float>(m.player.width) * 0.5f,
                             9.0f * 16.0f);
        m.player.onGround = true;
        InputState down;
        down.down = true;
        m.debugStep(down);
        TEST_ASSERT_TRUE(m.phase == Phase::PipeDown);
        stepN(m, World::kPipeTicks);
        TEST_ASSERT_EQUAL_UINT8(1, m.room);
        TEST_ASSERT_TRUE(m.phase == Phase::Playing);
        TEST_ASSERT_TRUE(m.inSubRoom());
        TEST_ASSERT_TRUE(m.roomDef().theme == RoomTheme::Underground);
        TEST_ASSERT_TRUE(m.musicCue == MusicCue::Underground);
        TEST_ASSERT_EQUAL_INT(26, m.blockCount);
        TEST_ASSERT_TRUE(m.blocks[m.findBlock(14, 7)].kind == BlockKind::TenCoinBrick);
        int bonusCoins = 0;
        for (int i = 0; i < m.coinCount; ++i) {
            if (m.coins[i].room == 1) ++bonusCoins;
        }
        TEST_ASSERT_EQUAL_INT(10, bonusCoins);
        // Bonus exit mouth (13,11) -> emerge on main pipe 35 centre 36.
        m.teleportPlayerFeet(13.0f * 16.0f -
                                 static_cast<float>(m.player.width) + 0.5f,
                             13.0f * 16.0f);
        m.player.onGround = true;
        InputState right;
        right.right = true;
        m.debugStep(right);
        TEST_ASSERT_TRUE(m.phase == Phase::PipeWarp);
        stepN(m, World::kPipeTicks);
        TEST_ASSERT_EQUAL_UINT8(0, m.room);
        TEST_ASSERT_TRUE(m.phase == Phase::Playing);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                                 m.player.y + static_cast<float>(m.player.height));
        TEST_ASSERT_FLOAT_WITHIN(0.01f,
            36.0f * 16.0f - static_cast<float>(m.player.width) * 0.5f,
            m.player.x);
        TEST_ASSERT_EQUAL_INT(47, m.blockCount);
    }

    // Bonus1 (room 1): 16x15 Underground sub-room, 26 blocks, 10 coins.
    {
        World b;
        b.debugStartInRoom(LevelId::World62, 1);
        TEST_ASSERT_EQUAL_UINT8(1, b.room);
        TEST_ASSERT_TRUE(b.inSubRoom());
        TEST_ASSERT_TRUE(b.roomDef().theme == RoomTheme::Underground);
        TEST_ASSERT_EQUAL_INT(16, b.mapWidth());
        TEST_ASSERT_EQUAL_INT(15, b.mapHeight());
        TEST_ASSERT_EQUAL_INT(26, b.blockCount);
        TEST_ASSERT_EQUAL_INT(0, b.enemyCount);
        TEST_ASSERT_EQUAL_INT(0, b.platformCount);
        int bricks = 0, ten = 0;
        for (int i = 0; i < b.blockCount; ++i) {
            if (b.blocks[i].kind == BlockKind::Brick) ++bricks;
            if (b.blocks[i].kind == BlockKind::TenCoinBrick) ++ten;
        }
        TEST_ASSERT_EQUAL_INT(25, bricks);
        TEST_ASSERT_EQUAL_INT(1, ten);
        TEST_ASSERT_TRUE(b.blocks[b.findBlock(14, 7)].kind == BlockKind::TenCoinBrick);
        TEST_ASSERT_TRUE(b.blocks[b.findBlock(0, 5)].kind == BlockKind::Brick);
        int c1 = 0;
        for (int i = 0; i < b.coinCount; ++i) {
            if (b.coins[i].room == 1) ++c1;
        }
        TEST_ASSERT_EQUAL_INT(10, c1);
        for (int x = 4; x <= 10; ++x) {
            TEST_ASSERT_TRUE(b.isCellSolid(x, 2));
            TEST_ASSERT_EQUAL_INT(-1, b.findBlock(x, 2));
        }
        TEST_ASSERT_FALSE(b.isCellSolid(11, 2));
        TEST_ASSERT_FALSE(b.isCellSolid(3, 2));
        TEST_ASSERT_TRUE(b.isCellSolid(0, 13));
        TEST_ASSERT_TRUE(b.isCellSolid(15, 14));
        TEST_ASSERT_TRUE(b.isCellSolid(13, 11));
        TEST_ASSERT_TRUE(b.isCellSolid(15, 12));
        TEST_ASSERT_TRUE(b.isCellSolid(15, 2));
        TEST_ASSERT_TRUE(b.isCellSolid(15, 10));
    }

    // Water (room 2): 64x15 Underwater, 3 Bloopers, 20 coins, 4 currents,
    // 2 LargeLiftDown (32 px), exit pipe (62,7..8).
    {
        World a;
        a.debugStartInRoom(LevelId::World62, 2);
        TEST_ASSERT_EQUAL_UINT8(2, a.room);
        TEST_ASSERT_TRUE(a.inSubRoom());
        TEST_ASSERT_TRUE(a.roomDef().theme == RoomTheme::Underwater);
        TEST_ASSERT_TRUE(a.underwater());
        TEST_ASSERT_TRUE(a.musicCue == MusicCue::Underwater);
        TEST_ASSERT_EQUAL_INT(64, a.mapWidth());
        TEST_ASSERT_EQUAL_INT(15, a.mapHeight());
        TEST_ASSERT_EQUAL_INT(0, a.blockCount);
        TEST_ASSERT_EQUAL_INT(3, a.enemyCount);
        for (int i = 0; i < a.enemyCount; ++i) {
            TEST_ASSERT_TRUE(a.enemies[i].type == EnemyType::Blooper);
        }
        int c2 = 0;
        for (int i = 0; i < a.coinCount; ++i) {
            if (a.coins[i].room == 2) ++c2;
        }
        TEST_ASSERT_EQUAL_INT(20, c2);
        TEST_ASSERT_EQUAL_INT(4, a.currentCount);
        const int cur[4][2] = {{21, 5}, {27, 5}, {37, 3}, {41, 3}};
        for (int i = 0; i < 4; ++i) {
            TEST_ASSERT_EQUAL_INT(cur[i][0], a.currents[i].tx);
            TEST_ASSERT_EQUAL_INT(cur[i][1], a.currents[i].widthTiles);
        }
        TEST_ASSERT_EQUAL_INT(2, a.platformCount);
        for (int i = 0; i < 2; ++i) {
            const Platform& p = a.platforms[i];
            TEST_ASSERT_TRUE(p.kind == PlatformKind::Vertical);
            TEST_ASSERT_EQUAL_INT(32, p.w);
            TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, p.speed);
            TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, p.minY);
            TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, p.maxY);
            TEST_ASSERT_TRUE(p.dir > 0);
        }
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 22.0f * 16.0f, a.platforms[0].x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, a.platforms[0].y);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 28.0f * 16.0f, a.platforms[1].x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 12.0f * 16.0f, a.platforms[1].y);
        TEST_ASSERT_TRUE(a.isCellSolid(62, 7));
        TEST_ASSERT_TRUE(a.isCellSolid(62, 8));
        TEST_ASSERT_FALSE(a.isCellSolid(61, 7));
        TEST_ASSERT_TRUE(a.isCellSolid(0, 13));
        TEST_ASSERT_TRUE(a.isCellSolid(63, 14));
        TEST_ASSERT_FALSE(a.isCellSolid(22, 10));
    }

    // Coin Heaven (room 3): 94x15 Night, 52 coins, RightPlatform 2 tiles
    // maxCol 94, cloud floor 0..82 hole col 4, cloud blocks.
    {
        World h;
        h.debugStartInRoom(LevelId::World62, 3);
        TEST_ASSERT_EQUAL_UINT8(3, h.room);
        TEST_ASSERT_TRUE(h.inSubRoom());
        TEST_ASSERT_TRUE(h.inCoinHeaven());
        TEST_ASSERT_TRUE(h.roomDef().theme == RoomTheme::Night);
        TEST_ASSERT_TRUE(h.musicCue == MusicCue::Overworld);
        TEST_ASSERT_EQUAL_INT(94, h.mapWidth());
        TEST_ASSERT_EQUAL_INT(15, h.mapHeight());
        TEST_ASSERT_EQUAL_INT(0, h.blockCount);
        TEST_ASSERT_EQUAL_INT(0, h.enemyCount);
        int c3 = 0;
        for (int i = 0; i < h.coinCount; ++i) {
            if (h.coins[i].room == 3) ++c3;
        }
        TEST_ASSERT_EQUAL_INT(52, c3);
        TEST_ASSERT_EQUAL_INT(1, h.platformCount);
        const Platform& rp = h.platforms[0];
        TEST_ASSERT_TRUE(rp.kind == PlatformKind::Right);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f * 16.0f, rp.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f, rp.y);
        TEST_ASSERT_EQUAL_INT(32, rp.w);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f * 16.0f, rp.minX);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 94.0f * 16.0f, rp.maxX);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, rp.speed);
        TEST_ASSERT_TRUE(rp.dir > 0);
        TEST_ASSERT_TRUE(h.isCellSolid(0, 13));
        TEST_ASSERT_TRUE(h.isCellSolid(5, 13));
        TEST_ASSERT_FALSE(h.isCellSolid(4, 13));
        TEST_ASSERT_FALSE(h.isCellSolid(4, 14));
        TEST_ASSERT_TRUE(h.isCellSolid(82, 13));
        TEST_ASSERT_FALSE(h.isCellSolid(83, 13));
        const int cloudBlocks[12][2] = {
            {32, 8}, {51, 7}, {51, 8}, {61, 7}, {61, 8}, {67, 6},
            {68, 6}, {71, 6}, {73, 6}, {75, 6}, {77, 6}, {79, 6},
        };
        for (const auto& cb : cloudBlocks) TEST_ASSERT_TRUE(h.isCellSolid(cb[0], cb[1]));
        TEST_ASSERT_FALSE(h.isCellSolid(32, 7));

        // Falling out of Coin Heaven drops at main col 160 (+40 px, camera on
        // col 160) and restores the main room's 47 blocks.
        h.player.y = World::kCoinHeavenExitY + 1.0f;
        h.player.onGround = false;
        h.debugStep(InputState{});
        TEST_ASSERT_EQUAL_UINT8(0, h.room);
        TEST_ASSERT_FALSE(h.inCoinHeaven());
        TEST_ASSERT_TRUE(h.phase == Phase::Playing);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 160.0f * 16.0f + 40.0f, h.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, -static_cast<float>(h.player.height), h.player.y);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 160.0f * 16.0f, h.cameraX);
        TEST_ASSERT_EQUAL_INT(47, h.blockCount);
    }

    // Bonus2 (room 4): 16x15 Underground, 36 blocks (12 ceiling bricks as
    // BlockDefs + 23 object bricks + PowerBrick (13,9)), 18 coins.
    {
        World b2;
        b2.debugStartInRoom(LevelId::World62, 4);
        TEST_ASSERT_EQUAL_UINT8(4, b2.room);
        TEST_ASSERT_TRUE(b2.inSubRoom());
        TEST_ASSERT_TRUE(b2.roomDef().theme == RoomTheme::Underground);
        TEST_ASSERT_EQUAL_INT(16, b2.mapWidth());
        TEST_ASSERT_EQUAL_INT(36, b2.blockCount);
        TEST_ASSERT_EQUAL_INT(0, b2.enemyCount);
        TEST_ASSERT_EQUAL_INT(0, b2.platformCount);
        int bricks = 0, power = 0;
        for (int i = 0; i < b2.blockCount; ++i) {
            if (b2.blocks[i].kind == BlockKind::Brick) ++bricks;
            if (b2.blocks[i].kind == BlockKind::PowerBrick) ++power;
        }
        TEST_ASSERT_EQUAL_INT(35, bricks);
        TEST_ASSERT_EQUAL_INT(1, power);
        TEST_ASSERT_TRUE(b2.blocks[b2.findBlock(13, 9)].kind == BlockKind::PowerBrick);
        for (int x = 3; x <= 14; ++x) {
            TEST_ASSERT_TRUE(b2.blocks[b2.findBlock(x, 2)].kind == BlockKind::Brick);
        }
        int c4 = 0;
        for (int i = 0; i < b2.coinCount; ++i) {
            if (b2.coins[i].room == 4) ++c4;
        }
        TEST_ASSERT_EQUAL_INT(18, c4);
        TEST_ASSERT_TRUE(b2.isCellSolid(0, 13));
        TEST_ASSERT_TRUE(b2.isCellSolid(15, 14));
        TEST_ASSERT_TRUE(b2.isCellSolid(13, 11));
        TEST_ASSERT_TRUE(b2.isCellSolid(15, 12));
        TEST_ASSERT_TRUE(b2.isCellSolid(15, 2));
        TEST_ASSERT_FALSE(b2.isCellSolid(2, 2));
    }
}

void test_world62_secondary_hard_blooper_and_frenzy_caps(void) {
    // 6-2 is secondary hard in Normal Mode (hardMode_ == false).
    World b;
    b.debugStartInRoom(LevelId::World62, 2);
    TEST_ASSERT_TRUE(b.def().secondaryHardMode);
    TEST_ASSERT_FALSE(b.hardMode());
    TEST_ASSERT_TRUE(b.underwater());

    // Blooper steering cadence takes the SecondaryHardMode mask (16 ticks
    // instead of 64) even with PrimaryHardMode off.
    b.enemyCount = 1;
    Enemy& bl = b.enemies[0];
    bl = Enemy{};
    bl.type = EnemyType::Blooper;
    bl.state = EnemyState::Inactive;
    bl.spawnX = 5;
    bl.spawnFeetRow = 8;
    bl.spawnRoom = b.room;
    bl.spawned = false;
    bl.dir = -1;
    bl.w = 14;
    bl.h = 14;
    bl.x = 5.0f * 16.0f + 1.0f;
    bl.y = 8.0f * 16.0f - 14.0f;
    bl.baseY = bl.y;
    b.player.starTicks = 30000;
    b.debugStep(InputState{});            // spawns with the hero on its left
    TEST_ASSERT_TRUE(bl.spawned);
    TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(bl.dir));
    b.player.x = 200.0f;                  // hero now on the right
    bl.animTicks = 0;
    bl.dir = -1;
    int guard = 0;
    while (bl.dir < 0 && guard++ < 80) b.debugStep(InputState{});
    TEST_ASSERT_TRUE(bl.dir > 0);
    TEST_ASSERT_TRUE(guard <= World::kBlooperSteerTicksHard);

    // Water Cheep-cheep cap is 4 in SecondaryHardMode (3 otherwise).
    World f;
    f.debugStartInRoom(LevelId::World62, 2);
    f.enemyCount = 0;
    f.player.starTicks = 30000;
    stepN(f, 10);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.teleportPlayerFeet(40.0f * 16.0f + 2.0f, 8.0f * 16.0f);
    f.player.onGround = false;
    f.debugStep(InputState{});            // camera catches up (>= col 32)
    TEST_ASSERT_TRUE(f.cameraX >= 32.0f * 16.0f);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.debugStep(InputState{});            // first spawn
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    const Enemy& e0 = f.enemies[0];
    TEST_ASSERT_TRUE(e0.type == EnemyType::CheepGray);
    TEST_ASSERT_TRUE(e0.spawned && e0.state == EnemyState::Walk);
    stepN(f, 3 * 32);                     // spawns 2, 3, 4
    TEST_ASSERT_EQUAL_INT(4, f.enemyCount);
    int active = 0;
    for (int i = 0; i < f.enemyCount; ++i) {
        if (f.enemies[i].state == EnemyState::Walk &&
            (f.enemies[i].type == EnemyType::CheepGray ||
             f.enemies[i].type == EnemyType::CheepRed)) {
            ++active;
        }
    }
    TEST_ASSERT_EQUAL_INT(4, active);
    stepN(f, 64);
    TEST_ASSERT_EQUAL_INT(4, f.enemyCount);  // cap holds

    // Platform shrink threshold (SMB1 SPBBox) follows secondaryHard():
    // PrimaryHardMode implies secondary, so the 5-2 4-tile lifts (64 px
    // Normal) shrink to 32 px in Hard Mode; 6-2's secondary-hard lifts are
    // 2 tiles / 32 px in Normal Mode too.
    World n52;
    n52.debugStartInLevel(LevelId::World52);
    n52.debugStartInRoom(LevelId::World52, 1);
    TEST_ASSERT_FALSE(n52.def().secondaryHardMode);
    TEST_ASSERT_FALSE(n52.hardMode());
    TEST_ASSERT_EQUAL_INT(2, n52.platformCount);
    TEST_ASSERT_EQUAL_INT(64, n52.platforms[0].w);
    TEST_ASSERT_EQUAL_INT(64, n52.platforms[1].w);
    World h52;
    h52.debugSetHardMode(true);
    h52.debugStartInLevel(LevelId::World52);
    h52.debugStartInRoom(LevelId::World52, 1);
    TEST_ASSERT_TRUE(h52.hardMode());
    TEST_ASSERT_EQUAL_INT(2, h52.platformCount);
    TEST_ASSERT_EQUAL_INT(World::kHardModeLiftWidth, h52.platforms[0].w);
    TEST_ASSERT_EQUAL_INT(World::kHardModeLiftWidth, h52.platforms[1].w);
    World n62;
    n62.debugStartInRoom(LevelId::World62, 2);
    TEST_ASSERT_TRUE(n62.def().secondaryHardMode);
    TEST_ASSERT_FALSE(n62.hardMode());
    TEST_ASSERT_EQUAL_INT(2, n62.platformCount);
    TEST_ASSERT_EQUAL_INT(32, n62.platforms[0].w);
    TEST_ASSERT_EQUAL_INT(32, n62.platforms[1].w);

    // Flying Cheep-cheep cap follows secondaryHard(): 3 Normal on 2-3, 4 in
    // Hard Mode (PrimaryHardMode implies secondary).
    World fN;
    fN.debugStartInLevel(LevelId::World23);
    fN.enemyCount = 0;
    TEST_ASSERT_FALSE(levelDef(LevelId::World23).secondaryHardMode);
    fN.teleportPlayerFeet(40.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    fN.player.onGround = true;
    fN.debugStep(InputState{});
    stepN(fN, 1);
    stepN(fN, 16);
    stepN(fN, 96);
    stepN(fN, 32);
    TEST_ASSERT_EQUAL_INT(3, fN.enemyCount);
    World fH;
    fH.debugSetHardMode(true);
    fH.debugStartInLevel(LevelId::World23);
    fH.enemyCount = 0;
    fH.teleportPlayerFeet(40.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    fH.player.onGround = true;
    fH.debugStep(InputState{});
    stepN(fH, 1);
    stepN(fH, 16);
    stepN(fH, 96);
    stepN(fH, 32);
    TEST_ASSERT_EQUAL_INT(4, fH.enemyCount);
}

void test_world63_layout_blocks_and_platforms(void) {
    World w;
    w.debugStartInLevel(LevelId::World63);
    TEST_ASSERT_TRUE(w.level == LevelId::World63);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("6-3", w.def().label);
    TEST_ASSERT_EQUAL_INT(6, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Night);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(97, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(167, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(172, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(179, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().bulletFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(104, w.def().bulletFrenzyStartX);
    TEST_ASSERT_EQUAL_INT(137, w.def().bulletFrenzyStopX);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().lakituStopX);

    // 1 power ? at (55,3); 24 coins; 0 enemies; 16 platforms (all 32 px);
    // 2 trampolines; no hidden blocks.
    TEST_ASSERT_EQUAL_INT(1, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(1, w.blockCount);
    TEST_ASSERT_TRUE(w.blocks[0].kind == BlockKind::QuestionPower);
    TEST_ASSERT_EQUAL_INT(55, w.blocks[0].tx);
    TEST_ASSERT_EQUAL_INT(3, w.blocks[0].ty);
    TEST_ASSERT_TRUE(w.findBlock(55, 3) >= 0);
    TEST_ASSERT_EQUAL_INT(24, w.def().coinCount);
    TEST_ASSERT_EQUAL_INT(24, w.coinCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(2, w.trampolineCount);
    TEST_ASSERT_EQUAL_UINT8(38, w.trampolines[0].tx);
    TEST_ASSERT_EQUAL_UINT8(11, w.trampolines[0].ty);
    TEST_ASSERT_EQUAL_UINT8(116, w.trampolines[1].tx);
    TEST_ASSERT_EQUAL_UINT8(11, w.trampolines[1].ty);
    TEST_ASSERT_EQUAL_INT(0, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(0, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.coralCount);
    TEST_ASSERT_EQUAL_INT(0, w.cannonCount);

    // Terrain samples.
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(160, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(167, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(178, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(16, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(16, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(159, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(159, 14));
    const int caps[21][2] = {
        {18, 13}, {21, 9}, {31, 9}, {49, 11}, {65, 9}, {85, 3}, {85, 10},
        {90, 8}, {97, 13}, {100, 13}, {113, 13}, {117, 13}, {132, 5},
        {135, 9}, {138, 9}, {156, 5}, {158, 5}, {23, 9}, {34, 9}, {52, 11},
        {69, 9},
    };
    for (const auto& cc : caps) TEST_ASSERT_TRUE(w.isCellSolid(cc[0], cc[1]));
    TEST_ASSERT_FALSE(w.isCellSolid(86, 4));
    TEST_ASSERT_FALSE(w.isCellSolid(86, 11));
    TEST_ASSERT_FALSE(w.isCellSolid(86, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(133, 6));
    TEST_ASSERT_FALSE(w.isCellSolid(133, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(19, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(86, 10));    // player tower inside shaft
    TEST_ASSERT_TRUE(w.isCellSolid(133, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(55, 3));
    TEST_ASSERT_TRUE(w.isCellSolid(167, 12));   // flagpole hard base
    TEST_ASSERT_FALSE(w.isCellSolid(2, 9));     // castle window
    TEST_ASSERT_FALSE(w.isCellSolid(2, 11));    // castle opening
    TEST_ASSERT_FALSE(w.isCellSolid(167, 2));   // flag ball
    TEST_ASSERT_FALSE(w.isCellSolid(167, 5));   // flag pole
    TEST_ASSERT_FALSE(w.isCellSolid(18, 2));    // cloud
    TEST_ASSERT_FALSE(w.isCellSolid(71, 2));    // pulley wheel
    TEST_ASSERT_FALSE(w.isCellSolid(72, 2));    // pulley bar
    TEST_ASSERT_FALSE(w.isCellSolid(71, 3));    // balance rope
    TEST_ASSERT_FALSE(w.isCellSolid(75, 8));
    TEST_ASSERT_FALSE(w.isCellSolid(130, 8));
    TEST_ASSERT_FALSE(w.isCellSolid(174, 4));   // end castle art
    TEST_ASSERT_FALSE(w.isCellSolid(170, 8));   // foreground wall art

    // 16 platforms, all widthTiles 2 (32 px): 2 vertical starting up, 4
    // horizontal 3-tile windows, 3 balance pairs (xOffsetPx 8), 4 flimsy.
    TEST_ASSERT_EQUAL_INT(16, w.def().platformCount);
    TEST_ASSERT_EQUAL_INT(16, w.platformCount);
    int vertical = 0, horizontal = 0, balance = 0, flimsy = 0;
    for (int i = 0; i < w.platformCount; ++i) {
        TEST_ASSERT_EQUAL_INT(32, w.platforms[i].w);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, w.platforms[i].speed);
        switch (w.platforms[i].kind) {
            case PlatformKind::Vertical: ++vertical; break;
            case PlatformKind::Horizontal: ++horizontal; break;
            case PlatformKind::Balance: ++balance; break;
            case PlatformKind::Flimsy: ++flimsy; break;
            default: TEST_FAIL_MESSAGE("6-3 unexpected platform kind");
        }
    }
    TEST_ASSERT_EQUAL_INT(2, vertical);
    TEST_ASSERT_EQUAL_INT(4, horizontal);
    TEST_ASSERT_EQUAL_INT(6, balance);
    TEST_ASSERT_EQUAL_INT(4, flimsy);

    const Platform& v0 = w.platforms[0];
    TEST_ASSERT_TRUE(v0.kind == PlatformKind::Vertical);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 28.0f * 16.0f, v0.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, v0.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, v0.minY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, v0.maxY);
    TEST_ASSERT_TRUE(v0.dir < 0);
    const Platform& v4 = w.platforms[4];
    TEST_ASSERT_TRUE(v4.kind == PlatformKind::Vertical);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 60.0f * 16.0f, v4.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 12.0f * 16.0f, v4.y);
    TEST_ASSERT_TRUE(v4.dir < 0);

    const int hIdx[4] = {1, 2, 3, 9};
    const int hCol[4] = {43, 48, 55, 121};
    const int hRow[4] = {5, 7, 6, 5};
    for (int i = 0; i < 4; ++i) {
        const Platform& p = w.platforms[hIdx[i]];
        TEST_ASSERT_TRUE(p.kind == PlatformKind::Horizontal);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(hCol[i]) * 16.0f, p.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(hRow[i]) * 16.0f, p.y);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(hCol[i] - 3) * 16.0f, p.minX);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(hCol[i]) * 16.0f, p.maxX);
        TEST_ASSERT_TRUE(p.dir < 0);
    }

    const struct { int a, b, ax, ay, bx, by, minRow, maxRow; } pairs[3] = {
        {5, 6, 70, 5, 74, 9, 5, 9},
        {7, 8, 78, 5, 81, 9, 5, 9},
        {10, 11, 126, 6, 129, 9, 6, 9},
    };
    for (const auto& pr : pairs) {
        const Platform& a = w.platforms[pr.a];
        const Platform& b = w.platforms[pr.b];
        TEST_ASSERT_TRUE(a.kind == PlatformKind::Balance);
        TEST_ASSERT_TRUE(b.kind == PlatformKind::Balance);
        TEST_ASSERT_EQUAL_INT(pr.b, a.link);
        TEST_ASSERT_EQUAL_INT(pr.a, b.link);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(pr.ax) * 16.0f + 8.0f, a.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(pr.ay) * 16.0f, a.y);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(pr.bx) * 16.0f + 8.0f, b.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(pr.by) * 16.0f, b.y);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(pr.minRow) * 16.0f, a.minY);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(pr.maxRow) * 16.0f, a.maxY);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(pr.minRow) * 16.0f, b.minY);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(pr.maxRow) * 16.0f, b.maxY);
    }
    const int fl[4][2] = {{141, 7}, {145, 6}, {149, 8}, {153, 7}};
    for (int i = 0; i < 4; ++i) {
        const Platform& p = w.platforms[12 + i];
        TEST_ASSERT_TRUE(p.kind == PlatformKind::Flimsy);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(fl[i][0]) * 16.0f, p.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, static_cast<float>(fl[i][1]) * 16.0f, p.y);
    }
    TEST_ASSERT_TRUE(w.isCellSolid(38, 11));   // jumping boards are solid
    TEST_ASSERT_TRUE(w.isCellSolid(38, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(116, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(116, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(38, 10));
}

void test_world63_platform_motion_trampolines_and_frenzy(void) {
    World m;
    m.debugStartInLevel(LevelId::World63);
    m.enemyCount = 0;
    m.player.starTicks = 30000;
    m.debugStep(InputState{});
    // Vertical lift starts up, horizontal lift left.
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f - 0.5f, m.platforms[0].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 43.0f * 16.0f - 0.5f, m.platforms[1].x);

    // Vertical wrap: 13 -> 1 in 384 ticks, then wrap to 13.
    World vq;
    vq.debugStartInLevel(LevelId::World63);
    vq.enemyCount = 0;
    vq.player.starTicks = 30000;
    stepN(vq, 384);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f * 16.0f, vq.platforms[0].y);
    vq.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, vq.platforms[0].y);

    // Horizontal wrap: 43 -> 40 in 96 ticks, then wrap to 43.
    World hq;
    hq.debugStartInLevel(LevelId::World63);
    hq.enemyCount = 0;
    hq.player.starTicks = 30000;
    stepN(hq, 96);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 40.0f * 16.0f, hq.platforms[1].x);
    hq.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 43.0f * 16.0f, hq.platforms[1].x);

    // Balance pair 5<->6: standing on the upper side lowers it and raises the
    // partner; standing on the partner reverses; the 5..9 limits hold.
    World b;
    b.debugStartInLevel(LevelId::World63);
    b.enemyCount = 0;
    b.player.starTicks = 30000;
    b.teleportPlayerFeet(70.0f * 16.0f + 8.0f + 4.0f, 5.0f * 16.0f);
    b.player.onGround = true;
    stepN(b, 2);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.0f * 16.0f + 1.0f, b.platforms[5].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 9.0f * 16.0f - 1.0f, b.platforms[6].y);
    b.teleportPlayerFeet(74.0f * 16.0f + 8.0f + 4.0f, b.platforms[6].y);
    b.player.onGround = true;
    b.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.0f * 16.0f + 0.5f, b.platforms[5].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 9.0f * 16.0f - 0.5f, b.platforms[6].y);
    World bl;
    bl.debugStartInLevel(LevelId::World63);
    bl.enemyCount = 0;
    bl.player.starTicks = 30000;
    bl.teleportPlayerFeet(70.0f * 16.0f + 8.0f + 4.0f, 5.0f * 16.0f);
    bl.player.onGround = true;
    stepN(bl, 130);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 9.0f * 16.0f, bl.platforms[5].y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.0f * 16.0f, bl.platforms[6].y);

    // Flimsy lift falls once stood on.
    World fl;
    fl.debugStartInLevel(LevelId::World63);
    fl.enemyCount = 0;
    fl.player.starTicks = 30000;
    fl.teleportPlayerFeet(141.0f * 16.0f + 24.0f, 7.0f * 16.0f);
    fl.player.onGround = true;
    fl.debugStep(InputState{});
    TEST_ASSERT_TRUE(fl.platforms[12].triggered);
    const float fy1 = fl.platforms[12].y;
    TEST_ASSERT_TRUE(fy1 > 7.0f * 16.0f);
    stepN(fl, 6);
    TEST_ASSERT_TRUE(fl.platforms[12].y > fy1 + 1.0f);

    // Jumping board at (38,11): landing starts the 4-stage cycle and the
    // 16th tick launches the hero at -7 px/tick.
    World tr;
    tr.debugStartInLevel(LevelId::World63);
    tr.enemyCount = 0;
    tr.player.starTicks = 30000;
    tr.teleportPlayerFeet(38.0f * 16.0f + 2.0f, 11.0f * 16.0f);
    tr.player.onGround = true;
    tr.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(1, tr.trampolines[0].anim);
    stepN(tr, 16);
    TEST_ASSERT_EQUAL_UINT8(0, tr.trampolines[0].anim);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -7.0f, tr.player.vy);
    TEST_ASSERT_FALSE(tr.player.onGround);

    // Bullet Bill frenzy: active only at camera >= col 104, one bill at a
    // time, stops past col 137.
    World f;
    f.debugStartInLevel(LevelId::World63);
    f.enemyCount = 0;
    f.player.starTicks = 30000;
    stepN(f, 10);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.teleportPlayerFeet(114.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    f.player.onGround = true;
    f.debugStep(InputState{});            // camera catches up (>= col 104)
    TEST_ASSERT_TRUE(f.cameraX >= 104.0f * 16.0f);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.debugStep(InputState{});            // first spawn (then moves)
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    Enemy& e0 = f.enemies[0];
    TEST_ASSERT_TRUE(e0.type == EnemyType::BulletBill);
    TEST_ASSERT_TRUE(e0.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(e0.spawned);
    TEST_ASSERT_EQUAL_INT(14, e0.w);
    TEST_ASSERT_EQUAL_INT(14, e0.h);
    TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(e0.dir));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -World::kBulletBillSpeed, e0.vx);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, e0.vy);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        World::kBulletBillFrenzyYPos[0] + 8.0f + World::kBulletBillBarrelCenterOffset,
        e0.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, e0.y, e0.baseY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        f.cameraX + 240.0f + World::kBulletBillFrenzyEdgeOffset -
            World::kBulletBillSpeed,
        e0.x);
    TEST_ASSERT_TRUE(hasSfx(f, Sfx::Firework));
    stepN(f, 60);
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    f.enemies[0].state = EnemyState::Dead;
    f.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    TEST_ASSERT_TRUE(f.enemies[0].state == EnemyState::Walk);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        World::kBulletBillFrenzyYPos[1] + 8.0f + World::kBulletBillBarrelCenterOffset,
        f.enemies[0].y);
    // Past the col 137 stop no new bill spawns.
    f.enemyCount = 0;
    f.teleportPlayerFeet(161.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    f.player.onGround = true;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.cameraX >= 137.0f * 16.0f);
    f.enemyCount = 0;
    stepN(f, 120);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);

    // Y table cycles through all 8 entries without an immediate repeat and
    // restarts at the first entry when the level is re-entered.
    World y;
    y.debugStartInLevel(LevelId::World63);
    y.enemyCount = 0;
    y.player.starTicks = 30000;
    y.teleportPlayerFeet(111.0f * 16.0f + 2.0f, 9.0f * 16.0f);
    y.player.onGround = true;
    y.debugStep(InputState{});            // camera catches up
    float prevY = -1.0f;
    for (int k = 0; k < 9; ++k) {
        y.debugStep(InputState{});
        TEST_ASSERT_EQUAL_INT(1, y.enemyCount);
        Enemy& e = y.enemies[0];
        TEST_ASSERT_TRUE(e.state == EnemyState::Walk);
        const int idx = k & 7;
        const float expectY =
            World::kBulletBillFrenzyYPos[idx] + 8.0f +
            World::kBulletBillBarrelCenterOffset;
        TEST_ASSERT_FLOAT_WITHIN(0.01f, expectY, e.y);
        if (prevY >= 0.0f) TEST_ASSERT_TRUE(std::fabs(e.y - prevY) > 1.0f);
        prevY = e.y;
        stepN(y, 32);
        TEST_ASSERT_EQUAL_INT(1, y.enemyCount);
        y.enemies[0].state = EnemyState::Dead;
    }
    y.debugStartInLevel(LevelId::World63);
    y.enemyCount = 0;
    y.player.starTicks = 30000;
    y.teleportPlayerFeet(111.0f * 16.0f + 2.0f, 9.0f * 16.0f);
    y.player.onGround = true;
    y.debugStep(InputState{});
    y.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, y.enemyCount);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        World::kBulletBillFrenzyYPos[0] + 8.0f + World::kBulletBillBarrelCenterOffset,
        y.enemies[0].y);
}

void test_world63_checkpoint_flagpole_and_world64_card(void) {
    World w;
    w.debugStartInLevel(LevelId::World63);
    w.enemyCount = 0;
    w.player.starTicks = 30000;
    w.teleportPlayerFeet(108.0f * 16.0f + 2.0f, 9.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.cameraX >= 97.0f * 16.0f);
    w.player.starTicks = 0;
    w.hurtPlayerForTest();
    for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 97.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 97.0f * 16.0f, w.cameraX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));

    // Flagpole col 167 -> WORLD 6-4 card, keeping power form.
    World f;
    f.debugStartInLevel(LevelId::World63);
    f.enemyCount = 0;
    f.player.starTicks = 30000;
    f.player.big = true;
    f.player.height = kPlayerBigHeight;
    f.player.x = 167.0f * 16.0f + 8.0f - static_cast<float>(f.player.width);
    f.player.y = 150.0f;
    f.player.onGround = false;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.phase == Phase::FlagSlide);
    int guard = 0;
    while (f.phase != Phase::LevelComplete && guard++ < 2000) {
        f.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(f.phase == Phase::LevelComplete);
    InputState start;
    start.start = true;
    f.debugStep(start);
    TEST_ASSERT_TRUE(f.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(f.cardLevel() == LevelId::World64);
    stepN(f, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(f.phase == Phase::Playing);
    TEST_ASSERT_TRUE(f.level == LevelId::World64);
    TEST_ASSERT_TRUE(f.player.big);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World63) == LevelId::World64);
}

void test_world64_layout_blocks_and_hazards(void) {
    World w;
    w.debugStartInLevel(LevelId::World64);
    TEST_ASSERT_TRUE(w.level == LevelId::World64);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("6-4", w.def().label);
    TEST_ASSERT_EQUAL_INT(6, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Castle);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Castle);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(-1, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bulletFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().lakituStopX);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(7, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(160, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(104, w.def().flameSpawnX);

    // Counts: 7 blocks (1 power ? + 6 HiddenCoin), 0 hidden 1-Ups, 0
    // enemies, 0 coins, 1 lift, 4 lava, 11 fire bars, 3 Podoboos.
    TEST_ASSERT_EQUAL_INT(7, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(7, w.blockCount);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(30, 6)].kind == BlockKind::QuestionPower);
    const int hidden[6][2] = {
        {106, 9}, {107, 5}, {109, 9}, {110, 5}, {112, 9}, {113, 5},
    };
    for (const auto& hc : hidden) {
        const int bi = w.findBlock(hc[0], hc[1]);
        TEST_ASSERT_TRUE(bi >= 0);
        TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::HiddenCoin);
        TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Active);
        TEST_ASSERT_TRUE(w.isCellSolid(hc[0], hc[1]));
    }
    TEST_ASSERT_FALSE(w.isCellSolid(108, 9));
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(0, w.coinCount);
    TEST_ASSERT_EQUAL_INT(1, w.platformCount);
    TEST_ASSERT_EQUAL_INT(4, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(11, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(3, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.coralCount);
    TEST_ASSERT_EQUAL_INT(0, w.cannonCount);

    // 11 EmptyBlock hard pivots are solid but not interactive blocks.
    const int empty[11][2] = {
        {23, 6}, {30, 10}, {37, 6}, {49, 6}, {60, 6}, {67, 6},
        {76, 9}, {80, 4}, {84, 9}, {88, 4}, {92, 9},
    };
    for (const auto& e : empty) {
        TEST_ASSERT_EQUAL_INT(-1, w.findBlock(e[0], e[1]));
        TEST_ASSERT_TRUE(w.isCellSolid(e[0], e[1]));
    }

    // Solidity samples.
    TEST_ASSERT_TRUE(w.isCellSolid(0, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(2, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(13, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(13, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(14, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(15, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(23, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(23, 6));
    TEST_ASSERT_FALSE(w.isCellSolid(26, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(29, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(30, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(32, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(35, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(37, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(71, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(72, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(72, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(76, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(80, 3));
    TEST_ASSERT_TRUE(w.isCellSolid(80, 4));
    TEST_ASSERT_TRUE(w.isCellSolid(80, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(88, 3));
    TEST_ASSERT_TRUE(w.isCellSolid(88, 4));
    TEST_ASSERT_TRUE(w.isCellSolid(92, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(97, 3));
    TEST_ASSERT_TRUE(w.isCellSolid(103, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(104, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(104, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(115, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(116, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(120, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(120, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(123, 4));
    TEST_ASSERT_FALSE(w.isCellSolid(123, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(123, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(128, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(128, 10));    // bridge span
    TEST_ASSERT_TRUE(w.isCellSolid(140, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(128, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(140, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(141, 8));    // axe cell
    TEST_ASSERT_TRUE(w.isCellSolid(141, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(142, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(142, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(143, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(144, 2));
    TEST_ASSERT_TRUE(w.isCellSolid(144, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(153, 11));
    TEST_ASSERT_FALSE(w.isCellSolid(153, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(153, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(159, 14));

    // Hazards: 11 short slow fire bars (9 ccw = dir -1, 2 cw = dir +1),
    // 3 Podoboos, 4 lava pools.
    const int bars[11][3] = {
        {23, 6, -1}, {30, 10, -1}, {37, 6, -1}, {49, 6, -1}, {60, 6, -1},
        {67, 6, -1}, {76, 9, -1}, {80, 4, 1}, {84, 9, -1}, {88, 4, 1},
        {92, 9, -1},
    };
    for (int i = 0; i < 11; ++i) {
        TEST_ASSERT_EQUAL_INT(6, World::fireBarBallCount(w.fireBars[i].length));
        TEST_ASSERT_EQUAL_UINT8(World::kFireBarSpeedSlow, w.fireBars[i].speed);
        TEST_ASSERT_EQUAL_INT(bars[i][2], w.fireBars[i].dir);
        TEST_ASSERT_EQUAL_INT(bars[i][0], w.fireBars[i].tx);
        TEST_ASSERT_EQUAL_INT(bars[i][1], w.fireBars[i].ty);
    }
    const int pods[3][2] = {{27, 13}, {33, 13}, {131, 13}};
    for (int i = 0; i < 3; ++i) {
        TEST_ASSERT_EQUAL_INT(pods[i][0], w.podoboos[i].tx);
        TEST_ASSERT_EQUAL_INT(pods[i][1], w.podoboos[i].ty);
    }
    const struct { uint8_t x, y, w, h; } pools[4] = {
        {13, 12, 2, 3}, {26, 13, 3, 2}, {32, 13, 3, 2}, {128, 13, 13, 2},
    };
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_EQUAL_UINT8(pools[i].x, w.lava[i].tx);
        TEST_ASSERT_EQUAL_UINT8(pools[i].y, w.lava[i].ty);
        TEST_ASSERT_EQUAL_UINT8(pools[i].w, w.lava[i].w);
        TEST_ASSERT_EQUAL_UINT8(pools[i].h, w.lava[i].h);
    }
    const Platform& p = w.platforms[0];
    TEST_ASSERT_TRUE(p.kind == PlatformKind::Horizontal);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, p.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 6.0f * 16.0f, p.y);
    TEST_ASSERT_EQUAL_INT(32, p.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, p.minX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, p.maxX);
    TEST_ASSERT_TRUE(p.dir < 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, p.speed);

    // Boss: world 6 = Bloober, bridge 128/10/13, axe (141,8), flame col 104.
    TEST_ASSERT_EQUAL_INT(0, w.def().bossRoom);
    TEST_ASSERT_EQUAL_INT(135, w.def().bossX);
    TEST_ASSERT_EQUAL_INT(10, w.def().bossY);
    TEST_ASSERT_EQUAL_INT(141, w.def().axeX);
    TEST_ASSERT_EQUAL_INT(8, w.def().axeY);
    TEST_ASSERT_EQUAL_INT(128, w.def().bridgeX);
    TEST_ASSERT_EQUAL_INT(10, w.def().bridgeY);
    TEST_ASSERT_EQUAL_INT(13, w.def().bridgeWidth);
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_FALSE(w.boss.real);
    TEST_ASSERT_EQUAL_UINT8(6, w.boss.fakeKind);
    TEST_ASSERT_EQUAL_UINT8(6, w.boss.world);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, w.boss.originX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f - 32.0f, w.boss.y);
    TEST_ASSERT_TRUE(w.axe.present);
    TEST_ASSERT_EQUAL_INT(141, w.axe.tx);
    TEST_ASSERT_EQUAL_INT(8, w.axe.ty);
    TEST_ASSERT_TRUE(w.bridge.present);
    TEST_ASSERT_EQUAL_UINT8(128, w.bridge.x);
    TEST_ASSERT_EQUAL_UINT8(10, w.bridge.y);
    TEST_ASSERT_EQUAL_UINT8(13, w.bridge.width);
    TEST_ASSERT_FALSE(w.bossAwake());
    TEST_ASSERT_FALSE(w.flameStreamArmed());
}

void test_world64_lift_hidden_blocks_and_lava(void) {
    // Hidden coin blocks: 6 coins / 1200 score, used-block behaviour.
    World w;
    w.debugStartInLevel(LevelId::World64);
    TEST_ASSERT_EQUAL_STRING("6-4", w.def().label);
    const int hidden[6][2] = {
        {106, 9}, {107, 5}, {109, 9}, {110, 5}, {112, 9}, {113, 5},
    };
    w.bumpBlockAt(106, 9);
    int bi = w.findBlock(106, 9);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Used);
    TEST_ASSERT_EQUAL_UINT16(1, w.coinsCollected);
    TEST_ASSERT_EQUAL_UINT32(200, w.score);
    TEST_ASSERT_TRUE(hasSfx(w, Sfx::Coin));
    TEST_ASSERT_TRUE(w.isCellSolid(106, 9));
    w.bumpBlockAt(106, 9);
    TEST_ASSERT_EQUAL_UINT16(1, w.coinsCollected);
    TEST_ASSERT_EQUAL_UINT32(200, w.score);
    for (int i = 1; i < 6; ++i) w.bumpBlockAt(hidden[i][0], hidden[i][1]);
    TEST_ASSERT_EQUAL_UINT16(6, w.coinsCollected);
    TEST_ASSERT_EQUAL_UINT32(1200, w.score);

    // Lift: 138 -> 135 in 96 ticks, wraps to 138, carries the hero.
    World l;
    l.debugStartInLevel(LevelId::World64);
    l.fireBarCount = 0;
    l.podobooCount = 0;
    l.lavaCount = 0;
    l.player.starTicks = 30000;
    l.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f - 0.5f, l.platforms[0].x);
    World h;
    h.debugStartInLevel(LevelId::World64);
    h.fireBarCount = 0;
    h.podobooCount = 0;
    h.lavaCount = 0;
    h.player.starTicks = 30000;
    stepN(h, 96);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 135.0f * 16.0f, h.platforms[0].x);
    h.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 138.0f * 16.0f, h.platforms[0].x);
    World c;
    c.debugStartInLevel(LevelId::World64);
    c.fireBarCount = 0;
    c.podobooCount = 0;
    c.lavaCount = 0;
    c.player.starTicks = 30000;
    const float px = c.platforms[0].x;
    c.teleportPlayerFeet(px + 16.0f, c.platforms[0].y);
    c.player.onGround = true;
    const float startX = c.player.x;
    stepN(c, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startX - 2.0f, c.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, px - 2.0f, c.platforms[0].x);

    // The first lava pool's top row kills like a pit.
    World lv;
    lv.debugStartInLevel(LevelId::World64);
    lv.fireBarCount = 0;
    lv.podobooCount = 0;
    lv.teleportPlayerFeet(13.0f * 16.0f + 2.0f, 12.0f * 16.0f);
    lv.player.onGround = false;
    lv.debugStep(InputState{});
    TEST_ASSERT_TRUE(lv.phase == Phase::Dying);
}

void test_world64_boss_hammers_and_secondary_flame_params(void) {
    TEST_ASSERT_TRUE(levelDef(LevelId::World64).secondaryHardMode);
    TEST_ASSERT_FALSE(levelDef(LevelId::World14).secondaryHardMode);
    TEST_ASSERT_FALSE(levelDef(LevelId::World24).secondaryHardMode);

    World w;
    w.debugStartInLevel(LevelId::World64);
    w.fireBarCount = 0;
    w.podobooCount = 0;
    w.lavaCount = 0;
    w.player.starTicks = 30000;
    TEST_ASSERT_FALSE(w.hardMode());
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_FALSE(w.boss.real);
    TEST_ASSERT_EQUAL_UINT8(6, w.boss.fakeKind);
    TEST_ASSERT_FALSE(w.bossAwake());
    TEST_ASSERT_FALSE(w.flameStreamArmed());
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks - World::kFlameTimerHardCut,
                            w.boss.breathTimer);

    // Edge stream arms at camera >= col 86 (1376 px): first flame row 144,
    // $60 secondary move force (11 px over 8 ticks).
    w.teleportPlayerFeet(95.0f * 16.0f, 10.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});            // camera catches up
    TEST_ASSERT_TRUE(w.cameraX >= 1376.0f);
    TEST_ASSERT_FALSE(w.bossAwake());
    w.debugStep(InputState{});            // arms and fires the first flame
    TEST_ASSERT_TRUE(w.flameStreamArmed());
    TEST_ASSERT_FALSE(w.bossAwake());
    Flame* first = nullptr;
    for (auto& f : w.flames) {
        if (f.active) first = &f;
    }
    TEST_ASSERT_TRUE(first != nullptr);
    TEST_ASSERT_EQUAL_INT(144, first->targetY);
    const float spawnX = w.cameraX + 240.0f + World::kFlameEdgeOffset;
    TEST_ASSERT_FLOAT_WITHIN(0.01f, spawnX - 2.0f, first->x);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(0 - 0x60), first->moveForce);
    stepN(w, 7);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, spawnX - 11.0f, first->x);

    // Stream cadence (secondary): FlameTimerData[0] + $20 - $10 = 207 ticks.
    World c;
    c.debugStartInLevel(LevelId::World64);
    c.fireBarCount = 0;
    c.podobooCount = 0;
    c.lavaCount = 0;
    c.player.starTicks = 30000;
    c.teleportPlayerFeet(95.0f * 16.0f, 10.0f * 16.0f);
    c.player.onGround = true;
    c.debugStep(InputState{});
    c.debugStep(InputState{});
    const int hardTimer = static_cast<int>(World::kFlameTimerData[0]) +
                          static_cast<int>(World::kFlameTimerBase) -
                          static_cast<int>(World::kFlameTimerHardCut);
    TEST_ASSERT_EQUAL_INT(207, hardTimer);
    stepN(c, hardTimer);
    int second = 0;
    for (const auto& f : c.flames) {
        if (f.active && f.targetY == 128) ++second;
    }
    TEST_ASSERT_EQUAL_INT(0, second);
    c.debugStep(InputState{});
    for (const auto& f : c.flames) {
        if (f.active && f.targetY == 128) ++second;
    }
    TEST_ASSERT_EQUAL_INT(1, second);

    // Camera reaches Bowser (col 117): he wakes and the edge stream stops.
    c.teleportPlayerFeet(130.0f * 16.0f, 10.0f * 16.0f);
    c.player.onGround = true;
    c.debugStep(InputState{});            // camera catches up
    TEST_ASSERT_FALSE(c.bossAwake());
    c.debugStep(InputState{});
    TEST_ASSERT_TRUE(c.bossAwake());
    TEST_ASSERT_FALSE(c.flameStreamArmed());

    // World 6 Boss: no flame breath from the mouth, hammers in the drop
    // phase (every 4th tick, vx = -HammerSpeedX facing left).
    for (auto& f : c.flames) f.active = false;
    c.boss.frameTimer = 0;
    c.boss.y -= 24.0f;
    c.boss.onGround = false;
    bool spawned = false;
    for (int i = 0; i < 4 && !spawned; ++i) {
        c.debugStep(InputState{});
        for (const auto& h : c.hammers) spawned = spawned || h.active;
    }
    TEST_ASSERT_TRUE(spawned);
    bool sawHammer = false;
    for (const auto& h : c.hammers) {
        if (!h.active) continue;
        sawHammer = true;
        TEST_ASSERT_FLOAT_WITHIN(0.01f, -World::kHammerSpeedX, h.vx);
        TEST_ASSERT_TRUE(h.vy > -World::kHammerSpeedY);
    }
    TEST_ASSERT_TRUE(sawHammer);
    for (auto& f : c.flames) f.active = false;
    for (int i = 0; i < 80; ++i) c.debugStep(InputState{});
    for (const auto& f : c.flames) TEST_ASSERT_FALSE(f.active);
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks - World::kFlameTimerHardCut,
                            c.boss.breathTimer);
}

void test_world64_axe_retainer_and_world71_card(void) {
    // Unlock the session world select, pick a non-default world, then play
    // 6-4 directly (debugStartInLevel keeps the session fields).
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugStartBossRoom(8, 30, 11, 33, 10, 26, 11, 8);
    w.triggerAxeForTest();
    for (int i = 0; i < 400 && w.phase == Phase::CastleVictory; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    stepN(w, World::kCastleMessageTicks * 5);
    TEST_ASSERT_EQUAL_UINT8(4, w.castleMessageStage());
    InputState bIn;
    bIn.run = true;
    w.debugStep(bIn);
    TEST_ASSERT_TRUE(w.phase == Phase::Title);
    TEST_ASSERT_TRUE(w.hardModeUnlocked());
    w.debugStep(InputState{});            // release B
    for (int i = 0; i < 2; ++i) {         // world select 1 -> 3
        w.debugStep(bIn);
        w.debugStep(InputState{});
    }
    TEST_ASSERT_EQUAL_UINT8(3, w.worldSelect());

    w.debugStartInLevel(LevelId::World64);
    TEST_ASSERT_TRUE(w.hardModeUnlocked());
    TEST_ASSERT_EQUAL_UINT8(3, w.worldSelect());
    w.fireBarCount = 0;
    w.podobooCount = 0;
    w.lavaCount = 0;
    w.player.starTicks = 30000;
    TEST_ASSERT_TRUE(w.level == LevelId::World64);
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_FALSE(w.bossAwake());

    // Touch the axe from the pillar top (feet row 9): bridge collapses one
    // tile per 4 ticks, then the 3-line retainer message advances to the
    // WORLD 7-1 card keeping the hero's power form and the run state.
    w.teleportPlayerFeet(141.0f * 16.0f + 2.0f, 9.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.axe.collected);
    TEST_ASSERT_TRUE(w.phase == Phase::CastleVictory);
    w.player.big = true;
    w.player.height = kPlayerBigHeight;
    stepN(w, World::kBridgeCollapseTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.bridge.removed);
    TEST_ASSERT_FALSE(w.isBridgeSolid(140, 10));
    TEST_ASSERT_TRUE(w.isBridgeSolid(139, 10));
    int guard = 0;
    while (w.phase == Phase::CastleVictory && guard++ < 600) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    TEST_ASSERT_FALSE(w.castleEnding());
    TEST_ASSERT_EQUAL_UINT8(13, w.bridge.removed);
    TEST_ASSERT_FALSE(w.boss.active);
    TEST_ASSERT_EQUAL_UINT8(0, w.castleMessageStage());
    TEST_ASSERT_EQUAL_UINT8(3, World::castleMessageCount(false));
    TEST_ASSERT_EQUAL_STRING("THANK YOU MARIO!", World::castleMessageLine(false, 0));
    TEST_ASSERT_EQUAL_STRING("BUT OUR PRINCESS IS IN", World::castleMessageLine(false, 1));
    TEST_ASSERT_EQUAL_STRING("ANOTHER CASTLE!", World::castleMessageLine(false, 2));
    w.score = 4321;
    w.coinsCollected = 13;
    w.lives = 2;
    stepN(w, World::kCastleMessageTicks);
    stepN(w, World::kCastleMessageTicks);
    stepN(w, World::kCastleMessageTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_FALSE(w.castleEnding());
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World71);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_EQUAL_UINT32(4321, w.score);
    TEST_ASSERT_EQUAL_UINT16(13, w.coinsCollected);
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World71);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("7-1", w.def().label);
    TEST_ASSERT_TRUE(w.player.big);
    TEST_ASSERT_TRUE(w.hardModeUnlocked());
    TEST_ASSERT_EQUAL_UINT8(3, w.worldSelect());
}

void test_world6_world_select_launches_world61(void) {
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugStartBossRoom(8, 30, 11, 33, 10, 26, 11, 8);
    w.triggerAxeForTest();
    for (int i = 0; i < 400 && w.phase == Phase::CastleVictory; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    stepN(w, World::kCastleMessageTicks * 5);
    TEST_ASSERT_EQUAL_UINT8(4, w.castleMessageStage());
    InputState bIn;
    bIn.run = true;
    w.debugStep(bIn);
    TEST_ASSERT_TRUE(w.phase == Phase::Title);
    TEST_ASSERT_TRUE(w.hardModeUnlocked());
    w.debugStep(InputState{});            // release B
    for (int i = 0; i < 5; ++i) {         // world select 1 -> 6
        w.debugStep(bIn);
        w.debugStep(InputState{});
    }
    TEST_ASSERT_EQUAL_UINT8(6, w.worldSelect());
    InputState startIn;
    startIn.start = true;
    w.debugStep(startIn);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World61);
    TEST_ASSERT_TRUE(w.hardMode());
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World61);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("6-1", w.def().label);
}

void test_world7_progression_ids_and_capacities(void) {
    TEST_ASSERT_EQUAL_INT(24, static_cast<int>(LevelId::World71));
    TEST_ASSERT_EQUAL_INT(25, static_cast<int>(LevelId::World72));
    TEST_ASSERT_EQUAL_INT(26, static_cast<int>(LevelId::World73));
    TEST_ASSERT_EQUAL_INT(27, static_cast<int>(LevelId::World74));
    TEST_ASSERT_EQUAL_INT(32, static_cast<int>(LevelId::Count));
    TEST_ASSERT_EQUAL_INT(28, static_cast<int>(LevelId::World81));
    TEST_ASSERT_EQUAL_INT(29, static_cast<int>(LevelId::World82));
    TEST_ASSERT_EQUAL_INT(30, static_cast<int>(LevelId::World83));
    TEST_ASSERT_EQUAL_INT(31, static_cast<int>(LevelId::World84));

    const LevelId w7[4] = {LevelId::World71, LevelId::World72,
                           LevelId::World73, LevelId::World74};
    const char* labels[4] = {"7-1", "7-2", "7-3", "7-4"};
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_EQUAL_STRING(labels[i], levelDef(w7[i]).label);
        TEST_ASSERT_EQUAL_INT(7, levelDef(w7[i]).world);
        TEST_ASSERT_TRUE(levelDef(w7[i]).secondaryHardMode);
    }

    TEST_ASSERT_TRUE(nextLevel(LevelId::World64) == LevelId::World71);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World71) == LevelId::World72);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World72) == LevelId::World73);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World73) == LevelId::World74);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World74) == LevelId::World81);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World81) == LevelId::World82);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World82) == LevelId::World83);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World83) == LevelId::World84);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World84) == LevelId::World11);

    // D1/D2 capacities: 16 cannons and 6 loops; every World 7/8 table fits.
    TEST_ASSERT_EQUAL_INT(16, World::kMaxCannons);
    TEST_ASSERT_TRUE(World::kMaxCannons >= 13);
    TEST_ASSERT_EQUAL_INT(6, World::kMaxLoops);
    TEST_ASSERT_EQUAL_INT(64, World::kMaxEnemies);
    TEST_ASSERT_EQUAL_INT(13, levelDef(LevelId::World71).cannonCount);
    TEST_ASSERT_TRUE(levelDef(LevelId::World71).cannonCount <= World::kMaxCannons);
    TEST_ASSERT_TRUE(levelDef(LevelId::World71).enemyCount <= World::kMaxEnemies);
    TEST_ASSERT_TRUE(levelDef(LevelId::World72).enemyCount <= World::kMaxEnemies);
    TEST_ASSERT_TRUE(levelDef(LevelId::World72).coinCount <= World::kMaxCoins);
    TEST_ASSERT_TRUE(levelDef(LevelId::World73).enemyCount <= World::kMaxEnemies);
    TEST_ASSERT_TRUE(levelDef(LevelId::World74).loopCount <= World::kMaxLoops);
    TEST_ASSERT_TRUE(levelDef(LevelId::World74).platformCount <= World::kMaxPlatforms);
    const LevelId w8[4] = {LevelId::World81, LevelId::World82,
                           LevelId::World83, LevelId::World84};
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_TRUE(levelDef(w8[i]).enemyCount <= World::kMaxEnemies);
        TEST_ASSERT_TRUE(levelDef(w8[i]).loopCount <= World::kMaxLoops);
        TEST_ASSERT_TRUE(levelDef(w8[i]).platformCount <= World::kMaxPlatforms);
    }
}

void test_world71_layout_blocks_and_coins(void) {
    World w;
    w.debugStartInLevel(LevelId::World71);
    TEST_ASSERT_TRUE(w.level == LevelId::World71);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("7-1", w.def().label);
    TEST_ASSERT_EQUAL_INT(7, w.def().world);
    TEST_ASSERT_EQUAL_INT(2, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(192, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(96, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(179, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(183, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(2, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().lakituStopX);

    // 51 table blocks + hidden 1-Up (40 main + 11 bonus; runtime room 0 has
    // 41 including the hidden block).
    TEST_ASSERT_EQUAL_INT(51, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(1, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(41, w.blockCount);
    int tBlocks = 0, tQCoin = 0, tBrick = 0, tPower = 0, tTen = 0;
    for (int i = 0; i < w.def().blockCount; ++i) {
        const auto& b = w.def().blocks[i];
        ++tBlocks;
        if (b.kind == superpixelroot::level_data::kBlockQuestionCoin) ++tQCoin;
        else if (b.kind == superpixelroot::level_data::kBlockBrick) ++tBrick;
        else if (b.kind == superpixelroot::level_data::kBlockPowerBrick) ++tPower;
        else if (b.kind == superpixelroot::level_data::kBlockTenCoins) ++tTen;
    }
    TEST_ASSERT_EQUAL_INT(51, tBlocks);
    TEST_ASSERT_EQUAL_INT(4, tQCoin);
    TEST_ASSERT_EQUAL_INT(44, tBrick);
    TEST_ASSERT_EQUAL_INT(2, tPower);
    TEST_ASSERT_EQUAL_INT(1, tTen);

    int qCoin = 0, brick = 0, power = 0, ten = 0, hidden = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        switch (w.blocks[i].kind) {
            case BlockKind::QuestionCoin: ++qCoin; break;
            case BlockKind::Brick: ++brick; break;
            case BlockKind::PowerBrick: ++power; break;
            case BlockKind::TenCoinBrick: ++ten; break;
            case BlockKind::HiddenOneUp: ++hidden; break;
            default: TEST_FAIL_MESSAGE("7-1 unexpected block kind");
        }
    }
    TEST_ASSERT_EQUAL_INT(4, qCoin);
    TEST_ASSERT_EQUAL_INT(33, brick);
    TEST_ASSERT_EQUAL_INT(2, power);
    TEST_ASSERT_EQUAL_INT(1, ten);
    TEST_ASSERT_EQUAL_INT(1, hidden);
    for (int x = 39; x <= 42; ++x) {
        const int bi = w.findBlock(x, 9);
        TEST_ASSERT_TRUE(bi >= 0);
        TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::QuestionCoin);
    }
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(27, 5)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(151, 2)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(65, 9)].kind == BlockKind::TenCoinBrick);
    const int hi = w.findBlock(93, 5);
    TEST_ASSERT_TRUE(hi >= 0);
    TEST_ASSERT_TRUE(w.blocks[hi].kind == BlockKind::HiddenOneUp);

    // 19 coins, all in the underground bonus room.
    TEST_ASSERT_EQUAL_INT(19, w.coinCount);
    int row5 = 0, row7 = 0, row9 = 0;
    for (int i = 0; i < w.coinCount; ++i) {
        TEST_ASSERT_EQUAL_UINT8(1, w.coins[i].room);
        if (w.coins[i].ty == 5) ++row5;
        if (w.coins[i].ty == 7) ++row7;
        if (w.coins[i].ty == 9) ++row9;
    }
    TEST_ASSERT_EQUAL_INT(5, row5);
    TEST_ASSERT_EQUAL_INT(7, row7);
    TEST_ASSERT_EQUAL_INT(7, row9);

    // 15 enemies (10 stream entries incl. the 4 hard-only ones + 5 Piranha).
    TEST_ASSERT_EQUAL_INT(15, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(15, w.enemyCount);
    auto has = [&](int x, int y, EnemyType t) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == y && e.type == t &&
                e.spawnGroup == 0) return true;
        }
        return false;
    };
    TEST_ASSERT_TRUE(has(26, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(44, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(53, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(65, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(84, 13, EnemyType::HammerBro));
    TEST_ASSERT_TRUE(has(86, 9, EnemyType::HammerBro));
    TEST_ASSERT_TRUE(has(135, 13, EnemyType::HammerBro));
    TEST_ASSERT_TRUE(has(137, 9, EnemyType::HammerBro));
    TEST_ASSERT_TRUE(has(114, 13, EnemyType::Koopa));
    TEST_ASSERT_TRUE(has(169, 4, EnemyType::Buzzy));
    TEST_ASSERT_TRUE(has(76, 10, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(has(93, 10, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(has(109, 10, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(has(115, 11, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(has(128, 11, EnemyType::PiranhaPlant));

    // Trampoline, 13 Turtle Cannons (incl. double stacks), no platforms or
    // hazards.
    TEST_ASSERT_EQUAL_INT(1, w.trampolineCount);
    TEST_ASSERT_EQUAL_UINT8(151, w.trampolines[0].tx);
    TEST_ASSERT_EQUAL_UINT8(11, w.trampolines[0].ty);
    TEST_ASSERT_EQUAL_INT(0, w.platformCount);
    TEST_ASSERT_EQUAL_INT(0, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(0, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.coralCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().textCount);
    TEST_ASSERT_EQUAL_INT(13, w.cannonCount);
    const uint8_t kCannons[13][3] = {
        {19, 11, 2}, {28, 10, 2}, {28, 12, 1}, {36, 11, 2}, {46, 10, 3},
        {56, 10, 2}, {56, 12, 1}, {64, 7, 2}, {68, 11, 2}, {104, 11, 2},
        {122, 11, 2}, {146, 10, 2}, {146, 12, 1},
    };
    for (int i = 0; i < 13; ++i) {
        TEST_ASSERT_EQUAL_UINT8(kCannons[i][0], w.cannons[i].tx);
        TEST_ASSERT_EQUAL_UINT8(kCannons[i][1], w.cannons[i].ty);
        TEST_ASSERT_EQUAL_UINT8(kCannons[i][2], w.cannons[i].heightTiles);
    }
    TEST_ASSERT_TRUE(w.isCannonSolid(19, 11));
    TEST_ASSERT_TRUE(w.isCannonSolid(19, 12));
    TEST_ASSERT_FALSE(w.isCannonSolid(19, 13));
    TEST_ASSERT_TRUE(w.isCannonSolid(28, 10));
    TEST_ASSERT_TRUE(w.isCannonSolid(28, 11));
    TEST_ASSERT_TRUE(w.isCannonSolid(28, 12));
    TEST_ASSERT_TRUE(w.isCannonSolid(56, 12));
    TEST_ASSERT_TRUE(w.isCannonSolid(64, 7));
    TEST_ASSERT_TRUE(w.isCannonSolid(64, 8));
    TEST_ASSERT_TRUE(w.isCannonSolid(146, 10));
    TEST_ASSERT_TRUE(w.isCannonSolid(146, 12));

    // Terrain / solidity samples.
    TEST_ASSERT_TRUE(w.isCellSolid(0, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(72, 14));
    TEST_ASSERT_TRUE(w.isCellSolid(75, 13));
    TEST_ASSERT_TRUE(w.isCellSolid(191, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(73, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(74, 14));
    TEST_ASSERT_FALSE(w.isCellSolid(152, 13));
    // Hard blocks: row_solid (64,9), col 141 rows 10..12, two staircases,
    // flagpole base.
    TEST_ASSERT_TRUE(w.isCellSolid(64, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(64, 8));    // floating cannon stack covers it
    TEST_ASSERT_TRUE(w.isCellSolid(141, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(141, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(141, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(153, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(153, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(158, 7));
    TEST_ASSERT_FALSE(w.isCellSolid(158, 6));
    TEST_ASSERT_TRUE(w.isCellSolid(162, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(162, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(169, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(170, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(170, 4));
    TEST_ASSERT_TRUE(w.isCellSolid(179, 12));
    // Bricks / ? row / pipes.
    const int bricksSolid[10][2] = {
        {27, 5}, {65, 9}, {82, 5}, {82, 9}, {134, 5},
        {134, 9}, {149, 8}, {153, 6}, {66, 9}, {39, 9},
    };
    for (const auto& b : bricksSolid) {
        TEST_ASSERT_TRUE(w.isCellSolid(b[0], b[1]));
        TEST_ASSERT_FALSE(w.isCellSolid(b[0], b[1] - 1));
    }
    for (int x = 39; x <= 42; ++x) {
        TEST_ASSERT_TRUE(w.isCellSolid(x, 9));
    }
    TEST_ASSERT_FALSE(w.isCellSolid(39, 8));
    const int pipes[10][2] = {
        {76, 10}, {77, 12}, {93, 10}, {94, 12}, {109, 10},
        {110, 12}, {115, 11}, {116, 12}, {128, 11}, {129, 12},
    };
    for (const auto& p : pipes) TEST_ASSERT_TRUE(w.isCellSolid(p[0], p[1]));
    TEST_ASSERT_FALSE(w.isCellSolid(75, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(78, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(92, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(95, 10));
    // Decorative art non-solid; hidden 1-Up / jumping board solid in rules.
    const int decor[9][2] = {
        {0, 5}, {2, 2}, {183, 10}, {5, 8}, {179, 2},
        {179, 5}, {27, 2}, {14, 12}, {13, 10},
    };
    for (const auto& d : decor) TEST_ASSERT_FALSE(w.isCellSolid(d[0], d[1]));
    TEST_ASSERT_TRUE(w.isCellSolid(93, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(151, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(151, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(151, 10));

    // Secondary hard on: all 10 stream entries load; Hard Mode adds no
    // Goomba substitution (7-1 has no Goombas in its table).
    World h;
    h.debugSetHardMode(true);
    h.debugStartInLevel(LevelId::World71);
    TEST_ASSERT_TRUE(h.hardMode());
    TEST_ASSERT_EQUAL_INT(15, h.enemyCount);
    int goombas = 0, buzzies = 0;
    for (int i = 0; i < h.enemyCount; ++i) {
        if (h.enemies[i].type == EnemyType::Goomba) ++goombas;
        if (h.enemies[i].type == EnemyType::Buzzy) ++buzzies;
    }
    TEST_ASSERT_EQUAL_INT(0, goombas);
    TEST_ASSERT_EQUAL_INT(1, buzzies);
}

void test_world71_rooms_warps_trampoline_and_enemies(void) {
    // Bonus room 1: 16x15 Underground, 11 plain bricks on the left wall,
    // ceiling/raised floor/exit pipe terrain, 19 coins, no enemies.
    World b;
    b.debugStartInRoom(LevelId::World71, 1);
    TEST_ASSERT_EQUAL_UINT8(1, b.room);
    TEST_ASSERT_TRUE(b.roomDef().theme == RoomTheme::Underground);
    TEST_ASSERT_TRUE(b.inSubRoom());
    TEST_ASSERT_TRUE(b.musicCue == MusicCue::Underground);
    TEST_ASSERT_EQUAL_INT(16, b.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, b.mapHeight());
    TEST_ASSERT_EQUAL_INT(11, b.blockCount);
    for (int i = 0; i < b.blockCount; ++i) {
        TEST_ASSERT_TRUE(b.blocks[i].kind == BlockKind::Brick);
        TEST_ASSERT_EQUAL_UINT8(0, b.blocks[i].tx);
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(2 + i), b.blocks[i].ty);
    }
    TEST_ASSERT_EQUAL_INT(0, b.enemyCount);
    for (int y = 2; y <= 12; ++y) TEST_ASSERT_TRUE(b.isCellSolid(0, y));
    for (int x = 4; x <= 10; ++x) {
        TEST_ASSERT_TRUE(b.isCellSolid(x, 2));      // ceiling row 2
        TEST_ASSERT_FALSE(b.isCellSolid(x, 1));
        for (int y = 10; y <= 12; ++y) TEST_ASSERT_TRUE(b.isCellSolid(x, y));
        TEST_ASSERT_FALSE(b.isCellSolid(x, 9));
    }
    for (int x = 0; x < 16; ++x) {
        TEST_ASSERT_TRUE(b.isCellSolid(x, 13));
        TEST_ASSERT_TRUE(b.isCellSolid(x, 14));
    }
    for (int x = 13; x <= 15; ++x) {
        TEST_ASSERT_TRUE(b.isCellSolid(x, 11));
        TEST_ASSERT_TRUE(b.isCellSolid(x, 12));
    }
    for (int y = 2; y <= 10; ++y) TEST_ASSERT_TRUE(b.isCellSolid(15, y));

    // Warps: main pipe (93,10) -> bonus DropFromTop col 2; bonus mouth
    // (13,11) -> main emerge col 116 feet row 11. Main state is preserved.
    World w;
    w.debugStartInLevel(LevelId::World71);
    TEST_ASSERT_EQUAL_INT(2, w.def().warpCount);
    const WarpDef& w0 = w.def().warps[0];
    TEST_ASSERT_EQUAL_UINT8(0, w0.fromRoom);
    TEST_ASSERT_TRUE(w0.trigger == WarpTrigger::DownOnPipe);
    TEST_ASSERT_EQUAL_UINT8(93, w0.x);
    TEST_ASSERT_EQUAL_UINT8(10, w0.topY);
    TEST_ASSERT_EQUAL_UINT8(0, w0.rows);
    TEST_ASSERT_EQUAL_UINT8(1, w0.toRoom);
    TEST_ASSERT_TRUE(w0.arrival == WarpArrival::DropFromTop);
    TEST_ASSERT_EQUAL_UINT8(2, w0.toX);
    TEST_ASSERT_EQUAL_UINT8(0, w0.toFeetY);
    const WarpDef& w1 = w.def().warps[1];
    TEST_ASSERT_EQUAL_UINT8(1, w1.fromRoom);
    TEST_ASSERT_TRUE(w1.trigger == WarpTrigger::RightIntoMouth);
    TEST_ASSERT_EQUAL_UINT8(13, w1.x);
    TEST_ASSERT_EQUAL_UINT8(11, w1.topY);
    TEST_ASSERT_EQUAL_UINT8(2, w1.rows);
    TEST_ASSERT_EQUAL_UINT8(0, w1.toRoom);
    TEST_ASSERT_TRUE(w1.arrival == WarpArrival::EmergeStanding);
    TEST_ASSERT_EQUAL_UINT8(116, w1.toX);
    TEST_ASSERT_EQUAL_UINT8(11, w1.toFeetY);

    w.enemyCount = 0;
    const int bi = w.findBlock(27, 5);
    TEST_ASSERT_TRUE(bi >= 0);
    w.blocks[bi].state = BlockState::Broken;
    w.teleportPlayerFeet(93.0f * 16.0f + 8.0f, 10.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeDown);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.inSubRoom());
    TEST_ASSERT_TRUE(w.player.visible);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, w.cameraX);
    TEST_ASSERT_EQUAL_INT(11, w.blockCount);
    w.enemyCount = 0;
    w.teleportPlayerFeet(13.0f * 16.0f - 10.0f, 12.0f * 16.0f);
    w.player.onGround = false;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 116.0f * 16.0f,
                             w.player.x + static_cast<float>(w.player.width) * 0.5f);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(27, 5)].state == BlockState::Broken);

    // Jumping board (151,11) launches the hero at -7 px/tick.
    World tr;
    tr.debugStartInLevel(LevelId::World71);
    tr.enemyCount = 0;
    tr.player.starTicks = 30000;
    tr.teleportPlayerFeet(151.0f * 16.0f + 2.0f, 11.0f * 16.0f);
    tr.player.onGround = true;
    tr.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(1, tr.trampolines[0].anim);
    stepN(tr, 16);
    TEST_ASSERT_EQUAL_UINT8(0, tr.trampolines[0].anim);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -7.0f, tr.player.vy);
    TEST_ASSERT_FALSE(tr.player.onGround);
}

void test_world72_layout_rooms_warps_and_secondary_hard(void) {
    World w;
    w.debugStartInLevel(LevelId::World72);
    TEST_ASSERT_TRUE(w.level == LevelId::World72);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("7-2", w.def().label);
    TEST_ASSERT_EQUAL_INT(7, w.def().world);
    TEST_ASSERT_EQUAL_INT(3, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_TRUE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(80, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(22, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(26, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(0, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(14, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(28, w.def().coinCount);
    TEST_ASSERT_EQUAL_INT(3, w.def().currentCount);
    TEST_ASSERT_EQUAL_INT(2, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().platformCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenExitX);
    TEST_ASSERT_EQUAL_INT(1, w.def().waterFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(80, w.def().waterFrenzyStartX);
    TEST_ASSERT_EQUAL_INT(192, w.def().waterFrenzyStopX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flyingFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bulletFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().lakituStopX);
    TEST_ASSERT_EQUAL_UINT8(6, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(16, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(28, w.coinCount);

    // D4: the 7-2 data matches the 2-2 scene geometry (same room dims and
    // solid grids; level_2_2 is reused by kLevelVisuals[World72]).
    const uint8_t* s72[3] = {superpixelroot::level_data::level_7_2::kRoomSolid0,
                             superpixelroot::level_data::level_7_2::kRoomSolid1,
                             superpixelroot::level_data::level_7_2::kRoomSolid2};
    const uint8_t* s22[3] = {superpixelroot::level_data::level_2_2::kRoomSolid0,
                             superpixelroot::level_data::level_2_2::kRoomSolid1,
                             superpixelroot::level_data::level_2_2::kRoomSolid2};
    const int roomSizes[3] = {16 * 15, 192 * 15, 32 * 15};
    for (int r = 0; r < 3; ++r) {
        TEST_ASSERT_EQUAL_INT(superpixelroot::level_data::level_2_2::kRoomWidth[r],
                              superpixelroot::level_data::level_7_2::kRoomWidth[r]);
        TEST_ASSERT_EQUAL_INT(superpixelroot::level_data::level_2_2::kRoomHeight[r],
                              superpixelroot::level_data::level_7_2::kRoomHeight[r]);
        for (int i = 0; i < roomSizes[r]; ++i) {
            TEST_ASSERT_EQUAL_UINT8(s22[r][i], s72[r][i]);
        }
    }

    // Intro room 0: ground, decorative castle, side pipe at cols 8..13.
    TEST_ASSERT_TRUE(w.isCellSolid(6, 13));
    TEST_ASSERT_FALSE(w.isCellSolid(6, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(10, 9) || w.isCellSolid(12, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(12, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(13, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(10, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(11, 12));
    TEST_ASSERT_TRUE(w.isCellSolid(13, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(9, 9));   // arm left of the solid pipe
    TEST_ASSERT_FALSE(w.isCellSolid(0, 8));   // castle non-solid

    // Water room 1: 13 effective Bloopers (the raw (1,71,10) never spawns),
    // 28 coins, 3 currents.
    World wr;
    wr.debugStartInRoom(LevelId::World72, 1);
    TEST_ASSERT_EQUAL_UINT8(1, wr.room);
    TEST_ASSERT_TRUE(wr.roomDef().theme == RoomTheme::Underwater);
    TEST_ASSERT_TRUE(wr.underwater());
    TEST_ASSERT_TRUE(wr.musicCue == MusicCue::Underwater);
    TEST_ASSERT_EQUAL_INT(192, wr.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, wr.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, wr.blockCount);
    TEST_ASSERT_EQUAL_INT(13, wr.enemyCount);
    TEST_ASSERT_EQUAL_INT(28, wr.coinCount);
    TEST_ASSERT_EQUAL_INT(3, wr.currentCount);
    const struct { uint8_t tx, width; } kCurrents[3] = {
        {65, 6}, {130, 10}, {156, 8},
    };
    for (int i = 0; i < 3; ++i) {
        TEST_ASSERT_EQUAL_UINT8(kCurrents[i].tx, wr.currents[i].tx);
        TEST_ASSERT_EQUAL_UINT8(kCurrents[i].width, wr.currents[i].widthTiles);
    }
    const uint8_t kBloopers[13][2] = {
        {22, 13}, {25, 9}, {46, 11}, {52, 9}, {55, 12}, {77, 8},
        {83, 10}, {90, 13}, {94, 5}, {105, 13}, {150, 10}, {173, 13},
        {179, 13},
    };
    for (const auto& b : kBloopers) {
        bool found = false;
        for (int i = 0; i < wr.enemyCount; ++i) {
            const Enemy& e = wr.enemies[i];
            TEST_ASSERT_TRUE(e.type == EnemyType::Blooper);
            TEST_ASSERT_EQUAL_UINT8(1, e.spawnRoom);
            if (e.spawnX == b[0] && e.spawnFeetRow == b[1]) found = true;
        }
        TEST_ASSERT_TRUE(found);
    }
    for (int i = 0; i < wr.enemyCount; ++i) {
        TEST_ASSERT_FALSE(wr.enemies[i].spawnX == 71 &&
                          wr.enemies[i].spawnFeetRow == 10);
    }
    const struct { int x, w; } kHoles[3] = {{66, 5}, {131, 9}, {157, 7}};
    for (int x = 0; x < 192; ++x) {
        bool hole = false;
        for (const auto& h : kHoles) {
            if (x >= h.x && x < h.x + h.w) hole = true;
        }
        TEST_ASSERT_EQUAL_INT(hole ? 0 : 1, wr.isCellSolid(x, 13) ? 1 : 0);
        TEST_ASSERT_EQUAL_INT(hole ? 0 : 1, wr.isCellSolid(x, 14) ? 1 : 0);
    }
    for (int y = 2; y <= 4; ++y) TEST_ASSERT_TRUE(wr.isCellSolid(78, y));
    for (int y = 10; y <= 14; ++y) TEST_ASSERT_TRUE(wr.isCellSolid(78, y));
    for (int y = 2; y <= 5; ++y) TEST_ASSERT_TRUE(wr.isCellSolid(188, y));
    TEST_ASSERT_FALSE(wr.isCellSolid(188, 6));
    TEST_ASSERT_TRUE(wr.isCellSolid(188, 9));
    for (int y = 2; y <= 14; ++y) TEST_ASSERT_TRUE(wr.isCellSolid(190, y));
    TEST_ASSERT_TRUE(wr.isCellSolid(189, 7));
    TEST_ASSERT_TRUE(wr.isCellSolid(189, 8));
    TEST_ASSERT_FALSE(wr.isCellSolid(0, 2));   // water wave row non-solid

    // Ending room 2: 1 Piranha, flagpole base, staircase, castle.
    World we;
    we.debugStartInRoom(LevelId::World72, 2);
    TEST_ASSERT_EQUAL_UINT8(2, we.room);
    TEST_ASSERT_TRUE(we.roomDef().theme == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(we.inSubRoom());
    TEST_ASSERT_FALSE(we.underwater());
    TEST_ASSERT_TRUE(we.musicCue == MusicCue::Overworld);
    TEST_ASSERT_EQUAL_INT(32, we.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, we.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, we.blockCount);
    TEST_ASSERT_EQUAL_INT(1, we.enemyCount);
    TEST_ASSERT_TRUE(we.enemies[0].type == EnemyType::PiranhaPlant);
    TEST_ASSERT_EQUAL_UINT8(2, we.enemies[0].spawnRoom);
    TEST_ASSERT_EQUAL_UINT8(3, we.enemies[0].spawnX);
    TEST_ASSERT_EQUAL_UINT8(11, we.enemies[0].spawnFeetRow);
    for (int y = 11; y <= 12; ++y) {
        TEST_ASSERT_TRUE(we.isCellSolid(3, y));
        TEST_ASSERT_TRUE(we.isCellSolid(4, y));
    }
    for (int x = 0; x < 32; ++x) {
        TEST_ASSERT_TRUE(we.isCellSolid(x, 13));
        TEST_ASSERT_TRUE(we.isCellSolid(x, 14));
    }
    TEST_ASSERT_TRUE(we.isCellSolid(22, 12));   // flagpole base
    TEST_ASSERT_FALSE(we.isCellSolid(22, 6));
    TEST_ASSERT_FALSE(we.isCellSolid(27, 9));   // end castle non-solid
}

void test_world72_intro_water_exit_frenzy_and_checkpoint(void) {
    // Warps match 2-2: intro mouth -> water drop col 2; water exit (189,7..8)
    // -> ending arrival pipe cols 3..4 row 11.
    World w;
    w.debugStartInLevel(LevelId::World72);
    TEST_ASSERT_EQUAL_INT(2, w.def().warpCount);
    TEST_ASSERT_EQUAL_UINT8(0, w.def().warps[0].fromRoom);
    TEST_ASSERT_TRUE(w.def().warps[0].trigger == WarpTrigger::RightIntoMouth);
    TEST_ASSERT_EQUAL_UINT8(10, w.def().warps[0].x);
    TEST_ASSERT_EQUAL_UINT8(11, w.def().warps[0].topY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().warps[0].rows);
    TEST_ASSERT_EQUAL_UINT8(1, w.def().warps[0].toRoom);
    TEST_ASSERT_TRUE(w.def().warps[0].arrival == WarpArrival::DropFromTop);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().warps[0].toX);
    TEST_ASSERT_EQUAL_UINT8(1, w.def().warps[1].fromRoom);
    TEST_ASSERT_TRUE(w.def().warps[1].trigger == WarpTrigger::RightIntoMouth);
    TEST_ASSERT_EQUAL_UINT8(189, w.def().warps[1].x);
    TEST_ASSERT_EQUAL_UINT8(7, w.def().warps[1].topY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().warps[1].rows);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().warps[1].toRoom);
    TEST_ASSERT_TRUE(w.def().warps[1].arrival == WarpArrival::EmergeStanding);
    TEST_ASSERT_EQUAL_UINT8(4, w.def().warps[1].toX);
    TEST_ASSERT_EQUAL_UINT8(11, w.def().warps[1].toFeetY);

    // Intro room ignores input (auto-walk right into the side pipe).
    w.player.fire = true;
    w.player.onGround = true;
    InputState in;
    in.left = true;
    in.jump = true;
    in.run = true;
    w.debugStep(in);
    TEST_ASSERT_TRUE(w.player.vx > 0.0f);
    TEST_ASSERT_FALSE(w.fireballs[0].active);
    w.player.fire = false;

    // Die once in the water room past checkpoint col 80: respawn at col 80.
    w.teleportPlayerFeet(10.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.underwater());
    TEST_ASSERT_EQUAL_INT(13, w.enemyCount);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f * 16.0f + 2.0f, w.player.x);
    w.enemyCount = 0;
    w.player.starTicks = 30000;
    w.teleportPlayerFeet(88.0f * 16.0f + 2.0f, 8.0f * 16.0f);
    w.player.onGround = false;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.cameraX >= 80.0f * 16.0f);
    w.player.starTicks = 0;
    w.hurtPlayerForTest();
    for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f * 16.0f, w.cameraX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));

    // Swim into the exit pipe -> ending room.
    w.enemyCount = 0;
    w.teleportPlayerFeet(189.0f * 16.0f - static_cast<float>(w.player.width) + 0.5f,
                         9.0f * 16.0f);
    w.player.onGround = false;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(2, w.room);
    TEST_ASSERT_TRUE(w.inSubRoom());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f * 16.0f,
                             w.player.x + static_cast<float>(w.player.width) * 0.5f);

    // Water frenzy from col 80 with the SecondaryHardMode cap of 4 active
    // Cheep-cheeps (2-2 Normal uses 3).
    World f;
    f.debugStartInRoom(LevelId::World72, 1);
    f.enemyCount = 0;
    f.player.starTicks = 30000;
    TEST_ASSERT_TRUE(f.def().secondaryHardMode);
    TEST_ASSERT_FALSE(f.hardMode());
    stepN(f, 10);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.teleportPlayerFeet(88.0f * 16.0f + 2.0f, 8.0f * 16.0f);
    f.player.onGround = false;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.cameraX >= 80.0f * 16.0f);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
    TEST_ASSERT_TRUE(f.enemies[0].type == EnemyType::CheepGray);
    stepN(f, 3 * 32);
    TEST_ASSERT_EQUAL_INT(4, f.enemyCount);
    stepN(f, 64);
    TEST_ASSERT_EQUAL_INT(4, f.enemyCount);
}

void test_world73_layout_blocks_coins_and_solids(void) {
    World w;
    w.debugStartInLevel(LevelId::World73);
    TEST_ASSERT_TRUE(w.level == LevelId::World73);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("7-3", w.def().label);
    TEST_ASSERT_EQUAL_INT(7, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Athletic);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(112, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(225, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(230, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(237, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().waterFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(0, w.def().flyingFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(26, w.def().flyingFrenzyStartX);
    TEST_ASSERT_EQUAL_INT(197, w.def().flyingFrenzyStopX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bulletFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().lakituStopX);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);

    TEST_ASSERT_EQUAL_INT(1, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(1, w.blockCount);
    TEST_ASSERT_TRUE(w.blocks[0].kind == BlockKind::QuestionPower);
    TEST_ASSERT_EQUAL_INT(102, w.blocks[0].tx);
    TEST_ASSERT_EQUAL_INT(5, w.blocks[0].ty);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(35, w.coinCount);
    for (int i = 0; i < w.coinCount; ++i) TEST_ASSERT_EQUAL_UINT8(0, w.coins[i].room);
    TEST_ASSERT_EQUAL_INT(0, w.platformCount);
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(0, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.coralCount);
    TEST_ASSERT_EQUAL_INT(0, w.cannonCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().textCount);

    // 7 placed enemies: all load in Normal Mode (placed directly; E_GroundArea8
    // is hard-only in SMB1), including the two flying $10 Paratroopas.
    TEST_ASSERT_EQUAL_INT(7, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(7, w.enemyCount);
    auto has = [&](int x, int y, EnemyType t) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == y && e.type == t &&
                e.spawnGroup == 0 && e.spawnRoom == 0) return true;
        }
        return false;
    };
    TEST_ASSERT_TRUE(has(39, 10, EnemyType::Koopa));
    TEST_ASSERT_TRUE(has(52, 10, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(79, 10, EnemyType::RedKoopa));
    TEST_ASSERT_TRUE(has(95, 10, EnemyType::RedKoopa));
    TEST_ASSERT_TRUE(has(119, 13, EnemyType::RedKoopa));
    TEST_ASSERT_TRUE(has(140, 8, EnemyType::ParatroopaGreenFly));
    TEST_ASSERT_TRUE(has(156, 10, EnemyType::ParatroopaGreenFly));

    // The 368-cell solid grid matches the corrected 7-3 scene: 8-cell end
    // staircase (no (216,4) solid) and the non-solid Alter2 foreground wall.
    int solidCells = 0;
    for (int i = 0; i < 237 * 15; ++i) solidCells += superpixelroot::level_data::level_7_3::kRoomSolid0[i];
    TEST_ASSERT_EQUAL_INT(368, solidCells);
    TEST_ASSERT_FALSE(w.isCellSolid(216, 4));
    TEST_ASSERT_TRUE(w.isCellSolid(215, 5));
    TEST_ASSERT_TRUE(w.isCellSolid(216, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(228, 7));
    TEST_ASSERT_FALSE(w.isCellSolid(228, 8));
    TEST_ASSERT_FALSE(w.isCellSolid(229, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(235, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(236, 12));

    // Terrain samples: ground, gap, tree caps/shafts, bridges/rails, pillars,
    // staircases, flag base, decorative/cloud/foreground/coin tiles.
    const int solid[][2] = {
        {0, 13}, {6, 13}, {6, 14}, {207, 13}, {225, 13}, {225, 14},
        {236, 14}, {8, 13}, {15, 13}, {112, 13}, {119, 13}, {192, 13},
        {204, 13}, {15, 10}, {32, 10}, {48, 10}, {69, 10}, {94, 10},
        {100, 9}, {104, 9}, {128, 10}, {142, 10}, {147, 12}, {154, 12},
        {160, 10}, {184, 10}, {192, 10}, {31, 10}, {31, 14}, {47, 10},
        {99, 9}, {105, 14}, {127, 10}, {146, 12}, {155, 14}, {193, 10},
        {195, 11}, {193, 12}, {196, 12}, {10, 12}, {11, 11}, {12, 10},
        {208, 12}, {209, 11}, {214, 6}, {215, 5}, {216, 5}, {225, 12},
        {102, 5},
    };
    for (const auto& c : solid) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int open[][2] = {
        {7, 13}, {7, 14}, {206, 13}, {206, 14}, {9, 14}, {118, 14},
        {193, 14}, {203, 14}, {16, 9}, {63, 9}, {101, 8}, {147, 11},
        {2, 9}, {2, 10}, {2, 11}, {225, 2}, {225, 5}, {228, 7},
        {228, 8}, {229, 12}, {235, 12}, {236, 12}, {230, 8}, {231, 3},
        {232, 5}, {18, 2}, {40, 13}, {36, 5},
    };
    for (const auto& c : open) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));
}

void test_world73_frenzy_checkpoint_and_flying_paratroopa(void) {
    // Airborne Cheep-cheep frenzy: before col 26 no spawn; cap 4 because of
    // SecondaryHardMode (even in Normal Mode); Stop_Frenzy at col 197.
    World f;
    f.debugStartInLevel(LevelId::World73);
    f.enemyCount = 0;
    stepN(f, 10);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    f.teleportPlayerFeet(40.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    f.player.onGround = true;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.cameraX >= 26.0f * 16.0f);
    TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
    stepN(f, 1);
    stepN(f, 16);
    stepN(f, 96);
    stepN(f, 32);
    TEST_ASSERT_EQUAL_INT(4, f.enemyCount);
    for (int i = 0; i < f.enemyCount; ++i) {
        TEST_ASSERT_TRUE(f.enemies[i].type == EnemyType::CheepRed);
    }
    f.teleportPlayerFeet(217.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    f.player.onGround = true;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.cameraX >= 197.0f * 16.0f);
    for (int i = 0; i < f.enemyCount; ++i) f.enemies[i].state = EnemyState::Dead;
    const int before = f.enemyCount;
    stepN(f, 120);
    TEST_ASSERT_EQUAL_INT(before, f.enemyCount);
    for (int i = 0; i < f.enemyCount; ++i) {
        TEST_ASSERT_FALSE(f.enemies[i].state == EnemyState::Walk);
    }

    // Checkpoint 112 is on the tree-ledge cap; respawn at col 112 feet row 13.
    World w;
    w.debugStartInLevel(LevelId::World73);
    w.enemyCount = 0;
    w.player.starTicks = 30000;
    w.teleportPlayerFeet(119.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.cameraX >= 112.0f * 16.0f);
    w.player.starTicks = 0;
    w.hurtPlayerForTest();
    for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 112.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 112.0f * 16.0f, w.cameraX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
}

void test_world74_layout_terrain_and_hazards(void) {
    World w;
    w.debugStartInLevel(LevelId::World74);
    TEST_ASSERT_TRUE(w.level == LevelId::World74);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("7-4", w.def().label);
    TEST_ASSERT_EQUAL_INT(7, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Castle);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Castle);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(-1, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bulletFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().lakituStopX);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(182, w.def().flameSpawnX);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(7, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(224, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(0, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(6, w.def().loopCount);

    TEST_ASSERT_EQUAL_INT(0, w.blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(0, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(0, w.coinCount);
    TEST_ASSERT_EQUAL_INT(2, w.platformCount);
    TEST_ASSERT_EQUAL_INT(1, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(2, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(4, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.coralCount);
    TEST_ASSERT_EQUAL_INT(0, w.cannonCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().textCount);

    // 1113 gray bricks + 1 hard EmptyBlock pivot at (103,7).
    int solidCells = 0;
    for (int i = 0; i < 224 * 15; ++i) solidCells += superpixelroot::level_data::level_7_4::kRoomSolid0[i];
    TEST_ASSERT_EQUAL_INT(1114, solidCells);
    TEST_ASSERT_EQUAL_INT(-1, w.findBlock(103, 7));
    TEST_ASSERT_TRUE(w.isCellSolid(103, 7));
    TEST_ASSERT_FALSE(w.isCellSolid(103, 8));

    const int solid[][2] = {
        {0, 7}, {2, 7}, {0, 13}, {27, 10}, {31, 10}, {32, 13},
        {34, 9}, {36, 8}, {37, 7}, {38, 6}, {38, 13}, {49, 6},
        {54, 10}, {55, 6}, {65, 6}, {66, 10}, {70, 6}, {70, 13},
        {87, 9}, {88, 6}, {89, 7}, {90, 6}, {91, 6}, {93, 10},
        {95, 10}, {96, 13}, {99, 6}, {102, 6}, {103, 7}, {103, 13},
        {106, 6}, {107, 13}, {110, 6}, {115, 6}, {118, 6},
        {119, 10}, {121, 10}, {123, 6}, {124, 10}, {130, 10},
        {132, 6}, {133, 10}, {135, 10}, {137, 6}, {137, 9},
        {138, 6}, {139, 12}, {140, 11}, {141, 10}, {152, 6},
        {163, 10}, {168, 10}, {178, 10}, {182, 10}, {186, 10},
        {191, 10}, {205, 9}, {206, 3}, {206, 9}, {207, 14},
        {208, 13}, {217, 13}, {223, 14},
    };
    for (const auto& c : solid) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int open[][2] = {
        {16, 13}, {16, 14}, {27, 9}, {32, 10}, {50, 6}, {66, 6},
        {92, 6}, {96, 10}, {100, 13}, {104, 13}, {116, 6},
        {122, 10}, {131, 10}, {136, 10}, {153, 6}, {162, 10},
        {166, 10}, {176, 10}, {180, 10}, {192, 13},
        {205, 8}, {206, 6}, {217, 11}, {217, 12}, {204, 9},
    };
    for (const auto& c : open) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));
    TEST_ASSERT_TRUE(w.isCellSolid(192, 10));    // bridge solid while intact
    for (int x = 192; x <= 204; ++x) TEST_ASSERT_TRUE(w.isBridgeSolid(x, 10));
    TEST_ASSERT_FALSE(w.isBridgeSolid(205, 10));

    // Exact hazard tables.
    const uint8_t lava[4][4] = {
        {16, 13, 11, 2}, {100, 13, 3, 2},
        {104, 13, 3, 2}, {192, 13, 13, 2},
    };
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_EQUAL_UINT8(lava[i][0], w.lava[i].tx);
        TEST_ASSERT_EQUAL_UINT8(lava[i][1], w.lava[i].ty);
        TEST_ASSERT_EQUAL_UINT8(lava[i][2], w.lava[i].w);
        TEST_ASSERT_EQUAL_UINT8(lava[i][3], w.lava[i].h);
    }
    TEST_ASSERT_EQUAL_UINT8(103, w.fireBars[0].tx);
    TEST_ASSERT_EQUAL_UINT8(7, w.fireBars[0].ty);
    TEST_ASSERT_EQUAL_UINT8(0, w.fireBars[0].length);
    TEST_ASSERT_EQUAL_INT(6, World::fireBarBallCount(w.fireBars[0].length));
    TEST_ASSERT_EQUAL_UINT8(World::kFireBarSpeedSlow, w.fireBars[0].speed);
    TEST_ASSERT_EQUAL_INT(1, w.fireBars[0].dir);
    TEST_ASSERT_EQUAL_UINT8(20, w.podoboos[0].tx);
    TEST_ASSERT_EQUAL_UINT8(13, w.podoboos[0].ty);
    TEST_ASSERT_EQUAL_UINT8(196, w.podoboos[1].tx);
    TEST_ASSERT_EQUAL_UINT8(13, w.podoboos[1].ty);

    // Two flimsy lifts: exact fields and geometry.
    const float liftX[2] = {18.0f * 16.0f, 22.0f * 16.0f};
    const float liftY[2] = {7.0f * 16.0f, 8.0f * 16.0f};
    for (int i = 0; i < 2; ++i) {
        const Platform& p = w.platforms[i];
        TEST_ASSERT_TRUE(p.kind == PlatformKind::Flimsy);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, liftX[i], p.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, liftY[i], p.y);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, liftY[i], p.minY);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, liftY[i], p.maxY);
        TEST_ASSERT_EQUAL_INT(32, p.w);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, p.speed);
        TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(p.link));
    }

    // Boss/bridge/axe meta and world 7 Hammer Bro identity.
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_FALSE(w.boss.real);
    TEST_ASSERT_EQUAL_UINT8(7, w.boss.fakeKind);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 199.0f * 16.0f, w.boss.originX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f - 32.0f, w.boss.y);
    TEST_ASSERT_TRUE(w.axe.present);
    TEST_ASSERT_EQUAL_INT(205, w.axe.tx);
    TEST_ASSERT_EQUAL_INT(8, w.axe.ty);
    TEST_ASSERT_TRUE(w.bridge.present);
    TEST_ASSERT_EQUAL_UINT8(192, w.bridge.x);
    TEST_ASSERT_EQUAL_UINT8(10, w.bridge.y);
    TEST_ASSERT_EQUAL_UINT8(13, w.bridge.width);
    TEST_ASSERT_FALSE(w.bossAwake());
    TEST_ASSERT_FALSE(w.flameStreamArmed());
}

void test_world74_flimsy_lifts_firebar_and_secondary_flame(void) {
    // Both flimsy lifts stay until stepped on; the second is independent.
    World p;
    p.debugStartInLevel(LevelId::World74);
    p.fireBarCount = 0;
    p.podobooCount = 0;
    p.lavaCount = 0;
    p.player.starTicks = 30000;
    p.teleportPlayerFeet(18.0f * 16.0f + 2.0f, 7.0f * 16.0f);
    p.player.onGround = true;
    p.debugStep(InputState{});
    TEST_ASSERT_TRUE(p.platforms[0].triggered);
    TEST_ASSERT_FALSE(p.platforms[1].triggered);
    TEST_ASSERT_TRUE(p.platforms[0].y > 7.0f * 16.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.0f * 16.0f, p.platforms[1].y);
    const float fy1 = p.platforms[0].y;
    stepN(p, 6);
    TEST_ASSERT_TRUE(p.platforms[0].y > fy1 + 1.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.0f * 16.0f, p.platforms[1].y);

    // Fire bar: one short slow clockwise bar at (103,7).
    World fb;
    fb.debugStartInLevel(LevelId::World74);
    fb.player.starTicks = 30000;
    TEST_ASSERT_EQUAL_INT(1, fb.fireBarCount);
    TEST_ASSERT_EQUAL_UINT8(103, fb.fireBars[0].tx);
    TEST_ASSERT_EQUAL_UINT8(7, fb.fireBars[0].ty);
    TEST_ASSERT_EQUAL_INT(6, World::fireBarBallCount(fb.fireBars[0].length));
    TEST_ASSERT_EQUAL_UINT8(World::kFireBarSpeedSlow, fb.fireBars[0].speed);
    TEST_ASSERT_EQUAL_INT(1, fb.fireBars[0].dir);

    // SecondaryHardMode is true even in Normal Mode: the edge flame stream
    // uses the $60 move force and 207-tick cadence; Bowser wakes at col 181
    // and the stream disarms.
    World w;
    w.debugStartInLevel(LevelId::World74);
    w.fireBarCount = 0;
    w.podobooCount = 0;
    w.lavaCount = 0;
    w.player.starTicks = 30000;
    TEST_ASSERT_FALSE(w.hardMode());
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks - World::kFlameTimerHardCut,
                            w.boss.breathTimer);
    // Pass all 6 loop checks first so the hero is past the maze triggers and
    // the staged teleports below are not looped back to marker A/B.
    auto passLoops = [](World& w) {
        const int cols[6] = {47, 63, 79, 111, 127, 143};
        const int rows[6] = {13, 10, 6, 6, 10, 6};
        for (int i = 0; i < 6; ++i) {
            w.teleportPlayerFeet(static_cast<float>(cols[i]) * 16.0f + 2.0f,
                                 static_cast<float>(rows[i]) * 16.0f);
            w.player.onGround = true;
            w.debugStep(InputState{});
        }
    };
    passLoops(w);
    w.teleportPlayerFeet(170.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.cameraX >= 2624.0f);       // col 164
    TEST_ASSERT_FALSE(w.bossAwake());
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.flameStreamArmed());
    TEST_ASSERT_FALSE(w.bossAwake());
    Flame* first = nullptr;
    for (auto& f : w.flames) {
        if (f.active) first = &f;
    }
    TEST_ASSERT_TRUE(first != nullptr);
    TEST_ASSERT_EQUAL_INT(144, first->targetY);
    const float spawnX = w.cameraX + 240.0f + World::kFlameEdgeOffset;
    TEST_ASSERT_FLOAT_WITHIN(0.01f, spawnX - 2.0f, first->x);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(0 - 0x60), first->moveForce);
    stepN(w, 7);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, spawnX - 11.0f, first->x);

    World c;
    c.debugStartInLevel(LevelId::World74);
    c.fireBarCount = 0;
    c.podobooCount = 0;
    c.lavaCount = 0;
    c.player.starTicks = 30000;
    passLoops(c);
    c.teleportPlayerFeet(170.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    c.player.onGround = true;
    c.debugStep(InputState{});
    c.debugStep(InputState{});
    const int hardTimer = static_cast<int>(World::kFlameTimerData[0]) +
                          static_cast<int>(World::kFlameTimerBase) -
                          static_cast<int>(World::kFlameTimerHardCut);
    TEST_ASSERT_EQUAL_INT(207, hardTimer);
    stepN(c, hardTimer);
    int second = 0;
    for (const auto& f : c.flames) {
        if (f.active && f.targetY == 128) ++second;
    }
    TEST_ASSERT_EQUAL_INT(0, second);
    c.debugStep(InputState{});
    for (const auto& f : c.flames) {
        if (f.active && f.targetY == 128) ++second;
    }
    TEST_ASSERT_EQUAL_INT(1, second);

    // Camera reaches Bowser (col 181): wakes and disarms the stream.
    c.teleportPlayerFeet(187.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    c.player.onGround = true;
    c.debugStep(InputState{});
    TEST_ASSERT_FALSE(c.bossAwake());
    c.debugStep(InputState{});
    TEST_ASSERT_TRUE(c.bossAwake());
    TEST_ASSERT_FALSE(c.flameStreamArmed());

    // World 7 fake Bowser (Hammer Bro): hammers in the drop phase, no breath.
    // Move the hero onto the bridge at col 200 so the boss and his hammers
    // stay within the screen's right cull bound (cameraX + 240 + 32).
    c.teleportPlayerFeet(200.0f * 16.0f + 2.0f, 10.0f * 16.0f);
    c.player.onGround = true;
    for (auto& f : c.flames) f.active = false;
    c.boss.frameTimer = 0;
    c.boss.y -= 24.0f;
    c.boss.onGround = false;
    bool spawned = false;
    for (int i = 0; i < 4 && !spawned; ++i) {
        c.debugStep(InputState{});
        for (const auto& h : c.hammers) spawned = spawned || h.active;
    }
    TEST_ASSERT_TRUE(spawned);
    bool sawHammer = false;
    for (const auto& h : c.hammers) {
        if (!h.active) continue;
        sawHammer = true;
        TEST_ASSERT_FLOAT_WITHIN(0.01f, -World::kHammerSpeedX, h.vx);
        TEST_ASSERT_TRUE(h.vy > -World::kHammerSpeedY);
    }
    TEST_ASSERT_TRUE(sawHammer);
    for (auto& f : c.flames) f.active = false;
    for (int i = 0; i < 80; ++i) c.debugStep(InputState{});
    for (const auto& f : c.flames) TEST_ASSERT_FALSE(f.active);
    TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks - World::kFlameTimerHardCut,
                            c.boss.breathTimer);
}

void test_world74_grouped_loop_tally(void) {
    const LoopDef* lp = levelDef(LevelId::World74).loops;
    TEST_ASSERT_EQUAL_INT(6, levelDef(LevelId::World74).loopCount);
    const uint8_t trig[6] = {47, 63, 79, 111, 127, 143};
    const uint8_t req[6] = {13, 10, 6, 6, 10, 6};
    const uint8_t destX[6] = {28, 28, 28, 96, 96, 96};
    const uint8_t destY[6] = {10, 10, 10, 13, 13, 13};
    const uint8_t puzzle[6] = {1, 1, 1, 2, 2, 2};
    for (int i = 0; i < 6; ++i) {
        TEST_ASSERT_EQUAL_UINT8(0, lp[i].room);
        TEST_ASSERT_EQUAL_UINT8(trig[i], lp[i].triggerTileX);
        TEST_ASSERT_EQUAL_UINT8(req[i], lp[i].reqFeetRow);
        TEST_ASSERT_EQUAL_UINT8(destX[i], lp[i].destTileX);
        TEST_ASSERT_EQUAL_UINT8(destY[i], lp[i].destFeetRow);
        TEST_ASSERT_EQUAL_UINT8(puzzle[i], lp[i].puzzle);
    }
    // Legacy 4-4 loops stay puzzle 0 (immediate pass/fail).
    TEST_ASSERT_EQUAL_UINT8(0, levelDef(LevelId::World44).loops[0].puzzle);
    TEST_ASSERT_EQUAL_UINT8(0, levelDef(LevelId::World44).loops[1].puzzle);
    TEST_ASSERT_EQUAL_INT(0, levelDef(LevelId::World71).loopCount);

    auto stage = [](World& w, int col, int row) {
        w.teleportPlayerFeet(static_cast<float>(col) * 16.0f + 2.0f,
                             static_cast<float>(row) * 16.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
    };

    // All three passed -> no loopback at any step; tally resets.
    {
        World w;
        w.debugStartInLevel(LevelId::World74);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        stage(w, 47, 13);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 47.0f * 16.0f + 2.0f, w.player.x);
        TEST_ASSERT_FALSE(hasSfx(w, Sfx::Pipe));
        stage(w, 63, 10);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 63.0f * 16.0f + 2.0f, w.player.x);
        TEST_ASSERT_FALSE(hasSfx(w, Sfx::Pipe));
        stage(w, 79, 6);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 79.0f * 16.0f + 2.0f, w.player.x);
        TEST_ASSERT_FALSE(hasSfx(w, Sfx::Pipe));
        TEST_ASSERT_EQUAL_UINT8(0, w.room);
    }

    // Fail at check 3: no immediate action earlier; ONE loopback to marker A
    // on the 3rd check, camera rewound, hazards/boss rebuilt, Sfx::Pipe.
    {
        World w;
        w.debugStartInLevel(LevelId::World74);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        w.podobooCount = 0;
        w.fireBarCount = 0;
        stage(w, 47, 13);
        stage(w, 63, 10);
        stage(w, 79, 13);   // wrong row: band floor instead of band top
        TEST_ASSERT_FLOAT_WITHIN(0.01f,
            28.0f * 16.0f + 8.0f - static_cast<float>(w.player.width) * 0.5f,
            w.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f,
            w.player.y + static_cast<float>(w.player.height));
        TEST_ASSERT_TRUE(w.player.onGround);
        TEST_ASSERT_TRUE(w.cameraX < 79.0f * 16.0f);
        TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));
        TEST_ASSERT_EQUAL_INT(2, w.podobooCount);
        TEST_ASSERT_EQUAL_INT(1, w.fireBarCount);
        TEST_ASSERT_TRUE(w.boss.active);
        TEST_ASSERT_FALSE(w.bossAwake());
        // Tally reset: the full pass now succeeds with no further loopback.
        stage(w, 47, 13);
        stage(w, 63, 10);
        stage(w, 79, 6);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 79.0f * 16.0f + 2.0f, w.player.x);
    }

    // Fail at check 1 but pass 2 and 3: still deferred to the 3rd check.
    {
        World w;
        w.debugStartInLevel(LevelId::World74);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        stage(w, 47, 6);    // wrong row: band top instead of band floor
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 47.0f * 16.0f + 2.0f, w.player.x);
        stage(w, 63, 10);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 63.0f * 16.0f + 2.0f, w.player.x);
        stage(w, 79, 6);
        TEST_ASSERT_FLOAT_WITHIN(0.01f,
            28.0f * 16.0f + 8.0f - static_cast<float>(w.player.width) * 0.5f,
            w.player.x);
        TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));
    }

    // Pass puzzle 1, fail puzzle 2 at check 5 -> marker B (96,13).
    {
        World w;
        w.debugStartInLevel(LevelId::World74);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        w.podobooCount = 0;
        stage(w, 47, 13);
        stage(w, 63, 10);
        stage(w, 79, 6);
        stage(w, 111, 6);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 111.0f * 16.0f + 2.0f, w.player.x);
        stage(w, 127, 6);   // wrong row: row-6 platform instead of row-10
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 127.0f * 16.0f + 2.0f, w.player.x);
        stage(w, 143, 6);
        TEST_ASSERT_FLOAT_WITHIN(0.01f,
            96.0f * 16.0f + 8.0f - static_cast<float>(w.player.width) * 0.5f,
            w.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
            w.player.y + static_cast<float>(w.player.height));
        TEST_ASSERT_TRUE(w.cameraX < 143.0f * 16.0f);
        TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));
        TEST_ASSERT_EQUAL_INT(2, w.podobooCount);
        // Puzzle 2 re-run passes after the reset.
        stage(w, 111, 6);
        stage(w, 127, 10);
        stage(w, 143, 6);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 143.0f * 16.0f + 2.0f, w.player.x);
    }

    // Fail puzzle 2 at check 6 -> marker B.
    {
        World w;
        w.debugStartInLevel(LevelId::World74);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        stage(w, 47, 13);
        stage(w, 63, 10);
        stage(w, 79, 6);
        stage(w, 111, 6);
        stage(w, 127, 10);
        stage(w, 143, 10);  // wrong row: row-10 floor instead of row-6 walkway
        TEST_ASSERT_FLOAT_WITHIN(0.01f,
            96.0f * 16.0f + 8.0f - static_cast<float>(w.player.width) * 0.5f,
            w.player.x);
        TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));
    }

    // startLevel / room reload resets the tally: an earlier miss does not
    // leak into the fresh run.
    {
        World w;
        w.debugStartInLevel(LevelId::World74);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        stage(w, 47, 6);    // miss (deferred)
        stage(w, 63, 10);
        w.debugStartInLevel(LevelId::World74);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        stage(w, 47, 13);
        stage(w, 63, 10);
        stage(w, 79, 6);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 79.0f * 16.0f + 2.0f, w.player.x);
        TEST_ASSERT_FALSE(hasSfx(w, Sfx::Pipe));
    }
}

void test_world7_flying_green_paratroopa_behaviour(void) {
    // SMB1 $10 GreenParatroopaFly: horizontal flight with XMove counters and
    // wavy +/-1 px vertical sway, no gravity and no floor dependency. Spawn
    // it over the gap at col 156 (no floor under cols 156..158).
    World w;
    w.debugStartInLevel(LevelId::World73);
    w.enemyCount = 0;
    Enemy& e = w.enemies[w.enemyCount++];
    e = Enemy{};
    e.type = EnemyType::ParatroopaGreenFly;
    e.state = EnemyState::Inactive;
    e.spawnX = 156;
    e.spawnFeetRow = 10;
    e.spawnRoom = 0;
    e.spawned = false;
    e.dir = -1;
    e.w = 14;
    e.h = 24;
    e.x = 156.0f * 16.0f + 1.0f;
    e.y = 10.0f * 16.0f - 24.0f;
    e.baseY = e.y;
    w.player.starTicks = 30000;
    w.teleportPlayerFeet(150.0f * 16.0f + 2.0f, 12.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});   // camera catches up
    w.debugStep(InputState{});   // enemy spawns
    TEST_ASSERT_TRUE(e.spawned);
    TEST_ASSERT_TRUE(e.state == EnemyState::Walk);
    TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(e.dir));
    const float baseY = e.baseY;
    const float startX = e.x;

    bool sawLeft = false, sawRight = false;
    float minY = baseY, maxY = baseY;
    float leftMin = startX;
    for (int i = 0; i < 400; ++i) {
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(e.state == EnemyState::Walk);   // never falls/dies
        if (e.dir < 0) sawLeft = true;
        if (e.dir > 0) sawRight = true;
        if (e.y < minY) minY = e.y;
        if (e.y > maxY) maxY = e.y;
        if (e.x < leftMin) leftMin = e.x;
    }
    TEST_ASSERT_TRUE(sawLeft);
    TEST_ASSERT_TRUE(sawRight);                // horizontal-counter reversal
    TEST_ASSERT_TRUE(leftMin < startX - 10.0f);
    TEST_ASSERT_TRUE(e.x > leftMin + 10.0f);   // flew back right
    TEST_ASSERT_TRUE(maxY - minY > 2.0f);      // wavy vertical sway
    TEST_ASSERT_TRUE(minY >= baseY - 17.0f);
    TEST_ASSERT_TRUE(maxY <= baseY + 17.0f);

    // Stomp removes the wings like a green Paratroopa: becomes a Koopa,
    // awards 400 and bounces the hero.
    World s;
    s.debugStartInLevel(LevelId::World73);
    s.enemyCount = 0;
    Enemy& p = s.enemies[s.enemyCount++];
    p = Enemy{};
    p.type = EnemyType::ParatroopaGreenFly;
    p.state = EnemyState::Walk;
    p.spawned = true;
    p.w = 14;
    p.h = 24;
    p.x = 100.0f;
    p.y = 13.0f * 16.0f - 24.0f;
    p.dir = -1;
    s.player.x = p.x;
    s.player.y = p.y - static_cast<float>(s.player.height) + 12.0f;
    s.player.vy = 1.0f;
    s.player.onGround = false;
    s.debugStep(InputState{});
    TEST_ASSERT_TRUE(p.type == EnemyType::Koopa);
    TEST_ASSERT_TRUE(p.state == EnemyState::Walk);
    TEST_ASSERT_EQUAL_UINT32(400, s.score);
    TEST_ASSERT_TRUE(s.player.vy < 0.0f);

    // Fireball kills it for 400; Starman contact and a moving shell kill it;
    // side contact hurts the hero.
    World f;
    f.debugStartInLevel(LevelId::World73);
    f.enemyCount = 0;
    Enemy& fe = f.enemies[f.enemyCount++];
    fe = Enemy{};
    fe.type = EnemyType::ParatroopaGreenFly;
    fe.state = EnemyState::Walk;
    fe.spawned = true;
    fe.w = 14;
    fe.h = 24;
    fe.x = 100.0f;
    fe.y = 8.0f * 16.0f - 24.0f;
    fe.dir = -1;
    f.fireballs[0].active = true;
    f.fireballs[0].w = 8;
    f.fireballs[0].h = 8;
    f.fireballs[0].x = fe.x + 3.0f;
    f.fireballs[0].y = fe.y + static_cast<float>(fe.h) - 20.0f;
    f.fireballs[0].vx = 0.0f;
    f.fireballs[0].vy = 0.0f;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(fe.state == EnemyState::Dead);
    TEST_ASSERT_EQUAL_UINT32(400, f.score);
    TEST_ASSERT_FALSE(f.fireballs[0].active);

    World st;
    st.debugStartInLevel(LevelId::World73);
    st.enemyCount = 0;
    Enemy& se = st.enemies[st.enemyCount++];
    se = Enemy{};
    se.type = EnemyType::ParatroopaGreenFly;
    se.state = EnemyState::Walk;
    se.spawned = true;
    se.w = 14;
    se.h = 24;
    se.x = 120.0f;
    se.y = 8.0f * 16.0f - 24.0f;
    se.dir = -1;
    st.player.starTicks = 60;
    st.player.x = se.x;
    st.player.y = se.y + static_cast<float>(se.h) -
                  static_cast<float>(st.player.height);
    st.debugStep(InputState{});
    TEST_ASSERT_TRUE(se.state == EnemyState::Dead);
    TEST_ASSERT_EQUAL_UINT32(400, st.score);

    World sh;
    sh.debugStartInLevel(LevelId::World73);
    sh.enemyCount = 0;
    Enemy& shell = sh.enemies[sh.enemyCount++];
    shell = Enemy{};
    shell.type = EnemyType::Koopa;
    shell.state = EnemyState::ShellMoving;
    shell.spawned = true;
    shell.w = 14;
    shell.h = 14;
    shell.x = 60.0f;
    shell.y = 13.0f * 16.0f - 14.0f;
    shell.dir = 1;
    Enemy& victim = sh.enemies[sh.enemyCount++];
    victim = Enemy{};
    victim.type = EnemyType::ParatroopaGreenFly;
    victim.state = EnemyState::Walk;
    victim.spawned = true;
    victim.w = 14;
    victim.h = 24;
    victim.x = 70.0f;
    victim.y = 13.0f * 16.0f - 24.0f;
    victim.dir = -1;
    sh.player.starTicks = 30000;
    for (int t = 0; t < 20 && victim.state != EnemyState::Dead; ++t) {
        sh.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(victim.state == EnemyState::Dead);

    World h;
    h.debugStartInLevel(LevelId::World73);
    h.enemyCount = 0;
    Enemy& he = h.enemies[h.enemyCount++];
    he = Enemy{};
    he.type = EnemyType::ParatroopaGreenFly;
    he.state = EnemyState::Walk;
    he.spawned = true;
    he.w = 14;
    he.h = 24;
    he.x = 80.0f;
    he.y = 8.0f * 16.0f - 24.0f;
    he.dir = -1;
    h.player.x = he.x + 2.0f;
    h.player.y = he.y + 8.0f;   // side hit, not a stomp from above
    h.player.onGround = false;
    h.debugStep(InputState{});
    TEST_ASSERT_TRUE(h.phase == Phase::Dying);
    TEST_ASSERT_TRUE(he.state == EnemyState::Walk);
}

void test_world7_progression_flags_and_cards(void) {
    // 7-1 flagpole -> WORLD 7-2 card, keeping power.
    World w1;
    w1.debugStartInLevel(LevelId::World71);
    w1.enemyCount = 0;
    w1.player.starTicks = 30000;
    w1.player.big = true;
    w1.player.height = kPlayerBigHeight;
    w1.player.x = 179.0f * 16.0f + 8.0f - static_cast<float>(w1.player.width);
    w1.player.y = 150.0f;
    w1.player.onGround = false;
    w1.debugStep(InputState{});
    TEST_ASSERT_TRUE(w1.phase == Phase::FlagSlide);
    int guard = 0;
    while (w1.phase != Phase::LevelComplete && guard++ < 2000) {
        w1.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w1.phase == Phase::LevelComplete);
    InputState start;
    start.start = true;
    w1.debugStep(start);
    TEST_ASSERT_TRUE(w1.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w1.cardLevel() == LevelId::World72);
    stepN(w1, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w1.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w1.level == LevelId::World72);
    TEST_ASSERT_TRUE(w1.player.big);

    // 7-2 ending flagpole -> WORLD 7-3 card, keeping power.
    World w2;
    w2.debugStartInRoom(LevelId::World72, 2);
    w2.enemyCount = 0;
    w2.player.starTicks = 30000;
    w2.player.big = true;
    w2.player.height = kPlayerBigHeight;
    w2.player.x = 22.0f * 16.0f + 8.0f - static_cast<float>(w2.player.width);
    w2.player.y = 150.0f;
    w2.player.onGround = false;
    w2.debugStep(InputState{});
    TEST_ASSERT_TRUE(w2.phase == Phase::FlagSlide);
    guard = 0;
    while (w2.phase != Phase::LevelComplete && guard++ < 2000) {
        w2.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w2.phase == Phase::LevelComplete);
    w2.debugStep(start);
    TEST_ASSERT_TRUE(w2.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w2.cardLevel() == LevelId::World73);
    stepN(w2, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w2.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w2.level == LevelId::World73);
    TEST_ASSERT_TRUE(w2.player.big);

    // 7-3 flagpole -> WORLD 7-4 card, keeping power.
    World w3;
    w3.debugStartInLevel(LevelId::World73);
    w3.enemyCount = 0;
    w3.player.starTicks = 30000;
    w3.player.big = true;
    w3.player.height = kPlayerBigHeight;
    w3.player.x = 225.0f * 16.0f + 8.0f - static_cast<float>(w3.player.width);
    w3.player.y = 150.0f;
    w3.player.onGround = false;
    w3.debugStep(InputState{});
    TEST_ASSERT_TRUE(w3.phase == Phase::FlagSlide);
    guard = 0;
    while (w3.phase != Phase::LevelComplete && guard++ < 2000) {
        w3.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w3.phase == Phase::LevelComplete);
    w3.debugStep(start);
    TEST_ASSERT_TRUE(w3.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w3.cardLevel() == LevelId::World74);
    stepN(w3, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w3.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w3.level == LevelId::World74);
    TEST_ASSERT_TRUE(w3.player.big);
}

void test_world7_world_select_and_retainer_title_reset(void) {
    // Unlock the session world select via the world-8 ending, select 7 and
    // confirm Start launches 7-1.
    World w;
    w.newGame();
    w.enemyCount = 0;
    w.debugStartBossRoom(8, 30, 11, 33, 10, 26, 11, 8);
    w.triggerAxeForTest();
    for (int i = 0; i < 400 && w.phase == Phase::CastleVictory; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::CastleMessage);
    stepN(w, World::kCastleMessageTicks * 5);
    TEST_ASSERT_EQUAL_UINT8(4, w.castleMessageStage());
    InputState bIn;
    bIn.run = true;
    w.debugStep(bIn);
    TEST_ASSERT_TRUE(w.phase == Phase::Title);
    TEST_ASSERT_TRUE(w.hardModeUnlocked());
    w.debugStep(InputState{});            // release B
    for (int i = 0; i < 6; ++i) {         // world select 1 -> 7
        w.debugStep(bIn);
        w.debugStep(InputState{});
    }
    TEST_ASSERT_EQUAL_UINT8(7, w.worldSelect());
    InputState startIn;
    startIn.start = true;
    w.debugStep(startIn);
    TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(w.cardLevel() == LevelId::World71);
    TEST_ASSERT_TRUE(w.hardMode());
    stepN(w, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World71);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("7-1", w.def().label);

    // 7-4: touch the axe from the pillar top (feet row 9), bridge collapse,
    // retainer message, then the title with the run reset keeping the
    // session unlock and world select; castleEnding() stays false.
    World r;
    r.newGame();
    r.enemyCount = 0;
    r.debugStartBossRoom(8, 30, 11, 33, 10, 26, 11, 8);
    r.triggerAxeForTest();
    for (int i = 0; i < 400 && r.phase == Phase::CastleVictory; ++i) {
        r.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(r.phase == Phase::CastleMessage);
    stepN(r, World::kCastleMessageTicks * 5);
    r.debugStep(bIn);
    TEST_ASSERT_TRUE(r.phase == Phase::Title);
    r.debugStep(InputState{});
    for (int i = 0; i < 6; ++i) {
        r.debugStep(bIn);
        r.debugStep(InputState{});
    }
    TEST_ASSERT_EQUAL_UINT8(7, r.worldSelect());

    r.debugStartInLevel(LevelId::World74);
    TEST_ASSERT_TRUE(r.hardModeUnlocked());
    TEST_ASSERT_EQUAL_UINT8(7, r.worldSelect());
    r.fireBarCount = 0;
    r.podobooCount = 0;
    r.lavaCount = 0;
    r.player.starTicks = 30000;
    r.player.big = true;
    r.player.height = kPlayerBigHeight;
    TEST_ASSERT_TRUE(r.level == LevelId::World74);
    TEST_ASSERT_TRUE(r.boss.active);
    TEST_ASSERT_FALSE(r.boss.real);
    TEST_ASSERT_EQUAL_UINT8(7, r.boss.fakeKind);
    TEST_ASSERT_FALSE(r.bossAwake());
    // Pass the 6 loop checks before staging the axe so the maze tally is
    // cleared and does not loop the hero back from col 205.
    {
        const int cols[6] = {47, 63, 79, 111, 127, 143};
        const int rows[6] = {13, 10, 6, 6, 10, 6};
        for (int i = 0; i < 6; ++i) {
            r.teleportPlayerFeet(static_cast<float>(cols[i]) * 16.0f + 2.0f,
                                 static_cast<float>(rows[i]) * 16.0f);
            r.player.onGround = true;
            r.debugStep(InputState{});
        }
    }
    r.teleportPlayerFeet(205.0f * 16.0f + 2.0f, 9.0f * 16.0f);
    r.player.onGround = true;
    r.debugStep(InputState{});
    TEST_ASSERT_TRUE(r.axe.collected);
    TEST_ASSERT_TRUE(r.phase == Phase::CastleVictory);
    stepN(r, World::kBridgeCollapseTicks);
    TEST_ASSERT_EQUAL_UINT8(1, r.bridge.removed);
    TEST_ASSERT_FALSE(r.isBridgeSolid(204, 10));
    TEST_ASSERT_TRUE(r.isBridgeSolid(203, 10));
    int guard = 0;
    while (r.phase == Phase::CastleVictory && guard++ < 600) {
        r.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(r.phase == Phase::CastleMessage);
    TEST_ASSERT_FALSE(r.castleEnding());
    TEST_ASSERT_EQUAL_UINT8(13, r.bridge.removed);
    TEST_ASSERT_FALSE(r.boss.active);
    TEST_ASSERT_EQUAL_UINT8(0, r.castleMessageStage());
    TEST_ASSERT_EQUAL_UINT8(3, World::castleMessageCount(false));
    TEST_ASSERT_EQUAL_STRING("THANK YOU MARIO!", World::castleMessageLine(false, 0));
    TEST_ASSERT_EQUAL_STRING("BUT OUR PRINCESS IS IN", World::castleMessageLine(false, 1));
    TEST_ASSERT_EQUAL_STRING("ANOTHER CASTLE!", World::castleMessageLine(false, 2));
    // 7-4's retainer message moves on to the WORLD 8-1 card keeping power
    // (no title reset; the session unlock/world select stay).
    stepN(r, World::kCastleMessageTicks * 3);
    TEST_ASSERT_TRUE(r.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(r.cardLevel() == LevelId::World81);
    stepN(r, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(r.phase == Phase::Playing);
    TEST_ASSERT_TRUE(r.level == LevelId::World81);
    TEST_ASSERT_EQUAL_UINT8(0, r.room);
    TEST_ASSERT_EQUAL_STRING("8-1", r.def().label);
    TEST_ASSERT_TRUE(r.player.big);
    TEST_ASSERT_FALSE(r.castleEnding());
    TEST_ASSERT_TRUE(r.hardModeUnlocked());
    TEST_ASSERT_EQUAL_UINT8(7, r.worldSelect());
}

void test_world8_secondary_hard_cannon_and_hammer_timers(void) {
    // D6: SMB1 SecondaryHardMode drives the Turtle Cannon cadence and the
    // Hammer Bro walk/throw/air timers. World 7-1 forces SecondaryHardMode on
    // while running in Normal Mode (the title Hard Mode flag is off).
    World w;
    w.debugStartInLevel(LevelId::World71);
    w.enemyCount = 0;
    w.cannonCount = 0;
    TEST_ASSERT_FALSE(w.hardMode());
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    w.teleportPlayerFeet(2.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    addCannonAt(w, 14, 12, 1);
    w.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(World::kCannonFireTicksHard, w.cannons[0].timer);

    // Hammer Bro: $50 interval ticks for the walk timer, $1C for the throw
    // timer and $37 for the upper-screen air lock.
    World h;
    h.debugStartInLevel(LevelId::World71);
    h.enemyCount = 0;
    h.cannonCount = 0;
    h.player.starTicks = 30000;
    h.teleportPlayerFeet(34.0f, 13.0f * 16.0f);
    h.player.onGround = true;
    Enemy& e = addHammerBroSpawn(h, 12);
    h.debugStep(InputState{});
    TEST_ASSERT_TRUE(e.spawned);
    TEST_ASSERT_EQUAL_UINT16(World::kHammerBroWalkTicksHard - 1,
                             e.hammerWalkTimer);
    h.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(World::kHammerBroThrowTicksHard,
                            e.hammerThrowTimer);

    World hj;
    hj.debugStartInLevel(LevelId::World71);
    hj.enemyCount = 0;
    hj.cannonCount = 0;
    hj.player.starTicks = 30000;
    hj.teleportPlayerFeet(34.0f, 13.0f * 16.0f);
    hj.player.onGround = true;
    Enemy& j = addHammerBroSpawn(hj, 12, 8);
    hj.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(World::kHammerBroJumpAirTicksHard,
                            j.hammerAirTimer);

    // Regression: 1-1 (SecondaryHardMode off) in Normal Mode keeps the normal
    // cadence and Hammer Bro timers.
    World n;
    n.newGame();
    n.enemyCount = 0;
    addCannonAt(n, 14, 12, 1);
    n.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(World::kCannonFireTicks, n.cannons[0].timer);

    World nh;
    nh.newGame();
    nh.enemyCount = 0;
    nh.teleportPlayerFeet(34.0f, 13.0f * 16.0f);
    nh.player.onGround = true;
    Enemy& ne = addHammerBroSpawn(nh, 12);
    nh.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT16(World::kHammerBroWalkTicks - 1,
                             ne.hammerWalkTimer);
    nh.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(World::kHammerBroThrowTicks, ne.hammerThrowTimer);

    // Regression: Primary Hard Mode still implies SecondaryHardMode and still
    // drives the Goomba -> Buzzy Beetle conversion (hardMode_, not the level
    // flag): 1-1 Hard Mode converts its Goombas.
    World hm;
    hm.debugSetHardMode(true);
    hm.newGame();
    int goombas = 0, buzzies = 0;
    for (int i = 0; i < hm.enemyCount; ++i) {
        if (hm.enemies[i].type == EnemyType::Goomba) ++goombas;
        if (hm.enemies[i].type == EnemyType::Buzzy) ++buzzies;
    }
    TEST_ASSERT_EQUAL_INT(0, goombas);
    TEST_ASSERT_TRUE(buzzies > 0);
}

void test_world8_progression_ids_and_capacities(void) {
    TEST_ASSERT_EQUAL_INT(28, static_cast<int>(LevelId::World81));
    TEST_ASSERT_EQUAL_INT(29, static_cast<int>(LevelId::World82));
    TEST_ASSERT_EQUAL_INT(30, static_cast<int>(LevelId::World83));
    TEST_ASSERT_EQUAL_INT(31, static_cast<int>(LevelId::World84));
    TEST_ASSERT_EQUAL_INT(32, static_cast<int>(LevelId::Count));

    const LevelId w8[4] = {LevelId::World81, LevelId::World82,
                           LevelId::World83, LevelId::World84};
    const char* labels[4] = {"8-1", "8-2", "8-3", "8-4"};
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_EQUAL_STRING(labels[i], levelDef(w8[i]).label);
        TEST_ASSERT_EQUAL_INT(8, levelDef(w8[i]).world);
        TEST_ASSERT_TRUE(levelDef(w8[i]).secondaryHardMode);
    }

    TEST_ASSERT_TRUE(nextLevel(LevelId::World73) == LevelId::World74);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World74) == LevelId::World81);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World81) == LevelId::World82);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World82) == LevelId::World83);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World83) == LevelId::World84);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World84) == LevelId::World11);

    TEST_ASSERT_EQUAL_INT(2, levelDef(LevelId::World81).roomCount);
    TEST_ASSERT_EQUAL_INT(2, levelDef(LevelId::World82).roomCount);
    TEST_ASSERT_EQUAL_INT(1, levelDef(LevelId::World83).roomCount);
    TEST_ASSERT_EQUAL_INT(2, levelDef(LevelId::World84).roomCount);

    // D9/S6 capacities: 64 enemies cover 8-1's 62-entry room 0; every World 8
    // table fits its runtime array.
    TEST_ASSERT_EQUAL_INT(64, World::kMaxEnemies);
    TEST_ASSERT_TRUE(World::kMaxEnemies >= 62);
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_TRUE(levelDef(w8[i]).enemyCount <= World::kMaxEnemies);
        TEST_ASSERT_TRUE(levelDef(w8[i]).coinCount <= World::kMaxCoins);
        TEST_ASSERT_TRUE(levelDef(w8[i]).blockCount <= World::kMaxBlocks);
        TEST_ASSERT_TRUE(levelDef(w8[i]).loopCount <= World::kMaxLoops);
        TEST_ASSERT_TRUE(levelDef(w8[i]).platformCount <= World::kMaxPlatforms);
        TEST_ASSERT_TRUE(levelDef(w8[i]).warpCount <= 8);
    }
    TEST_ASSERT_EQUAL_INT(62, levelDef(LevelId::World81).enemyCount);
    TEST_ASSERT_EQUAL_INT(3, levelDef(LevelId::World84).loopCount);
}

void test_world8_progression_cards_world_select_and_ending(void) {
    // 7-4's retainer message advances to the WORLD 8-1 card keeping power.
    World r;
    r.debugStartInLevel(LevelId::World74);
    r.enemyCount = 0;
    r.player.starTicks = 30000;
    r.player.big = true;
    r.player.height = kPlayerBigHeight;
    r.player.x = 205.0f * 16.0f + 2.0f;
    r.player.y = 9.0f * 16.0f - static_cast<float>(r.player.height);
    r.player.onGround = true;
    // Clear the maze tally before staging the axe.
    {
        const int cols[6] = {47, 63, 79, 111, 127, 143};
        const int rows[6] = {13, 10, 6, 6, 10, 6};
        for (int i = 0; i < 6; ++i) {
            r.teleportPlayerFeet(static_cast<float>(cols[i]) * 16.0f + 2.0f,
                                 static_cast<float>(rows[i]) * 16.0f);
            r.player.onGround = true;
            r.debugStep(InputState{});
        }
    }
    r.teleportPlayerFeet(205.0f * 16.0f + 2.0f, 9.0f * 16.0f);
    r.player.onGround = true;
    r.debugStep(InputState{});
    TEST_ASSERT_TRUE(r.axe.collected);
    TEST_ASSERT_TRUE(r.phase == Phase::CastleVictory);
    int guard = 0;
    while (r.phase == Phase::CastleVictory && guard++ < 600) {
        r.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(r.phase == Phase::CastleMessage);
    TEST_ASSERT_FALSE(r.castleEnding());
    stepN(r, World::kCastleMessageTicks * 3);
    TEST_ASSERT_TRUE(r.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(r.cardLevel() == LevelId::World81);
    stepN(r, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(r.phase == Phase::Playing);
    TEST_ASSERT_TRUE(r.level == LevelId::World81);
    TEST_ASSERT_TRUE(r.player.big);

    // 8-1 flagpole -> WORLD 8-2 card keeping power; 8-2 -> 8-3; 8-3 -> 8-4.
    struct FlagCase { LevelId from; int poleX; LevelId to; };
    const FlagCase cases[3] = {
        {LevelId::World81, 376, LevelId::World82},
        {LevelId::World82, 216, LevelId::World83},
        {LevelId::World83, 214, LevelId::World84},
    };
    for (const auto& fc : cases) {
        World w;
        w.debugStartInLevel(fc.from);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        w.player.big = true;
        w.player.height = kPlayerBigHeight;
        w.player.x = static_cast<float>(fc.poleX) * 16.0f + 8.0f -
                     static_cast<float>(w.player.width);
        w.player.y = 150.0f;
        w.player.onGround = false;
        // 8-1/8-2 bonus warps are ignored here (room 0); the flagpole clear
        // tick starts FlagSlide.
        w.debugStep(InputState{});
        TEST_ASSERT_TRUE(w.phase == Phase::FlagSlide);
        guard = 0;
        while (w.phase != Phase::LevelComplete && guard++ < 2000) {
            w.debugStep(InputState{});
        }
        TEST_ASSERT_TRUE(w.phase == Phase::LevelComplete);
        InputState start;
        start.start = true;
        w.debugStep(start);
        TEST_ASSERT_TRUE(w.phase == Phase::WorldCard);
        TEST_ASSERT_TRUE(w.cardLevel() == fc.to);
        stepN(w, World::kWorldCardTicks);
        TEST_ASSERT_TRUE(w.phase == Phase::Playing);
        TEST_ASSERT_TRUE(w.level == fc.to);
        TEST_ASSERT_TRUE(w.player.big);
    }

    // 8-4: real Bowser + axe -> 5-line Princess ending -> B unlocks Hard Mode
    // and returns to the Title (no world card, no advanceLevel). Travel the
    // forward warp pipes so each page-boundary loop stays behind the hero.
    World e;
    e.debugStartInLevel(LevelId::World84);
    e.enemyCount = 0;
    e.player.starTicks = 30000;
    TEST_ASSERT_TRUE(e.boss.active);
    TEST_ASSERT_TRUE(e.boss.real);
    TEST_ASSERT_EQUAL_UINT8(8, e.boss.world);
    TEST_ASSERT_EQUAL_UINT8(0, e.boss.fakeKind);
    // Pipe 81 -> exit C (col 116): loop 1 (96) is now behind and disarmed.
    holdDownOnPipe(e, 81, 8);
    TEST_ASSERT_EQUAL_UINT8(0, e.room);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 116.0f * 16.0f,
                             e.player.x + static_cast<float>(e.player.width) * 0.5f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             e.player.y + static_cast<float>(e.player.height));
    e.enemyCount = 0;
    e.player.starTicks = 30000;
    e.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 116.0f * 16.0f,
                             e.player.x + static_cast<float>(e.player.width) * 0.5f);
    // Pipe 152 -> exit E (col 196): loops 1 and 2 are behind; loop 3 stays armed.
    holdDownOnPipe(e, 152, 6);
    TEST_ASSERT_EQUAL_UINT8(0, e.room);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 196.0f * 16.0f,
                             e.player.x + static_cast<float>(e.player.width) * 0.5f);
    e.enemyCount = 0;
    e.player.starTicks = 30000;
    e.debugStep(InputState{});
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 196.0f * 16.0f,
                             e.player.x + static_cast<float>(e.player.width) * 0.5f);
    // Pipe 228 -> water room 1 at local pipe B; then the side exit -> H (260).
    holdDownOnPipe(e, 228, 8);
    TEST_ASSERT_EQUAL_UINT8(1, e.room);
    TEST_ASSERT_TRUE(e.roomTheme() == RoomTheme::Underwater);
    TEST_ASSERT_TRUE(e.underwater());
    e.player.starTicks = 30000;
    exitWaterToMain(e);
    TEST_ASSERT_EQUAL_UINT8(0, e.room);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 260.0f * 16.0f,
                             e.player.x + static_cast<float>(e.player.width) * 0.5f);
    e.enemyCount = 0;
    e.player.starTicks = 30000;
    e.debugStep(InputState{});   // all 3 loop triggers are behind: no loopback
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 260.0f * 16.0f,
                             e.player.x + static_cast<float>(e.player.width) * 0.5f);

    // Teleport onto the axe pillar top (301,9): the axe cell (301,8) overlaps.
    e.teleportPlayerFeet(301.0f * 16.0f + 2.0f, 9.0f * 16.0f);
    e.player.onGround = true;
    e.debugStep(InputState{});
    TEST_ASSERT_TRUE(e.axe.collected);
    TEST_ASSERT_TRUE(e.phase == Phase::CastleVictory);
    guard = 0;
    while (e.phase == Phase::CastleVictory && guard++ < 800) {
        e.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(e.phase == Phase::CastleMessage);
    TEST_ASSERT_TRUE(e.castleEnding());
    TEST_ASSERT_EQUAL_UINT8(5, World::castleMessageCount(true));
    TEST_ASSERT_EQUAL_STRING("THANK YOU MARIO!", World::castleMessageLine(true, 0));
    TEST_ASSERT_EQUAL_STRING("YOUR QUEST IS OVER.", World::castleMessageLine(true, 1));
    TEST_ASSERT_EQUAL_STRING("WE PRESENT YOU A NEW QUEST.", World::castleMessageLine(true, 2));
    TEST_ASSERT_EQUAL_STRING("PUSH BUTTON B", World::castleMessageLine(true, 3));
    TEST_ASSERT_EQUAL_STRING("TO SELECT A WORLD", World::castleMessageLine(true, 4));
    TEST_ASSERT_EQUAL_UINT8(13, e.bridge.removed);
    TEST_ASSERT_FALSE(e.boss.active);
    TEST_ASSERT_TRUE(e.musicCue == MusicCue::Clear);
    stepN(e, World::kCastleMessageTicks * 4);
    TEST_ASSERT_EQUAL_UINT8(4, e.castleMessageStage());
    TEST_ASSERT_FALSE(e.hardModeUnlocked());
    // The 5-line ending stays on the last line; B returns to the title (no
    // world card) and unlocks the world select.
    stepN(e, World::kCastleMessageTicks * 3);
    TEST_ASSERT_TRUE(e.phase == Phase::CastleMessage);
    InputState bIn;
    bIn.run = true;
    e.debugStep(bIn);
    TEST_ASSERT_TRUE(e.phase == Phase::Title);
    TEST_ASSERT_TRUE(e.hardModeUnlocked());
    TEST_ASSERT_FALSE(e.hardMode());
    TEST_ASSERT_EQUAL_UINT8(1, e.worldSelect());

    // Title world select cycles 1..8; Start on 8 launches World81 (Hard Mode).
    e.debugStep(InputState{});
    for (int i = 2; i <= 8; ++i) {
        e.debugStep(bIn);
        e.debugStep(InputState{});
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(i), e.worldSelect());
    }
    InputState startIn;
    startIn.start = true;
    e.debugStep(startIn);
    TEST_ASSERT_TRUE(e.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(e.cardLevel() == LevelId::World81);
    TEST_ASSERT_TRUE(e.hardMode());
    stepN(e, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(e.phase == Phase::Playing);
    TEST_ASSERT_TRUE(e.level == LevelId::World81);
    TEST_ASSERT_EQUAL_STRING("8-1", e.def().label);
}

// ---------------------------------------------------------------------------
// World 8 tests: 8-1, 8-2, 8-3, 8-4 (S1-S6, D1-D11)
// ---------------------------------------------------------------------------

void test_world81_layout_blocks_and_coins(void) {
    World w;
    w.debugStartInLevel(LevelId::World81);
    TEST_ASSERT_TRUE(w.level == LevelId::World81);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("8-1", w.def().label);
    TEST_ASSERT_EQUAL_INT(8, w.def().world);
    TEST_ASSERT_EQUAL_INT(2, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(389, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(-1, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(376, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(380, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(2, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().lakituStopX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bossRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flameSpawnX);

    // 38 table blocks + hidden 1-Up (17 main + 1 hidden in room 0; 21 bonus).
    TEST_ASSERT_EQUAL_INT(38, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(1, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(18, w.blockCount);
    int tBrick = 0, tTen = 0, tStar = 0, tHidden = 0;
    for (int i = 0; i < w.def().blockCount; ++i) {
        const auto& b = w.def().blocks[i];
        switch (b.kind) {
            case superpixelroot::level_data::kBlockBrick: ++tBrick; break;
            case superpixelroot::level_data::kBlockTenCoins: ++tTen; break;
            case superpixelroot::level_data::kBlockStarBrick: ++tStar; break;
            case superpixelroot::level_data::kBlockHiddenCoin: ++tHidden; break;
            default: TEST_FAIL_MESSAGE("8-1 unexpected table block kind");
        }
    }
    TEST_ASSERT_EQUAL_INT(34, tBrick);
    TEST_ASSERT_EQUAL_INT(2, tTen);
    TEST_ASSERT_EQUAL_INT(1, tStar);
    TEST_ASSERT_EQUAL_INT(1, tHidden);

    int brick = 0, ten = 0, star = 0, hiddenCoin = 0, hiddenUp = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        switch (w.blocks[i].kind) {
            case BlockKind::Brick: ++brick; break;
            case BlockKind::TenCoinBrick: ++ten; break;
            case BlockKind::StarBrick: ++star; break;
            case BlockKind::HiddenCoin: ++hiddenCoin; break;
            case BlockKind::HiddenOneUp: ++hiddenUp; break;
            default: TEST_FAIL_MESSAGE("8-1 unexpected room-0 block kind");
        }
    }
    TEST_ASSERT_EQUAL_INT(14, brick);
    TEST_ASSERT_EQUAL_INT(1, ten);
    TEST_ASSERT_EQUAL_INT(1, star);
    TEST_ASSERT_EQUAL_INT(1, hiddenCoin);
    TEST_ASSERT_EQUAL_INT(1, hiddenUp);
    for (int x = 154; x <= 157; ++x) {
        TEST_ASSERT_TRUE(w.blocks[w.findBlock(x, 5)].kind == BlockKind::Brick);
    }
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(158, 5)].kind == BlockKind::TenCoinBrick);
    for (int x = 159; x <= 161; ++x) {
        TEST_ASSERT_TRUE(w.blocks[w.findBlock(x, 5)].kind == BlockKind::Brick);
    }
    for (int x = 184; x <= 185; ++x) {
        TEST_ASSERT_TRUE(w.blocks[w.findBlock(x, 8)].kind == BlockKind::Brick);
    }
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(186, 8)].kind == BlockKind::StarBrick);
    for (int x = 187; x <= 191; ++x) {
        TEST_ASSERT_TRUE(w.blocks[w.findBlock(x, 8)].kind == BlockKind::Brick);
    }
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(158, 9)].kind == BlockKind::HiddenCoin);
    const int hi = w.findBlock(80, 8);
    TEST_ASSERT_TRUE(hi >= 0);
    TEST_ASSERT_TRUE(w.blocks[hi].kind == BlockKind::HiddenOneUp);

    // 32 coins (15 room 0 + 17 room 1).
    TEST_ASSERT_EQUAL_INT(32, w.coinCount);
    int c0 = 0, c1 = 0;
    bool sawWideCoin = false;
    for (int i = 0; i < w.coinCount; ++i) {
        if (w.coins[i].room == 0) {
            ++c0;
            if (w.coins[i].tx == 322 && w.coins[i].ty == 8) sawWideCoin = true;
        } else if (w.coins[i].room == 1) {
            ++c1;
        }
    }
    TEST_ASSERT_EQUAL_INT(15, c0);
    TEST_ASSERT_EQUAL_INT(17, c1);
    TEST_ASSERT_TRUE(sawWideCoin);
    auto hasCoin = [&](int room, int x, int y) {
        for (int i = 0; i < w.coinCount; ++i) {
            if (w.coins[i].room == room && w.coins[i].tx == x &&
                w.coins[i].ty == y) return true;
        }
        return false;
    };
    TEST_ASSERT_TRUE(hasCoin(0, 109, 4));
    TEST_ASSERT_TRUE(hasCoin(0, 110, 4));
    TEST_ASSERT_TRUE(hasCoin(0, 64, 8));
    TEST_ASSERT_TRUE(hasCoin(0, 322, 8));
    TEST_ASSERT_TRUE(hasCoin(1, 4, 8));
    TEST_ASSERT_TRUE(hasCoin(1, 11, 12));

    // 62 enemies: 26 Goomba, 17 green Koopa, 3 green Paratroopa, 4 Buzzy,
    // 12 Piranha. Wide coordinates > 255 survive the uint16 widening.
    TEST_ASSERT_EQUAL_INT(62, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(62, w.enemyCount);
    int goombas = 0, koopas = 0, paratroopas = 0, buzzies = 0, piranhas = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        TEST_ASSERT_EQUAL_UINT8(0, e.spawnRoom);
        if (e.type == EnemyType::Goomba) ++goombas;
        else if (e.type == EnemyType::Koopa) ++koopas;
        else if (e.type == EnemyType::ParatroopaGreen) ++paratroopas;
        else if (e.type == EnemyType::Buzzy) ++buzzies;
        else if (e.type == EnemyType::PiranhaPlant) ++piranhas;
        else TEST_FAIL_MESSAGE("8-1 unexpected enemy type");
    }
    TEST_ASSERT_EQUAL_INT(26, goombas);
    TEST_ASSERT_EQUAL_INT(17, koopas);
    TEST_ASSERT_EQUAL_INT(3, paratroopas);
    TEST_ASSERT_EQUAL_INT(4, buzzies);
    TEST_ASSERT_EQUAL_INT(12, piranhas);
    auto has = [&](int x, int y, EnemyType t, int group) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == y && e.type == t &&
                e.spawnGroup == group) return true;
        }
        return false;
    };
    TEST_ASSERT_TRUE(has(18, 13, EnemyType::Buzzy, 0));
    TEST_ASSERT_TRUE(has(81, 13, EnemyType::Buzzy, 0));
    TEST_ASSERT_TRUE(has(254, 13, EnemyType::Buzzy, 0));
    TEST_ASSERT_TRUE(has(283, 13, EnemyType::Buzzy, 0));
    TEST_ASSERT_TRUE(has(161, 13, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(has(172, 13, EnemyType::ParatroopaGreen, 0));
    TEST_ASSERT_TRUE(has(177, 13, EnemyType::ParatroopaGreen, 0));
    const int goombaGroups[8] = {26, 33, 72, 111, 151, 235, 260, 267};
    for (int col : goombaGroups) {
        TEST_ASSERT_TRUE(has(col, 13, EnemyType::Goomba, 1));
        TEST_ASSERT_TRUE(has(col, 13, EnemyType::Goomba, 2));
        TEST_ASSERT_TRUE(has(col, 13, EnemyType::Goomba, 3));
    }
    TEST_ASSERT_TRUE(has(275, 13, EnemyType::Goomba, 1));
    TEST_ASSERT_TRUE(has(275, 13, EnemyType::Goomba, 2));
    TEST_ASSERT_TRUE(has(61, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(119, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(305, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(332, 13, EnemyType::Koopa, 0));
    TEST_ASSERT_TRUE(has(342, 13, EnemyType::Koopa, 1));
    TEST_ASSERT_TRUE(has(342, 13, EnemyType::Koopa, 3));
    const int piranhaPipes[12][2] = {
        {35, 9}, {76, 9}, {82, 10}, {94, 9}, {104, 9}, {115, 11},
        {140, 10}, {238, 10}, {242, 9}, {246, 8}, {344, 10}, {355, 11},
    };
    for (const auto& pp : piranhaPipes) {
        TEST_ASSERT_TRUE(has(pp[0], pp[1], EnemyType::PiranhaPlant, 0));
    }

    // No trampoline, platform, cannon, hazard, text or loop.
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.platformCount);
    TEST_ASSERT_EQUAL_INT(0, w.cannonCount);
    TEST_ASSERT_EQUAL_INT(0, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(0, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.coralCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().textCount);

    // Terrain / solidity samples.
    const int ground[4][2] = {{0, 13}, {45, 14}, {58, 13}, {388, 14}};
    for (const auto& c : ground) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int holes[9][2] = {
        {46, 13}, {46, 14}, {221, 13}, {226, 14}, {240, 13},
        {314, 13}, {320, 14}, {359, 13}, {365, 14},
    };
    for (const auto& c : holes) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));
    const int hard[14][2] = {
        {153, 9}, {153, 12}, {163, 12}, {275, 12}, {280, 7},
        {210, 11}, {303, 12}, {307, 12}, {360, 12}, {362, 12},
        {364, 12}, {366, 5}, {367, 5}, {376, 12},
    };
    for (const auto& c : hard) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int aboveHard[12][2] = {
        {153, 8}, {163, 8}, {275, 11}, {280, 6}, {210, 10}, {303, 10},
        {307, 10}, {362, 8}, {364, 6}, {366, 4}, {367, 4}, {376, 11},
    };
    for (const auto& c : aboveHard) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));
    TEST_ASSERT_FALSE(w.isCellSolid(275, 11));
    TEST_ASSERT_FALSE(w.isCellSolid(376, 11));  // flagpole pole is non-solid
    TEST_ASSERT_TRUE(w.isCellSolid(360, 11));   // pillar rows 11..12
    const int bricks[6][2] = {
        {154, 5}, {158, 5}, {161, 5}, {184, 8}, {186, 8}, {191, 8},
    };
    for (const auto& c : bricks) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    TEST_ASSERT_FALSE(w.isCellSolid(154, 4));
    TEST_ASSERT_FALSE(w.isCellSolid(186, 7));
    const int pipes[8][2] = {
        {35, 9}, {36, 12}, {104, 9}, {105, 12},
        {246, 8}, {247, 12}, {355, 11}, {356, 12},
    };
    for (const auto& c : pipes) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int outsidePipes[6][2] = {
        {34, 9}, {37, 9}, {103, 9}, {106, 9}, {343, 10}, {346, 12},
    };
    for (const auto& c : outsidePipes) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));
    const int decor[10][2] = {
        {0, 5}, {2, 2}, {380, 10}, {5, 8}, {376, 2},
        {376, 5}, {27, 2}, {13, 10}, {11, 11}, {14, 12},
    };
    for (const auto& c : decor) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));
    // Hidden blocks are solid in rules (runtime blocks) but blank in the
    // tilemap solid grid.
    TEST_ASSERT_TRUE(w.isCellSolid(80, 8));
    TEST_ASSERT_TRUE(w.isCellSolid(158, 9));
    TEST_ASSERT_EQUAL_UINT8(0, superpixelroot::level_data::level_8_1::kRoomSolid0[8 * 389 + 80]);
    TEST_ASSERT_EQUAL_UINT8(0, superpixelroot::level_data::level_8_1::kRoomSolid0[9 * 389 + 158]);
    TEST_ASSERT_FALSE(w.isCellSolid(64, 8));
    TEST_ASSERT_FALSE(w.isCellSolid(109, 4));
    TEST_ASSERT_FALSE(w.isCellSolid(322, 8));
}

void test_world81_rooms_warps_and_enemies(void) {
    // Bonus room 1: 16x15 Underground, 21 blocks, 17 coins, no enemies.
    World b;
    b.debugStartInRoom(LevelId::World81, 1);
    TEST_ASSERT_EQUAL_UINT8(1, b.room);
    TEST_ASSERT_TRUE(b.roomTheme() == RoomTheme::Underground);
    TEST_ASSERT_TRUE(b.inSubRoom());
    TEST_ASSERT_TRUE(b.musicCue == MusicCue::Underground);
    TEST_ASSERT_EQUAL_INT(16, b.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, b.mapHeight());
    TEST_ASSERT_EQUAL_INT(21, b.blockCount);
    TEST_ASSERT_EQUAL_INT(0, b.enemyCount);
    int bonusBrick = 0, bonusTen = 0, bonusCoins = 0;
    for (int i = 0; i < b.blockCount; ++i) {
        if (b.blocks[i].kind == BlockKind::TenCoinBrick) ++bonusTen;
        else if (b.blocks[i].kind == BlockKind::Brick) ++bonusBrick;
    }
    TEST_ASSERT_EQUAL_INT(20, bonusBrick);
    TEST_ASSERT_EQUAL_INT(1, bonusTen);
    TEST_ASSERT_TRUE(b.blocks[b.findBlock(0, 2)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(b.blocks[b.findBlock(0, 12)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(b.blocks[b.findBlock(3, 9)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(b.blocks[b.findBlock(11, 9)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(b.blocks[b.findBlock(12, 9)].kind == BlockKind::TenCoinBrick);
    for (int i = 0; i < b.coinCount; ++i) {
        if (b.coins[i].room == 1) ++bonusCoins;
    }
    TEST_ASSERT_EQUAL_INT(17, bonusCoins);
    for (int y = 2; y <= 12; ++y) TEST_ASSERT_TRUE(b.isCellSolid(0, y));
    for (int x = 3; x <= 12; ++x) {
        TEST_ASSERT_TRUE(b.isCellSolid(x, 2));   // ceiling rows 2..5
        TEST_ASSERT_TRUE(b.isCellSolid(x, 5));
        TEST_ASSERT_FALSE(b.isCellSolid(x, 6));
    }
    for (int y = 2; y <= 12; ++y) TEST_ASSERT_TRUE(b.isCellSolid(15, y));
    for (int x = 13; x <= 15; ++x) {
        TEST_ASSERT_TRUE(b.isCellSolid(x, 11));
        TEST_ASSERT_TRUE(b.isCellSolid(x, 12));
    }
    for (int x = 0; x < 16; ++x) {
        TEST_ASSERT_TRUE(b.isCellSolid(x, 13));
        TEST_ASSERT_TRUE(b.isCellSolid(x, 14));
    }
    TEST_ASSERT_FALSE(b.isCellSolid(1, 2));
    TEST_ASSERT_FALSE(b.isCellSolid(2, 2));

    // Warps: main pipe (104,9) -> bonus drop col 2; bonus mouth (13,11) ->
    // main emerge pipe 115/116 feet row 11. Main-room state is preserved.
    World w;
    w.debugStartInLevel(LevelId::World81);
    TEST_ASSERT_EQUAL_INT(2, w.def().warpCount);
    const WarpDef& w0 = w.def().warps[0];
    TEST_ASSERT_EQUAL_UINT8(0, w0.fromRoom);
    TEST_ASSERT_TRUE(w0.trigger == WarpTrigger::DownOnPipe);
    TEST_ASSERT_EQUAL_INT(104, w0.x);
    TEST_ASSERT_EQUAL_UINT8(9, w0.topY);
    TEST_ASSERT_EQUAL_UINT8(0, w0.rows);
    TEST_ASSERT_EQUAL_UINT8(1, w0.toRoom);
    TEST_ASSERT_TRUE(w0.arrival == WarpArrival::DropFromTop);
    TEST_ASSERT_EQUAL_INT(2, w0.toX);
    TEST_ASSERT_EQUAL_UINT8(0, w0.toFeetY);
    const WarpDef& w1 = w.def().warps[1];
    TEST_ASSERT_EQUAL_UINT8(1, w1.fromRoom);
    TEST_ASSERT_TRUE(w1.trigger == WarpTrigger::RightIntoMouth);
    TEST_ASSERT_EQUAL_INT(13, w1.x);
    TEST_ASSERT_EQUAL_UINT8(11, w1.topY);
    TEST_ASSERT_EQUAL_UINT8(2, w1.rows);
    TEST_ASSERT_EQUAL_UINT8(0, w1.toRoom);
    TEST_ASSERT_TRUE(w1.arrival == WarpArrival::EmergeStanding);
    TEST_ASSERT_EQUAL_INT(116, w1.toX);
    TEST_ASSERT_EQUAL_UINT8(11, w1.toFeetY);

    w.enemyCount = 0;
    const int bi = w.findBlock(154, 5);
    TEST_ASSERT_TRUE(bi >= 0);
    w.blocks[bi].state = BlockState::Broken;
    w.teleportPlayerFeet(104.0f * 16.0f + 10.0f, 9.0f * 16.0f);
    w.player.onGround = true;
    InputState down;
    down.down = true;
    w.debugStep(down);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeDown);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.inSubRoom());
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underground);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f * 16.0f + 2.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, w.cameraX);
    TEST_ASSERT_EQUAL_INT(21, w.blockCount);
    w.enemyCount = 0;
    w.teleportPlayerFeet(13.0f * 16.0f - 10.0f, 12.0f * 16.0f);
    w.player.onGround = false;
    InputState right;
    right.right = true;
    w.debugStep(right);
    TEST_ASSERT_TRUE(w.phase == Phase::PipeWarp);
    stepN(w, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 116.0f * 16.0f,
                             w.player.x + static_cast<float>(w.player.width) * 0.5f);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(154, 5)].state == BlockState::Broken);

    // Secondary hard on: all 62 entries load in Normal Mode and the Goomba
    // entries are not mutated by secondary hard alone.
    World s;
    s.debugStartInLevel(LevelId::World81);
    TEST_ASSERT_FALSE(s.hardMode());
    TEST_ASSERT_EQUAL_INT(62, s.enemyCount);
}

void test_world82_layout_blocks_coins_enemies_and_warps(void) {
    World w;
    w.debugStartInLevel(LevelId::World82);
    TEST_ASSERT_TRUE(w.level == LevelId::World82);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("8-2", w.def().label);
    TEST_ASSERT_EQUAL_INT(8, w.def().world);
    TEST_ASSERT_EQUAL_INT(2, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(227, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(-1, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(216, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(220, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(2, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(62, w.def().lakituStopX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flyingFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bulletFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().waterFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bossRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flameSpawnX);

    // 71 blocks: 45 main (4 ?coin, 38 bricks, OneUp 44,5, Power 100,9,
    // TenCoin 120,9) + 26 bonus (25 bricks + TenCoin 14,7). No hidden blocks.
    TEST_ASSERT_EQUAL_INT(71, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(45, w.blockCount);
    int qCoin = 0, brick = 0, oneUp = 0, power = 0, ten = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        switch (w.blocks[i].kind) {
            case BlockKind::QuestionCoin: ++qCoin; break;
            case BlockKind::Brick: ++brick; break;
            case BlockKind::OneUpBrick: ++oneUp; break;
            case BlockKind::PowerBrick: ++power; break;
            case BlockKind::TenCoinBrick: ++ten; break;
            default: TEST_FAIL_MESSAGE("8-2 unexpected room-0 block kind");
        }
    }
    TEST_ASSERT_EQUAL_INT(4, qCoin);
    TEST_ASSERT_EQUAL_INT(38, brick);
    TEST_ASSERT_EQUAL_INT(1, oneUp);
    TEST_ASSERT_EQUAL_INT(1, power);
    TEST_ASSERT_EQUAL_INT(1, ten);
    for (int x = 29; x <= 32; ++x) {
        TEST_ASSERT_TRUE(w.blocks[w.findBlock(x, 9)].kind == BlockKind::QuestionCoin);
    }
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(44, 5)].kind == BlockKind::OneUpBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(100, 9)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(120, 9)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(43, 5)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(75, 5)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(118, 9)].kind == BlockKind::Brick);
    TEST_ASSERT_EQUAL_INT(-1, w.findBlock(119, 9));  // hard block, not a brick

    // 10 coins, all in bonus room 1.
    TEST_ASSERT_EQUAL_INT(10, w.coinCount);
    for (int i = 0; i < w.coinCount; ++i) {
        TEST_ASSERT_EQUAL_UINT8(1, w.coins[i].room);
    }

    // 23 enemies, all room 0, all group 0: 12 ParatroopaGreen, 1 Lakitu,
    // 4 Buzzy, 2 Goomba, 4 Piranha.
    TEST_ASSERT_EQUAL_INT(23, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(23, w.enemyCount);
    int paratroopas = 0, lakitup = 0, buzzies = 0, goombas = 0, piranhas = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        TEST_ASSERT_EQUAL_UINT8(0, e.spawnRoom);
        TEST_ASSERT_EQUAL_UINT8(0, e.spawnGroup);
        if (e.type == EnemyType::ParatroopaGreen) ++paratroopas;
        else if (e.type == EnemyType::Lakitu) ++lakitup;
        else if (e.type == EnemyType::Buzzy) ++buzzies;
        else if (e.type == EnemyType::Goomba) ++goombas;
        else if (e.type == EnemyType::PiranhaPlant) ++piranhas;
        else TEST_FAIL_MESSAGE("8-2 unexpected enemy type");
    }
    TEST_ASSERT_EQUAL_INT(12, paratroopas);
    TEST_ASSERT_EQUAL_INT(1, lakitup);
    TEST_ASSERT_EQUAL_INT(4, buzzies);
    TEST_ASSERT_EQUAL_INT(2, goombas);
    TEST_ASSERT_EQUAL_INT(4, piranhas);
    auto has = [&](int x, int y, EnemyType t) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == y && e.type == t) return true;
        }
        return false;
    };
    TEST_ASSERT_TRUE(has(21, 4, EnemyType::Lakitu));
    TEST_ASSERT_TRUE(has(184, 10, EnemyType::Goomba));
    TEST_ASSERT_TRUE(has(186, 8, EnemyType::Goomba));
    TEST_ASSERT_TRUE(has(111, 13, EnemyType::Buzzy));
    TEST_ASSERT_TRUE(has(121, 13, EnemyType::Buzzy));
    TEST_ASSERT_TRUE(has(123, 13, EnemyType::Buzzy));
    TEST_ASSERT_TRUE(has(189, 13, EnemyType::Buzzy));
    TEST_ASSERT_TRUE(has(203, 8, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(131, 11, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(has(142, 11, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(has(156, 9, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(has(163, 11, EnemyType::PiranhaPlant));

    // 10 Turtle Cannons, jumpspring (44,11), no platforms/hazards/loops.
    TEST_ASSERT_EQUAL_INT(10, w.cannonCount);
    const int cannons[10][3] = {
        {85, 11, 2}, {93, 10, 2}, {93, 12, 1}, {105, 11, 2}, {115, 12, 1},
        {119, 8, 1}, {125, 10, 3}, {175, 11, 2}, {191, 10, 2}, {191, 12, 1},
    };
    for (int i = 0; i < 10; ++i) {
        TEST_ASSERT_EQUAL_INT(cannons[i][0], w.cannons[i].tx);
        TEST_ASSERT_EQUAL_INT(cannons[i][1], w.cannons[i].ty);
        TEST_ASSERT_EQUAL_UINT8(cannons[i][2], w.cannons[i].heightTiles);
    }
    TEST_ASSERT_TRUE(w.isCannonSolid(85, 11));
    TEST_ASSERT_TRUE(w.isCannonSolid(85, 12));
    TEST_ASSERT_FALSE(w.isCannonSolid(85, 13));
    TEST_ASSERT_TRUE(w.isCannonSolid(93, 10));
    TEST_ASSERT_TRUE(w.isCannonSolid(93, 11));
    TEST_ASSERT_TRUE(w.isCannonSolid(93, 12));
    TEST_ASSERT_TRUE(w.isCannonSolid(119, 8));
    TEST_ASSERT_FALSE(w.isCannonSolid(119, 9));
    TEST_ASSERT_TRUE(w.isCannonSolid(125, 12));
    TEST_ASSERT_EQUAL_UINT8(0, superpixelroot::level_data::level_8_2::kRoomSolid0[11 * 227 + 85]);
    TEST_ASSERT_EQUAL_INT(1, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(44, w.trampolines[0].tx);
    TEST_ASSERT_EQUAL_UINT8(11, w.trampolines[0].ty);
    TEST_ASSERT_TRUE(w.isCellSolid(44, 11));
    TEST_ASSERT_TRUE(w.isCellSolid(44, 12));
    TEST_ASSERT_FALSE(w.isCellSolid(44, 10));
    TEST_ASSERT_EQUAL_INT(0, w.platformCount);
    TEST_ASSERT_EQUAL_INT(0, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(0, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.coralCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().textCount);

    // Terrain / solidity samples.
    const int ground[4][2] = {{0, 13}, {10, 14}, {85, 13}, {226, 14}};
    for (const auto& c : ground) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int holes[9][2] = {
        {15, 13}, {21, 13}, {78, 14}, {84, 13}, {138, 13},
        {144, 13}, {148, 13}, {176, 13}, {204, 13},
    };
    for (const auto& c : holes) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));
    const int hard[12][2] = {
        {17, 12}, {20, 9}, {22, 7}, {25, 5}, {119, 9}, {203, 8},
        {206, 5}, {207, 5}, {182, 12}, {186, 8}, {201, 10}, {216, 12},
    };
    for (const auto& c : hard) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    TEST_ASSERT_FALSE(w.isCellSolid(22, 6));
    TEST_ASSERT_FALSE(w.isCellSolid(201, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(43, 5));
    TEST_ASSERT_FALSE(w.isCellSolid(43, 4));
    const int pipes[7][2] = {
        {131, 11}, {132, 12}, {142, 11}, {156, 9}, {157, 12},
        {163, 11}, {164, 12},
    };
    for (const auto& c : pipes) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int outside[4][2] = {{130, 11}, {133, 11}, {155, 9}, {158, 9}};
    for (const auto& c : outside) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));
    const int decor[6][2] = {
        {0, 10}, {2, 11}, {220, 10}, {222, 11}, {216, 2}, {216, 5},
    };
    for (const auto& c : decor) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));

    // Bonus room 1: 16x15 Underground, 26 blocks, 10 coins, no enemies.
    World b;
    b.debugStartInRoom(LevelId::World82, 1);
    TEST_ASSERT_EQUAL_UINT8(1, b.room);
    TEST_ASSERT_TRUE(b.roomTheme() == RoomTheme::Underground);
    TEST_ASSERT_TRUE(b.inSubRoom());
    TEST_ASSERT_TRUE(b.musicCue == MusicCue::Underground);
    TEST_ASSERT_EQUAL_INT(16, b.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, b.mapHeight());
    TEST_ASSERT_EQUAL_INT(26, b.blockCount);
    TEST_ASSERT_EQUAL_INT(0, b.enemyCount);
    int bonusBrick = 0, bonusTen = 0, bonusCoins = 0;
    for (int i = 0; i < b.blockCount; ++i) {
        if (b.blocks[i].kind == BlockKind::TenCoinBrick) ++bonusTen;
        else if (b.blocks[i].kind == BlockKind::Brick) ++bonusBrick;
    }
    TEST_ASSERT_EQUAL_INT(25, bonusBrick);
    TEST_ASSERT_EQUAL_INT(1, bonusTen);
    TEST_ASSERT_TRUE(b.blocks[b.findBlock(14, 7)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_EQUAL_INT(-1, b.findBlock(4, 2));  // ceiling terrain only
    for (int i = 0; i < b.coinCount; ++i) {
        if (b.coins[i].room == 1) ++bonusCoins;
    }
    TEST_ASSERT_EQUAL_INT(10, bonusCoins);
    for (int x = 4; x <= 10; ++x) TEST_ASSERT_TRUE(b.isCellSolid(x, 2));
    TEST_ASSERT_FALSE(b.isCellSolid(3, 2));
    TEST_ASSERT_FALSE(b.isCellSolid(11, 2));
    for (int y = 2; y <= 12; ++y) TEST_ASSERT_TRUE(b.isCellSolid(0, y));
    for (int x = 13; x <= 15; ++x) {
        TEST_ASSERT_TRUE(b.isCellSolid(x, 11));
        TEST_ASSERT_TRUE(b.isCellSolid(x, 12));
    }
    for (int y = 2; y <= 10; ++y) TEST_ASSERT_TRUE(b.isCellSolid(15, y));
    for (int x = 0; x < 16; ++x) {
        TEST_ASSERT_TRUE(b.isCellSolid(x, 13));
        TEST_ASSERT_TRUE(b.isCellSolid(x, 14));
    }

    // Warps: pipe (156,9) -> bonus drop col 2; bonus mouth (13,11) -> main
    // emerge pipe 163/164 feet row 11. Main-room state is preserved.
    World wm;
    wm.debugStartInLevel(LevelId::World82);
    const WarpDef& p0 = wm.def().warps[0];
    TEST_ASSERT_EQUAL_UINT8(0, p0.fromRoom);
    TEST_ASSERT_TRUE(p0.trigger == WarpTrigger::DownOnPipe);
    TEST_ASSERT_EQUAL_INT(156, p0.x);
    TEST_ASSERT_EQUAL_UINT8(9, p0.topY);
    TEST_ASSERT_EQUAL_UINT8(0, p0.rows);
    TEST_ASSERT_EQUAL_UINT8(1, p0.toRoom);
    TEST_ASSERT_TRUE(p0.arrival == WarpArrival::DropFromTop);
    TEST_ASSERT_EQUAL_INT(2, p0.toX);
    TEST_ASSERT_EQUAL_UINT8(0, p0.toFeetY);
    const WarpDef& p1 = wm.def().warps[1];
    TEST_ASSERT_EQUAL_UINT8(1, p1.fromRoom);
    TEST_ASSERT_TRUE(p1.trigger == WarpTrigger::RightIntoMouth);
    TEST_ASSERT_EQUAL_INT(13, p1.x);
    TEST_ASSERT_EQUAL_UINT8(11, p1.topY);
    TEST_ASSERT_EQUAL_UINT8(2, p1.rows);
    TEST_ASSERT_EQUAL_UINT8(0, p1.toRoom);
    TEST_ASSERT_TRUE(p1.arrival == WarpArrival::EmergeStanding);
    TEST_ASSERT_EQUAL_INT(164, p1.toX);
    TEST_ASSERT_EQUAL_UINT8(11, p1.toFeetY);

    wm.enemyCount = 0;
    wm.cannonCount = 0;
    const int bi = wm.findBlock(43, 5);
    TEST_ASSERT_TRUE(bi >= 0);
    wm.blocks[bi].state = BlockState::Broken;
    holdDownOnPipe(wm, 156, 9);
    TEST_ASSERT_EQUAL_UINT8(1, wm.room);
    TEST_ASSERT_TRUE(wm.inSubRoom());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f * 16.0f + 2.0f, wm.player.x);
    TEST_ASSERT_EQUAL_INT(26, wm.blockCount);
    wm.enemyCount = 0;
    wm.teleportPlayerFeet(13.0f * 16.0f - 10.0f, 12.0f * 16.0f);
    wm.player.onGround = false;
    InputState right;
    right.right = true;
    wm.debugStep(right);
    TEST_ASSERT_TRUE(wm.phase == Phase::PipeWarp);
    stepN(wm, World::kPipeTicks);
    TEST_ASSERT_EQUAL_UINT8(0, wm.room);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             wm.player.y + static_cast<float>(wm.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 164.0f * 16.0f,
                             wm.player.x + static_cast<float>(wm.player.width) * 0.5f);
    TEST_ASSERT_TRUE(wm.blocks[wm.findBlock(43, 5)].state == BlockState::Broken);

    // SecondaryHardMode drives the 8-2 cannon cadence in Normal Mode.
    World cf;
    cf.debugStartInLevel(LevelId::World82);
    cf.enemyCount = 0;
    TEST_ASSERT_FALSE(cf.hardMode());
    cf.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(10, cf.cannonCount);
    TEST_ASSERT_EQUAL_UINT8(World::kCannonFireTicksHard, cf.cannons[0].timer);
    TEST_ASSERT_EQUAL_UINT8(World::kCannonFireTicksHard, cf.cannons[9].timer);
    bool sawBill = false;
    for (int i = 0; i < cf.enemyCount; ++i) {
        if (cf.enemies[i].type == EnemyType::BulletBill) sawBill = true;
    }
    TEST_ASSERT_TRUE(sawBill);

    // Goomba -> Buzzy conversion keys off Primary Hard Mode (hardMode_), not
    // the level's SecondaryHardMode flag: Normal Mode keeps the 2 Goombas;
    // Hard Mode converts them to Buzzy Beetles.
    World hm;
    hm.debugSetHardMode(true);
    hm.debugStartInLevel(LevelId::World82);
    int hGoombas = 0, hBuzzies = 0;
    for (int i = 0; i < hm.enemyCount; ++i) {
        if (hm.enemies[i].type == EnemyType::Goomba) ++hGoombas;
        if (hm.enemies[i].type == EnemyType::Buzzy) ++hBuzzies;
    }
    TEST_ASSERT_EQUAL_INT(0, hGoombas);
    TEST_ASSERT_EQUAL_INT(6, hBuzzies);
}

void test_world83_layout_blocks_enemies_and_cannons(void) {
    World w;
    w.debugStartInLevel(LevelId::World83);
    TEST_ASSERT_TRUE(w.level == LevelId::World83);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("8-3", w.def().label);
    TEST_ASSERT_EQUAL_INT(8, w.def().world);
    TEST_ASSERT_EQUAL_INT(1, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Overworld);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Overworld);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(300, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(300, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(229, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_EQUAL_INT(-1, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(0, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(214, w.def().flagpoleX);
    TEST_ASSERT_EQUAL_INT(2, w.def().flagpoleTopY);
    TEST_ASSERT_EQUAL_INT(12, w.def().flagpoleBaseY);
    TEST_ASSERT_EQUAL_INT(222, w.def().castleX);
    TEST_ASSERT_EQUAL_INT(8, w.def().castleY);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(13, w.def().startFeetY);
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(0, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().loopCount);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flyingFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bulletFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().waterFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().lakituStopX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bossRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flameSpawnX);

    // 33 blocks: 30 plain bricks, 2 PowerBrick (66,5)/(116,5), 1 TenCoinBrick
    // (190,9); no hidden / question / coins.
    TEST_ASSERT_EQUAL_INT(33, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(33, w.blockCount);
    int brick = 0, power = 0, ten = 0;
    for (int i = 0; i < w.blockCount; ++i) {
        switch (w.blocks[i].kind) {
            case BlockKind::Brick: ++brick; break;
            case BlockKind::PowerBrick: ++power; break;
            case BlockKind::TenCoinBrick: ++ten; break;
            default: TEST_FAIL_MESSAGE("8-3 unexpected block kind");
        }
    }
    TEST_ASSERT_EQUAL_INT(30, brick);
    TEST_ASSERT_EQUAL_INT(2, power);
    TEST_ASSERT_EQUAL_INT(1, ten);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(66, 5)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(116, 5)].kind == BlockKind::PowerBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(190, 9)].kind == BlockKind::TenCoinBrick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(60, 5)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(122, 5)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(60, 9)].kind == BlockKind::Brick);
    TEST_ASSERT_TRUE(w.blocks[w.findBlock(115, 9)].kind == BlockKind::Brick);
    TEST_ASSERT_EQUAL_INT(0, w.coinCount);

    // 14 enemies: 8 Hammer Bro, 1 Koopa, 2 green Paratroopa, 3 Piranha.
    TEST_ASSERT_EQUAL_INT(14, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(14, w.enemyCount);
    int hammers = 0, koopas = 0, paratroopas = 0, piranhas = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        TEST_ASSERT_EQUAL_UINT8(0, e.spawnRoom);
        TEST_ASSERT_EQUAL_UINT8(0, e.spawnGroup);
        switch (e.type) {
            case EnemyType::HammerBro: ++hammers; break;
            case EnemyType::Koopa: ++koopas; break;
            case EnemyType::ParatroopaGreen: ++paratroopas; break;
            case EnemyType::PiranhaPlant: ++piranhas; break;
            default: TEST_FAIL_MESSAGE("8-3 unexpected enemy type");
        }
    }
    TEST_ASSERT_EQUAL_INT(8, hammers);
    TEST_ASSERT_EQUAL_INT(1, koopas);
    TEST_ASSERT_EQUAL_INT(2, paratroopas);
    TEST_ASSERT_EQUAL_INT(3, piranhas);
    auto has = [&](int x, int y, EnemyType t) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == y && e.type == t) return true;
        }
        return false;
    };
    TEST_ASSERT_TRUE(has(30, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(93, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(137, 13, EnemyType::Koopa));
    const int hammerCols[8][2] = {
        {63, 13}, {65, 9}, {117, 9}, {119, 13},
        {146, 13}, {159, 13}, {177, 13}, {185, 13},
    };
    for (const auto& hc : hammerCols) {
        TEST_ASSERT_TRUE(has(hc[0], hc[1], EnemyType::HammerBro));
    }
    TEST_ASSERT_TRUE(has(53, 9, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(has(126, 9, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(has(168, 10, EnemyType::PiranhaPlant));

    // 3 Turtle Cannons.
    TEST_ASSERT_EQUAL_INT(3, w.cannonCount);
    const int cannons[3][3] = {{18, 11, 2}, {34, 10, 3}, {86, 11, 2}};
    for (int i = 0; i < 3; ++i) {
        TEST_ASSERT_EQUAL_INT(cannons[i][0], w.cannons[i].tx);
        TEST_ASSERT_EQUAL_INT(cannons[i][1], w.cannons[i].ty);
        TEST_ASSERT_EQUAL_UINT8(cannons[i][2], w.cannons[i].heightTiles);
    }
    TEST_ASSERT_TRUE(w.isCannonSolid(18, 11));
    TEST_ASSERT_TRUE(w.isCannonSolid(18, 12));
    TEST_ASSERT_FALSE(w.isCannonSolid(18, 10));
    TEST_ASSERT_TRUE(w.isCannonSolid(34, 10));
    TEST_ASSERT_TRUE(w.isCannonSolid(34, 12));
    TEST_ASSERT_FALSE(w.isCannonSolid(34, 9));
    TEST_ASSERT_TRUE(w.isCannonSolid(86, 11));
    TEST_ASSERT_TRUE(w.isCannonSolid(86, 12));
    TEST_ASSERT_FALSE(w.isCannonSolid(86, 13));
    TEST_ASSERT_EQUAL_UINT8(0, superpixelroot::level_data::level_8_3::kRoomSolid0[11 * 229 + 18]);
    TEST_ASSERT_EQUAL_UINT8(0, superpixelroot::level_data::level_8_3::kRoomSolid0[10 * 229 + 34]);
    TEST_ASSERT_EQUAL_UINT8(0, superpixelroot::level_data::level_8_3::kRoomSolid0[11 * 229 + 86]);
    TEST_ASSERT_EQUAL_INT(0, w.platformCount);
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(0, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().textCount);

    // Terrain / solidity samples.
    const int ground[6][2] = {
        {0, 13}, {0, 14}, {196, 13}, {196, 14}, {208, 13}, {228, 14},
    };
    for (const auto& c : ground) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int holes[14][2] = {
        {69, 13}, {70, 14}, {75, 14}, {124, 13}, {125, 14}, {128, 13},
        {129, 14}, {197, 13}, {207, 13}, {207, 14}, {69, 10}, {70, 12},
        {124, 14}, {129, 10},
    };
    for (const auto& c : holes) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));
    const int bricks[12][2] = {
        {60, 5}, {65, 5}, {66, 5}, {67, 5}, {60, 9}, {67, 9},
        {115, 5}, {116, 5}, {122, 5}, {115, 9}, {122, 9}, {190, 9},
    };
    for (const auto& c : bricks) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int hard[16][2] = {
        {71, 9}, {71, 12}, {72, 10}, {73, 11}, {74, 12}, {95, 10},
        {109, 9}, {110, 12}, {195, 11}, {195, 12}, {198, 11}, {200, 9},
        {202, 7}, {204, 5}, {205, 5}, {214, 12},
    };
    for (const auto& c : hard) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int pipes[6][2] = {
        {53, 9}, {54, 12}, {126, 9}, {127, 12}, {168, 10}, {169, 12},
    };
    for (const auto& c : pipes) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int outside[6][2] = {
        {52, 10}, {55, 12}, {125, 10}, {128, 9}, {167, 10}, {170, 12},
    };
    for (const auto& c : outside) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));
    const int decor[21][2] = {
        {1, 9}, {3, 9}, {2, 9}, {2, 11}, {24, 7}, {24, 8}, {50, 12},
        {190, 8}, {220, 8}, {223, 2}, {224, 5}, {222, 11}, {214, 2},
        {214, 5}, {14, 12}, {13, 10}, {28, 2}, {20, 5}, {0, 5}, {18, 10},
        {34, 9},
    };
    for (const auto& c : decor) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));

    // No checkpoint: death restarts at the level start.
    World d;
    d.debugStartInLevel(LevelId::World83);
    d.enemyCount = 0;
    d.teleportPlayerFeet(150.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    d.player.onGround = true;
    d.debugStep(InputState{});
    d.hurtPlayerForTest();
    for (int i = 0; i < 300 && d.phase == Phase::Dying; ++i) {
        d.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(d.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, d.lives);
    TEST_ASSERT_EQUAL_UINT8(0, d.room);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f * 16.0f + 2.0f, d.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                             d.player.y + static_cast<float>(d.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, d.cameraX);

    // Flagpole (col 214) -> WORLD 8-4 card, keeping power.
    World f;
    f.debugStartInLevel(LevelId::World83);
    TEST_ASSERT_TRUE(nextLevel(LevelId::World83) == LevelId::World84);
    f.enemyCount = 0;
    f.cannonCount = 0;
    f.player.starTicks = 30000;
    f.player.big = true;
    f.player.height = kPlayerBigHeight;
    f.player.x = 214.0f * 16.0f + 8.0f - static_cast<float>(f.player.width);
    f.player.y = 150.0f;
    f.player.onGround = false;
    f.debugStep(InputState{});
    TEST_ASSERT_TRUE(f.phase == Phase::FlagSlide);
    int guard = 0;
    while (f.phase != Phase::LevelComplete && guard++ < 2000) {
        f.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(f.phase == Phase::LevelComplete);
    InputState start;
    start.start = true;
    f.debugStep(start);
    TEST_ASSERT_TRUE(f.phase == Phase::WorldCard);
    TEST_ASSERT_TRUE(f.cardLevel() == LevelId::World84);
    stepN(f, World::kWorldCardTicks);
    TEST_ASSERT_TRUE(f.phase == Phase::Playing);
    TEST_ASSERT_TRUE(f.level == LevelId::World84);
    TEST_ASSERT_TRUE(f.player.big);

    // D6: 8-3's secondaryHardMode drives the Hammer Bro timers in Normal Mode.
    World hb;
    hb.debugStartInLevel(LevelId::World83);
    hb.enemyCount = 0;
    hb.cannonCount = 0;
    hb.player.starTicks = 30000;
    hb.teleportPlayerFeet(34.0f, 13.0f * 16.0f);
    hb.player.onGround = true;
    TEST_ASSERT_FALSE(hb.hardMode());
    Enemy& hbe = addHammerBroSpawn(hb, 12);
    hb.debugStep(InputState{});
    TEST_ASSERT_TRUE(hbe.spawned);
    TEST_ASSERT_EQUAL_UINT16(World::kHammerBroWalkTicksHard - 1,
                             hbe.hammerWalkTimer);
    hb.debugStep(InputState{});
    TEST_ASSERT_EQUAL_UINT8(World::kHammerBroThrowTicksHard,
                            hbe.hammerThrowTimer);
}

void test_world84_layout_rooms_tables_and_solids(void) {
    World w;
    w.debugStartInLevel(LevelId::World84);
    TEST_ASSERT_TRUE(w.level == LevelId::World84);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_EQUAL_STRING("8-4", w.def().label);
    TEST_ASSERT_EQUAL_INT(8, w.def().world);
    TEST_ASSERT_EQUAL_INT(2, w.def().roomCount);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Castle);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Castle);
    TEST_ASSERT_FALSE(w.inSubRoom());
    TEST_ASSERT_FALSE(w.underwater());
    TEST_ASSERT_FALSE(w.def().autoIntro);
    TEST_ASSERT_EQUAL_UINT16(400, w.timeLeft);
    TEST_ASSERT_EQUAL_UINT16(400, w.def().timeLimit);
    TEST_ASSERT_EQUAL_INT(-1, w.def().checkpointX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().flagRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().coinHeavenRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().lakituStopX);
    TEST_ASSERT_EQUAL_INT(-1, w.def().bulletFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(-1, w.def().waterFrenzyRoom);
    TEST_ASSERT_EQUAL_UINT8(2, w.def().startTileX);
    TEST_ASSERT_EQUAL_UINT8(7, w.def().startFeetY);
    TEST_ASSERT_EQUAL_INT(320, w.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, w.mapHeight());
    TEST_ASSERT_TRUE(w.def().secondaryHardMode);
    TEST_ASSERT_EQUAL_INT(293, w.def().flameSpawnX);
    TEST_ASSERT_EQUAL_INT(3, w.def().loopCount);
    TEST_ASSERT_EQUAL_INT(8, w.def().warpCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().flyingFrenzyRoom);
    TEST_ASSERT_EQUAL_INT(221, w.def().flyingFrenzyStartX);
    TEST_ASSERT_EQUAL_INT(234, w.def().flyingFrenzyStopX);
    TEST_ASSERT_EQUAL_INT(0, w.def().bossRoom);
    TEST_ASSERT_EQUAL_INT(295, w.def().bossX);
    TEST_ASSERT_EQUAL_INT(10, w.def().bossY);
    TEST_ASSERT_EQUAL_INT(301, w.def().axeX);
    TEST_ASSERT_EQUAL_INT(8, w.def().axeY);
    TEST_ASSERT_EQUAL_INT(288, w.def().bridgeX);
    TEST_ASSERT_EQUAL_INT(10, w.def().bridgeY);
    TEST_ASSERT_EQUAL_INT(13, w.def().bridgeWidth);

    // Room 0 counts: 1 HiddenCoin block, 25 room-0 enemies, 6 lava, 1 lift,
    // 1 Podoboo, no coins/trampolines/cannons/fire bars.
    TEST_ASSERT_EQUAL_INT(1, w.def().blockCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().hiddenBlockCount);
    TEST_ASSERT_EQUAL_INT(29, w.def().enemyCount);
    TEST_ASSERT_EQUAL_INT(1, w.blockCount);
    TEST_ASSERT_TRUE(w.blocks[0].kind == BlockKind::HiddenCoin);
    TEST_ASSERT_EQUAL_INT(150, w.blocks[0].tx);
    TEST_ASSERT_EQUAL_UINT8(9, w.blocks[0].ty);
    TEST_ASSERT_EQUAL_INT(25, w.enemyCount);
    TEST_ASSERT_EQUAL_INT(0, w.coinCount);
    TEST_ASSERT_EQUAL_INT(1, w.platformCount);
    TEST_ASSERT_EQUAL_INT(0, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(1, w.podobooCount);
    TEST_ASSERT_EQUAL_INT(6, w.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, w.trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, w.currentCount);
    TEST_ASSERT_EQUAL_INT(0, w.coralCount);
    TEST_ASSERT_EQUAL_INT(0, w.cannonCount);
    TEST_ASSERT_EQUAL_INT(0, w.def().textCount);

    // Hidden coin block (150,9): solid in rules while active, blank tilemap.
    const int hi = w.findBlock(150, 9);
    TEST_ASSERT_TRUE(hi >= 0);
    TEST_ASSERT_TRUE(w.blocks[hi].kind == BlockKind::HiddenCoin);
    TEST_ASSERT_TRUE(w.isCellSolid(150, 9));
    TEST_ASSERT_FALSE(w.isCellSolid(150, 8));
    TEST_ASSERT_FALSE(w.isCellSolid(150, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(150, 13));
    TEST_ASSERT_EQUAL_UINT8(0, superpixelroot::level_data::level_8_4::kRoomSolid0[9 * 320 + 150]);

    // Main room solidity samples.
    const int solidMain[42][2] = {
        {0, 7}, {0, 8}, {0, 9}, {2, 7}, {4, 9}, {0, 10}, {5, 14}, {11, 13},
        {21, 13}, {50, 13}, {51, 11}, {52, 14}, {62, 10}, {65, 14}, {75, 10},
        {76, 6}, {81, 8}, {90, 7}, {92, 13}, {114, 13}, {115, 11}, {152, 6},
        {152, 9}, {153, 9}, {195, 11}, {198, 10}, {204, 8}, {212, 7},
        {224, 10}, {228, 8}, {230, 10}, {255, 10}, {256, 13}, {259, 11},
        {261, 13}, {266, 11}, {282, 10}, {287, 10}, {301, 9}, {303, 14},
        {304, 13}, {319, 13},
    };
    for (const auto& c : solidMain) TEST_ASSERT_TRUE(w.isCellSolid(c[0], c[1]));
    const int openMain[18][2] = {
        {6, 13}, {10, 14}, {66, 13}, {100, 10}, {144, 13}, {146, 13},
        {152, 10}, {158, 10}, {197, 10}, {220, 10}, {220, 13}, {223, 14},
        {277, 13}, {281, 14}, {301, 8}, {302, 8}, {313, 11}, {313, 12},
    };
    for (const auto& c : openMain) TEST_ASSERT_FALSE(w.isCellSolid(c[0], c[1]));
    // Bridge row 10 (288..300) is solid while present; the tilemap is blank.
    for (int x = 288; x <= 300; ++x) TEST_ASSERT_TRUE(w.isBridgeSolid(x, 10));
    TEST_ASSERT_FALSE(w.isBridgeSolid(301, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(288, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(300, 10));
    TEST_ASSERT_EQUAL_UINT8(0, superpixelroot::level_data::level_8_4::kRoomSolid0[10 * 320 + 288]);
    TEST_ASSERT_EQUAL_UINT8(0, superpixelroot::level_data::level_8_4::kRoomSolid0[10 * 320 + 300]);
    TEST_ASSERT_TRUE(w.isCellSolid(287, 10));
    TEST_ASSERT_FALSE(w.isCellSolid(288, 9));
    TEST_ASSERT_TRUE(w.isCellSolid(301, 10));
    TEST_ASSERT_TRUE(w.isCellSolid(313, 13));

    // Exact hazard tables: 6 lava pools, 1 Podoboo, 1 horizontal lift.
    const int lava[6][4] = {
        {6, 13, 5, 2}, {66, 13, 9, 2}, {144, 13, 3, 2},
        {220, 13, 4, 2}, {277, 13, 5, 2}, {288, 13, 13, 2},
    };
    for (int i = 0; i < 6; ++i) {
        TEST_ASSERT_EQUAL_INT(lava[i][0], w.lava[i].tx);
        TEST_ASSERT_EQUAL_UINT8(lava[i][1], w.lava[i].ty);
        TEST_ASSERT_EQUAL_UINT8(lava[i][2], w.lava[i].w);
        TEST_ASSERT_EQUAL_UINT8(lava[i][3], w.lava[i].h);
    }
    TEST_ASSERT_EQUAL_INT(279, w.podoboos[0].tx);
    TEST_ASSERT_EQUAL_UINT8(13, w.podoboos[0].ty);
    const Platform& p = w.platforms[0];
    TEST_ASSERT_TRUE(p.kind == PlatformKind::Horizontal);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 70.0f * 16.0f, p.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, p.y);
    TEST_ASSERT_EQUAL_INT(32, p.w);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 67.0f * 16.0f, p.minX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 70.0f * 16.0f, p.maxX);
    TEST_ASSERT_TRUE(p.dir < 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, p.speed);
    TEST_ASSERT_EQUAL_INT(-1, static_cast<int>(p.link));

    // Room 0 enemies: Goomba group x3 at 59, Buzzy 128/130, Paratroopas
    // 139/141/155/157, Hammer Bro 273, 15 Piranha on the 15 main pipes.
    int goombas = 0, buzzies = 0, paratroopas = 0, hammers = 0, piranhas = 0;
    for (int i = 0; i < w.enemyCount; ++i) {
        const Enemy& e = w.enemies[i];
        TEST_ASSERT_EQUAL_UINT8(0, e.spawnRoom);
        switch (e.type) {
            case EnemyType::Goomba: ++goombas; break;
            case EnemyType::Buzzy: ++buzzies; break;
            case EnemyType::ParatroopaGreen: ++paratroopas; break;
            case EnemyType::HammerBro: ++hammers; break;
            case EnemyType::PiranhaPlant: ++piranhas; break;
            default: TEST_FAIL_MESSAGE("8-4 unexpected room-0 enemy type");
        }
    }
    TEST_ASSERT_EQUAL_INT(3, goombas);
    TEST_ASSERT_EQUAL_INT(2, buzzies);
    TEST_ASSERT_EQUAL_INT(4, paratroopas);
    TEST_ASSERT_EQUAL_INT(1, hammers);
    TEST_ASSERT_EQUAL_INT(15, piranhas);
    auto has = [&](int x, int y, EnemyType t) {
        for (int i = 0; i < w.enemyCount; ++i) {
            const Enemy& e = w.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == y && e.type == t) return true;
        }
        return false;
    };
    TEST_ASSERT_TRUE(has(59, 13, EnemyType::Goomba));
    TEST_ASSERT_TRUE(has(128, 13, EnemyType::Buzzy));
    TEST_ASSERT_TRUE(has(130, 13, EnemyType::Buzzy));
    TEST_ASSERT_TRUE(has(139, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(141, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(155, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(157, 13, EnemyType::ParatroopaGreen));
    TEST_ASSERT_TRUE(has(273, 13, EnemyType::HammerBro));
    const int piranhaPipes[15][2] = {
        {19, 11}, {51, 11}, {81, 8}, {90, 7}, {115, 11}, {122, 10},
        {132, 11}, {142, 10}, {152, 6}, {195, 11}, {204, 8}, {212, 7},
        {228, 8}, {259, 11}, {266, 11},
    };
    for (const auto& pp : piranhaPipes) {
        TEST_ASSERT_TRUE(has(pp[0], pp[1], EnemyType::PiranhaPlant));
    }

    // Boss / bridge / axe metadata and wide runtime coordinates (> 255).
    TEST_ASSERT_TRUE(w.boss.active);
    TEST_ASSERT_TRUE(w.boss.real);
    TEST_ASSERT_EQUAL_UINT8(8, w.boss.world);
    TEST_ASSERT_EQUAL_UINT8(0, w.boss.fakeKind);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 295.0f * 16.0f, w.boss.originX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f * 16.0f - 32.0f, w.boss.y);
    TEST_ASSERT_TRUE(w.axe.present);
    TEST_ASSERT_EQUAL_INT(301, w.axe.tx);
    TEST_ASSERT_EQUAL_UINT8(8, w.axe.ty);
    TEST_ASSERT_TRUE(w.bridge.present);
    TEST_ASSERT_EQUAL_INT(288, w.bridge.x);
    TEST_ASSERT_EQUAL_UINT8(10, w.bridge.y);
    TEST_ASSERT_EQUAL_INT(13, w.bridge.width);
    TEST_ASSERT_FALSE(w.bossAwake());
    TEST_ASSERT_FALSE(w.flameStreamArmed());

    // 8 warps (7 main + 1 water side exit), exact table.
    const LevelDef& d = w.def();
    TEST_ASSERT_TRUE(d.warps != nullptr);
    const int warps[8][9] = {
        {0, 0, 51, 11, 0, 0, 1, 20, 11},
        {0, 0, 81, 8, 0, 0, 1, 116, 11},
        {0, 0, 132, 11, 0, 0, 1, 20, 11},
        {0, 0, 152, 6, 0, 0, 1, 196, 11},
        {0, 0, 212, 7, 0, 0, 1, 20, 11},
        {0, 0, 228, 8, 0, 1, 1, 4, 11},
        {0, 0, 266, 11, 0, 0, 1, 20, 11},
        {1, 1, 68, 7, 2, 0, 1, 260, 11},
    };
    for (int i = 0; i < 8; ++i) {
        const WarpDef& wp = d.warps[i];
        TEST_ASSERT_EQUAL_UINT8(warps[i][0], wp.fromRoom);
        TEST_ASSERT_EQUAL_INT(warps[i][1], static_cast<int>(wp.trigger));
        TEST_ASSERT_EQUAL_INT(warps[i][2], wp.x);
        TEST_ASSERT_EQUAL_UINT8(warps[i][3], wp.topY);
        TEST_ASSERT_EQUAL_UINT8(warps[i][4], wp.rows);
        TEST_ASSERT_EQUAL_UINT8(warps[i][5], wp.toRoom);
        TEST_ASSERT_EQUAL_INT(warps[i][6], static_cast<int>(wp.arrival));
        TEST_ASSERT_EQUAL_INT(warps[i][7], wp.toX);
        TEST_ASSERT_EQUAL_UINT8(warps[i][8], wp.toFeetY);
    }
    TEST_ASSERT_EQUAL_UINT16(266, d.warps[6].x);
    TEST_ASSERT_EQUAL_UINT16(260, d.warps[7].toX);

    // 3 immediate loop commands (page boundaries 96/176/256, reqFeetRow 17).
    TEST_ASSERT_TRUE(d.loops != nullptr);
    const int loops[3][6] = {
        {0, 96, 17, 33, 13, 0},
        {0, 176, 17, 113, 13, 0},
        {0, 256, 17, 193, 13, 0},
    };
    for (int i = 0; i < 3; ++i) {
        const LoopDef& lp = d.loops[i];
        TEST_ASSERT_EQUAL_UINT8(loops[i][0], lp.room);
        TEST_ASSERT_EQUAL_INT(loops[i][1], lp.triggerTileX);
        TEST_ASSERT_EQUAL_UINT8(loops[i][2], lp.reqFeetRow);
        TEST_ASSERT_EQUAL_INT(loops[i][3], lp.destTileX);
        TEST_ASSERT_EQUAL_UINT8(loops[i][4], lp.destFeetRow);
        TEST_ASSERT_EQUAL_UINT8(loops[i][5], lp.puzzle);
    }
    TEST_ASSERT_EQUAL_UINT16(256, d.loops[2].triggerTileX);
    // Legacy 4-4 / grouped 7-4 loops stay unchanged.
    TEST_ASSERT_EQUAL_INT(2, levelDef(LevelId::World44).loopCount);
    TEST_ASSERT_EQUAL_INT(6, levelDef(LevelId::World74).loopCount);

    // Water room 1 (72x15 Underwater, non-sub): entered at local pipe B.
    World ww;
    ww.debugStartInRoom(LevelId::World84, 1);
    TEST_ASSERT_EQUAL_UINT8(1, ww.room);
    TEST_ASSERT_TRUE(ww.roomTheme() == RoomTheme::Underwater);
    TEST_ASSERT_TRUE(ww.underwater());
    TEST_ASSERT_TRUE(ww.musicCue == MusicCue::Underwater);
    TEST_ASSERT_FALSE(ww.inSubRoom());
    TEST_ASSERT_EQUAL_INT(72, ww.mapWidth());
    TEST_ASSERT_EQUAL_INT(15, ww.mapHeight());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f * 16.0f,
                             ww.player.x + static_cast<float>(ww.player.width) * 0.5f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             ww.player.y + static_cast<float>(ww.player.height));
    TEST_ASSERT_EQUAL_INT(0, ww.blockCount);
    TEST_ASSERT_EQUAL_INT(4, ww.enemyCount);   // 3 Bloopers + pipe-B Piranha
    TEST_ASSERT_EQUAL_INT(5, ww.fireBarCount);
    TEST_ASSERT_EQUAL_INT(0, ww.lavaCount);
    TEST_ASSERT_EQUAL_INT(0, ww.platformCount);
    TEST_ASSERT_EQUAL_INT(0, ww.podobooCount);
    TEST_ASSERT_EQUAL_INT(0, ww.coinCount);
    TEST_ASSERT_EQUAL_INT(0, ww.trampolineCount);
    TEST_ASSERT_EQUAL_INT(0, ww.cannonCount);
    int bloopers = 0, waterPiranhas = 0;
    for (int i = 0; i < ww.enemyCount; ++i) {
        const Enemy& e = ww.enemies[i];
        TEST_ASSERT_EQUAL_UINT8(1, e.spawnRoom);
        if (e.type == EnemyType::Blooper) ++bloopers;
        if (e.type == EnemyType::PiranhaPlant) ++waterPiranhas;
    }
    TEST_ASSERT_EQUAL_INT(3, bloopers);
    TEST_ASSERT_EQUAL_INT(1, waterPiranhas);
    auto hasW = [&](int x, int y, EnemyType t) {
        for (int i = 0; i < ww.enemyCount; ++i) {
            const Enemy& e = ww.enemies[i];
            if (e.spawnX == x && e.spawnFeetRow == y && e.type == t) return true;
        }
        return false;
    };
    TEST_ASSERT_TRUE(hasW(3, 11, EnemyType::PiranhaPlant));
    TEST_ASSERT_TRUE(hasW(28, 13, EnemyType::Blooper));
    TEST_ASSERT_TRUE(hasW(51, 12, EnemyType::Blooper));
    TEST_ASSERT_TRUE(hasW(53, 8, EnemyType::Blooper));
    // 5 short slow water fire bars, pivots in open water; dirs +1,-1,+1,+1,-1.
    const int bars[5][3] = {
        {20, 7, 1}, {31, 10, -1}, {40, 6, 1}, {56, 8, 1}, {64, 7, -1},
    };
    for (int i = 0; i < 5; ++i) {
        const FireBar& fb = ww.fireBars[i];
        TEST_ASSERT_EQUAL_INT(bars[i][0], fb.tx);
        TEST_ASSERT_EQUAL_UINT8(bars[i][1], fb.ty);
        TEST_ASSERT_EQUAL_UINT8(0, fb.length);
        TEST_ASSERT_EQUAL_INT(6, World::fireBarBallCount(fb.length));
        TEST_ASSERT_EQUAL_UINT8(World::kFireBarSpeedSlow, fb.speed);
        TEST_ASSERT_EQUAL_INT(bars[i][2], static_cast<int>(fb.dir));
        TEST_ASSERT_FALSE(ww.isCellSolid(fb.tx, fb.ty));
    }
    const int waterSolid[17][2] = {
        {0, 2}, {1, 14}, {2, 13}, {3, 11}, {4, 14}, {6, 2}, {10, 10},
        {11, 9}, {18, 2}, {18, 13}, {39, 5}, {42, 2}, {66, 13}, {68, 7},
        {68, 8}, {69, 2}, {71, 14},
    };
    for (const auto& c : waterSolid) TEST_ASSERT_TRUE(ww.isCellSolid(c[0], c[1]));
    const int waterOpen[11][2] = {
        {2, 2}, {2, 12}, {3, 10}, {4, 10}, {5, 12}, {17, 8}, {18, 12},
        {38, 12}, {42, 12}, {68, 6}, {69, 1},
    };
    for (const auto& c : waterOpen) TEST_ASSERT_FALSE(ww.isCellSolid(c[0], c[1]));
}

void test_world84_loops_reload_platforms_and_forward_pipes(void) {
    // Loop 1 (trigger col 96; reqFeetRow 17 impossible): crossing from the
    // left loops immediately to col 33, rewinds the camera, reloads blocks/
    // enemies/Podoboo/boss, resets the HoriPlatform (D5) and emits Pipe.
    {
        World w;
        w.debugStartInLevel(LevelId::World84);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        stepN(w, 6);
        TEST_ASSERT_TRUE(w.platforms[0].x < 70.0f * 16.0f);
        w.enemyCount = 0;
        w.podobooCount = 0;
        w.player.starTicks = 30000;
        w.teleportPlayerFeet(100.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 33.0f * 16.0f + 2.0f, w.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                                 w.player.y + static_cast<float>(w.player.height));
        TEST_ASSERT_TRUE(w.player.onGround);
        TEST_ASSERT_TRUE(w.cameraX < 100.0f * 16.0f);
        TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));
        TEST_ASSERT_EQUAL_INT(25, w.enemyCount);   // room-0 table reloaded
        TEST_ASSERT_EQUAL_INT(1, w.podobooCount);
        TEST_ASSERT_EQUAL_INT(1, w.blockCount);
        TEST_ASSERT_TRUE(w.boss.active);
        TEST_ASSERT_EQUAL_INT(1, w.platformCount);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 70.0f * 16.0f, w.platforms[0].x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f, w.platforms[0].y);
    }

    // Loop 2 (trigger col 176): pipe 81 arrives at col 116 with loop 1 behind
    // and disarmed; crossing col 180 loops to col 113.
    {
        World w;
        w.debugStartInLevel(LevelId::World84);
        w.player.starTicks = 30000;
        holdDownOnPipe(w, 81, 8);
        TEST_ASSERT_EQUAL_UINT8(0, w.room);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 116.0f * 16.0f,
                                 w.player.x + static_cast<float>(w.player.width) * 0.5f);
        w.enemyCount = 0;
        w.podobooCount = 0;
        w.player.starTicks = 30000;
        stepN(w, 6);
        TEST_ASSERT_TRUE(w.platforms[0].x < 70.0f * 16.0f);
        w.enemyCount = 0;
        w.podobooCount = 0;
        w.player.starTicks = 30000;
        w.teleportPlayerFeet(180.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 113.0f * 16.0f + 2.0f, w.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                                 w.player.y + static_cast<float>(w.player.height));
        TEST_ASSERT_TRUE(w.cameraX < 180.0f * 16.0f);
        TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));
        TEST_ASSERT_EQUAL_INT(25, w.enemyCount);
        TEST_ASSERT_EQUAL_INT(1, w.podobooCount);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 70.0f * 16.0f, w.platforms[0].x);
    }

    // Loop 3 (trigger col 256): pipes 81 and 152 bring the hero to col 196
    // with loops 1 and 2 disarmed; crossing col 262 loops to col 193.
    {
        World w;
        w.debugStartInLevel(LevelId::World84);
        w.player.starTicks = 30000;
        holdDownOnPipe(w, 81, 8);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        holdDownOnPipe(w, 152, 6);
        TEST_ASSERT_EQUAL_UINT8(0, w.room);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 196.0f * 16.0f,
                                 w.player.x + static_cast<float>(w.player.width) * 0.5f);
        w.enemyCount = 0;
        w.podobooCount = 0;
        w.player.starTicks = 30000;
        stepN(w, 6);
        TEST_ASSERT_TRUE(w.platforms[0].x < 70.0f * 16.0f);
        w.enemyCount = 0;
        w.podobooCount = 0;
        w.player.starTicks = 30000;
        w.teleportPlayerFeet(262.0f * 16.0f + 2.0f, 13.0f * 16.0f);
        w.player.onGround = true;
        w.debugStep(InputState{});
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 193.0f * 16.0f + 2.0f, w.player.x);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f * 16.0f,
                                 w.player.y + static_cast<float>(w.player.height));
        TEST_ASSERT_TRUE(w.cameraX < 262.0f * 16.0f);
        TEST_ASSERT_TRUE(hasSfx(w, Sfx::Pipe));
        TEST_ASSERT_EQUAL_INT(25, w.enemyCount);
        TEST_ASSERT_EQUAL_INT(1, w.podobooCount);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 70.0f * 16.0f, w.platforms[0].x);
    }

    // Forward pipes sit left of their page triggers and stay reachable: pipe
    // 81 -> exit C (116), pipe 152 -> exit E (196), pipe 228 -> water B.
    {
        World w;
        w.debugStartInLevel(LevelId::World84);
        w.player.starTicks = 30000;
        holdDownOnPipe(w, 81, 8);
        TEST_ASSERT_EQUAL_UINT8(0, w.room);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 116.0f * 16.0f,
                                 w.player.x + static_cast<float>(w.player.width) * 0.5f);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        w.debugStep(InputState{});  // loop 1 stays behind: no loopback
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 116.0f * 16.0f,
                                 w.player.x + static_cast<float>(w.player.width) * 0.5f);
        holdDownOnPipe(w, 152, 6);
        TEST_ASSERT_EQUAL_UINT8(0, w.room);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 196.0f * 16.0f,
                                 w.player.x + static_cast<float>(w.player.width) * 0.5f);
        w.enemyCount = 0;
        w.player.starTicks = 30000;
        w.debugStep(InputState{});
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 196.0f * 16.0f,
                                 w.player.x + static_cast<float>(w.player.width) * 0.5f);
        holdDownOnPipe(w, 228, 8);
        TEST_ASSERT_EQUAL_UINT8(1, w.room);
        TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Underwater);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f * 16.0f,
                                 w.player.x + static_cast<float>(w.player.width) * 0.5f);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                                 w.player.y + static_cast<float>(w.player.height));
    }
}

void test_world84_lift_over_lava_survival_and_step_off_kills(void) {
    // D7: the HoriPlatform rider over the pool 66..74 at row 13 survives.
    World l;
    l.debugStartInLevel(LevelId::World84);
    l.enemyCount = 0;
    l.player.starTicks = 30000;
    const float px = l.platforms[0].x;
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 70.0f * 16.0f, px);
    l.teleportPlayerFeet(px + 16.0f, l.platforms[0].y);
    l.player.onGround = true;
    const float startX = l.player.x;
    stepN(l, 4);
    TEST_ASSERT_TRUE(l.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, px - 2.0f, l.platforms[0].x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, startX - 2.0f, l.player.x);

    // Stepping off the lift into the lava pool still kills.
    l.teleportPlayerFeet(66.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    l.player.onGround = true;
    l.debugStep(InputState{});
    TEST_ASSERT_TRUE(l.phase == Phase::Dying);

    World d;
    d.debugStartInLevel(LevelId::World84);
    d.enemyCount = 0;
    d.player.starTicks = 30000;
    d.teleportPlayerFeet(68.0f * 16.0f + 2.0f, 13.0f * 16.0f);
    d.player.onGround = true;
    d.debugStep(InputState{});
    TEST_ASSERT_TRUE(d.phase == Phase::Dying);
}

void test_world84_water_death_respawns_on_pipe_b(void) {
    // D8: a death in the non-sub water room 1 respawns at the water pipe B
    // arrival (local toX 4, feet row 11) with Underwater music.
    World w;
    w.debugStartInRoom(LevelId::World84, 1);
    w.enemyCount = 0;
    w.fireBarCount = 0;
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Underwater);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underwater);
    w.hurtPlayerForTest();
    for (int i = 0; i < 300 && w.phase == Phase::Dying; ++i) {
        w.debugStep(InputState{});
    }
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT8(2, w.lives);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_TRUE(w.roomTheme() == RoomTheme::Underwater);
    TEST_ASSERT_TRUE(w.underwater());
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underwater);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f * 16.0f,
                             w.player.x + static_cast<float>(w.player.width) * 0.5f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, w.cameraX);
    // Water-room objects were reloaded fresh.
    TEST_ASSERT_EQUAL_INT(5, w.fireBarCount);
    TEST_ASSERT_EQUAL_INT(4, w.enemyCount);
}

void test_world84_flying_frenzy_flame_stream_and_boss_wake(void) {
    // Flying Cheep-cheep frenzy cols 221..234 on the raised block (230,10):
    // below the start column no spawns; in range the secondary-hard cap is 4.
    {
        World f;
        f.debugStartInLevel(LevelId::World84);
        f.player.starTicks = 30000;
        holdDownOnPipe(f, 81, 8);
        f.enemyCount = 0;
        f.player.starTicks = 30000;
        holdDownOnPipe(f, 152, 6);
        TEST_ASSERT_EQUAL_UINT8(0, f.room);
        f.enemyCount = 0;
        f.podobooCount = 0;
        f.platformCount = 0;
        f.player.starTicks = 30000;
        TEST_ASSERT_TRUE(f.cameraX < 221.0f * 16.0f);
        stepN(f, 8);
        TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
        f.teleportPlayerFeet(230.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        f.player.onGround = true;
        f.debugStep(InputState{});   // camera catches up to 3584
        TEST_ASSERT_TRUE(f.cameraX >= 221.0f * 16.0f);
        TEST_ASSERT_TRUE(f.cameraX < 234.0f * 16.0f);
        TEST_ASSERT_EQUAL_INT(0, f.enemyCount);
        f.debugStep(InputState{});
        TEST_ASSERT_EQUAL_INT(1, f.enemyCount);
        TEST_ASSERT_TRUE(f.enemies[0].type == EnemyType::CheepRed);
        int maxActive = 0;
        for (int i = 0; i < 230; ++i) {
            f.player.starTicks = 30000;
            f.debugStep(InputState{});
            int active = 0;
            for (int j = 0; j < f.enemyCount; ++j) {
                const Enemy& e = f.enemies[j];
                if (e.type == EnemyType::CheepRed &&
                    e.state == EnemyState::Walk) ++active;
            }
            if (active > maxActive) maxActive = active;
        }
        TEST_ASSERT_EQUAL_INT(4, maxActive);
    }

    // Past the stop column (234): no spawns.
    {
        World s;
        s.debugStartInLevel(LevelId::World84);
        s.player.starTicks = 30000;
        holdDownOnPipe(s, 81, 8);
        s.enemyCount = 0;
        s.player.starTicks = 30000;
        holdDownOnPipe(s, 152, 6);
        s.enemyCount = 0;
        s.podobooCount = 0;
        s.platformCount = 0;
        s.player.starTicks = 30000;
        s.teleportPlayerFeet(240.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        s.player.onGround = true;
        s.debugStep(InputState{});
        TEST_ASSERT_TRUE(s.cameraX >= 234.0f * 16.0f);
        for (int i = 0; i < 40; ++i) {
            s.player.starTicks = 30000;
            s.debugStep(InputState{});
        }
        TEST_ASSERT_EQUAL_INT(0, s.enemyCount);
    }

    // Flame stream (col 293) arms between the arm (col 275) and wake (col
    // 277) thresholds, fires on the 207-tick secondary cadence with force
    // $60; reaching Bowser wakes him (breath cadence $30) and disarms it.
    {
        World b;
        b.debugStartInRoom(LevelId::World84, 1);
        b.player.starTicks = 30000;
        exitWaterToMain(b);
        TEST_ASSERT_EQUAL_UINT8(0, b.room);
        b.enemyCount = 0;
        b.podobooCount = 0;
        b.lavaCount = 0;
        b.player.starTicks = 30000;
        b.teleportPlayerFeet(282.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        b.player.onGround = true;
        b.debugStep(InputState{});   // camera -> 4416
        TEST_ASSERT_TRUE(b.cameraX >= 4400.0f);
        TEST_ASSERT_TRUE(b.cameraX < 4432.0f);
        TEST_ASSERT_FALSE(b.bossAwake());
        TEST_ASSERT_FALSE(b.flameStreamArmed());
        b.debugStep(InputState{});
        TEST_ASSERT_TRUE(b.flameStreamArmed());
        TEST_ASSERT_FALSE(b.bossAwake());
        Flame* first = nullptr;
        for (auto& fl : b.flames) {
            if (fl.active) first = &fl;
        }
        TEST_ASSERT_TRUE(first != nullptr);
        TEST_ASSERT_EQUAL_INT(144, first->targetY);
        const float spawnX = b.cameraX + 240.0f + World::kFlameEdgeOffset;
        TEST_ASSERT_FLOAT_WITHIN(0.01f, spawnX - 2.0f, first->x);
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(0 - 0x60), first->moveForce);
        stepN(b, 7);
        TEST_ASSERT_FLOAT_WITHIN(0.01f, spawnX - 11.0f, first->x);
        stepN(b, 200);   // remaining 200 of the 207-tick secondary timer
        int second = 0;
        for (const auto& fl : b.flames) {
            if (fl.active && fl.targetY == 128) ++second;
        }
        TEST_ASSERT_EQUAL_INT(0, second);
        b.debugStep(InputState{});
        second = 0;
        for (const auto& fl : b.flames) {
            if (fl.active && fl.targetY == 128) ++second;
        }
        TEST_ASSERT_EQUAL_INT(1, second);

        b.player.starTicks = 30000;
        b.teleportPlayerFeet(285.0f * 16.0f + 2.0f, 10.0f * 16.0f);
        b.player.onGround = true;
        b.debugStep(InputState{});   // camera catches up to 4464
        b.debugStep(InputState{});   // boss wakes, stream disarms
        TEST_ASSERT_TRUE(b.bossAwake());
        TEST_ASSERT_FALSE(b.flameStreamArmed());
        TEST_ASSERT_EQUAL_UINT8(World::kBossBreathTicks -
                                    World::kFlameTimerHardCut - 1,
                                b.boss.breathTimer);
    }
}

void test_debug_invincible_blocks_hurt_and_toggles_with_select(void) {
    // Enemy side contact does not hurt while debug invincibility is on.
    World w;
    w.newGame();
    w.debugSetInvincible(true);
    TEST_ASSERT_TRUE(w.debugInvincible());
    Enemy& g = w.enemies[0];
    g.spawned = true;
    g.state = EnemyState::Walk;
    g.type = EnemyType::Goomba;
    g.w = 14;
    g.h = 14;
    g.x = 100.0f;
    g.y = 13.0f * 16.0f - 14.0f;
    g.dir = 1;
    w.teleportPlayerFeet(100.0f, 13.0f * 16.0f);
    w.player.onGround = true;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_FALSE(w.player.invulnerable);

    // Direct hurt (firebar/Podoboo/flame/hammer/boss path) is a no-op too.
    w.hurtPlayerForTest();
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);

    // Big hero keeps his power form on the same side contact.
    World b;
    b.newGame();
    b.debugSetInvincible(true);
    b.player.big = true;
    b.player.height = kPlayerBigHeight;
    Enemy& gb = b.enemies[0];
    gb.spawned = true;
    gb.state = EnemyState::Walk;
    gb.type = EnemyType::Goomba;
    gb.w = 14;
    gb.h = 14;
    gb.x = 100.0f;
    gb.y = 13.0f * 16.0f - 14.0f;
    gb.dir = 1;
    b.teleportPlayerFeet(100.0f, 13.0f * 16.0f);
    b.player.onGround = true;
    b.debugStep(InputState{});
    TEST_ASSERT_TRUE(b.phase == Phase::Playing);
    TEST_ASSERT_TRUE(b.player.big);
    TEST_ASSERT_EQUAL_INT(kPlayerBigHeight, b.player.height);

    // Stomping still defeats the enemy (only damage is suppressed).
    World st;
    st.newGame();
    st.debugSetInvincible(true);
    Enemy& gs = st.enemies[0];
    gs.spawned = true;
    gs.state = EnemyState::Walk;
    gs.type = EnemyType::Goomba;
    gs.w = 14;
    gs.h = 14;
    gs.x = 100.0f;
    gs.y = 13.0f * 16.0f - 14.0f;
    gs.dir = -1;
    gs.vy = 0.0f;
    st.player.x = gs.x;
    st.player.y = gs.y - static_cast<float>(st.player.height) + 8.0f;
    st.player.vy = 1.0f;
    st.player.onGround = false;
    st.debugStep(InputState{});
    TEST_ASSERT_TRUE(gs.state == EnemyState::Squashed);
    TEST_ASSERT_EQUAL_UINT32(100, st.score);
    TEST_ASSERT_TRUE(st.phase == Phase::Playing);

    // Select toggles the mode at runtime (edge-triggered, held = no repeat).
    World t;
    t.newGame();
    InputState sel;
    sel.select = true;
    t.debugStep(sel);
    TEST_ASSERT_TRUE(t.debugInvincible());
    t.debugStep(sel);
    TEST_ASSERT_TRUE(t.debugInvincible());
    t.debugStep(InputState{});
    t.debugStep(sel);
    TEST_ASSERT_FALSE(t.debugInvincible());

    // With the mode off, the same side hit kills the small hero again.
    World off;
    off.newGame();
    Enemy& go = off.enemies[0];
    go.spawned = true;
    go.state = EnemyState::Walk;
    go.type = EnemyType::Goomba;
    go.w = 14;
    go.h = 14;
    go.x = 100.0f;
    go.y = 13.0f * 16.0f - 14.0f;
    go.dir = 1;
    off.teleportPlayerFeet(100.0f, 13.0f * 16.0f);
    off.player.onGround = true;
    off.debugStep(InputState{});
    TEST_ASSERT_TRUE(off.phase == Phase::Dying);

    // Pits stay lethal: only hurtPlayer() damage is suppressed.
    World fall;
    fall.newGame();
    fall.debugSetInvincible(true);
    fall.player.y = 300.0f;
    fall.player.onGround = false;
    fall.debugStep(InputState{});
    TEST_ASSERT_TRUE(fall.phase == Phase::Dying);

    // The mode survives a fresh level start (CLI flag applied before init).
    World keep;
    keep.debugSetInvincible(true);
    keep.debugStartInLevel(LevelId::World84);
    TEST_ASSERT_TRUE(keep.debugInvincible());
}

void test_debug_lives_override_survives_resets_and_death(void) {
    World w;
    w.debugSetLives(99);
    TEST_ASSERT_EQUAL_UINT8(99, w.lives);
    TEST_ASSERT_EQUAL_UINT8(99, w.debugLives());

    // Any level start uses the debug override instead of the default 3.
    w.debugStartInLevel(LevelId::World81);
    TEST_ASSERT_EQUAL_UINT8(99, w.lives);
    TEST_ASSERT_TRUE(w.level == LevelId::World81);

    // One death costs one life and respawns in the same level (no Game Over).
    w.hurtPlayerForTest();
    TEST_ASSERT_TRUE(w.phase == Phase::Dying);
    int guard = 0;
    while (w.phase == Phase::Dying && guard++ < 300) w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.level == LevelId::World81);
    TEST_ASSERT_EQUAL_UINT8(98, w.lives);

    // Title boot and a new game still apply the override, and 0 restores 3.
    w.bootTitle();
    TEST_ASSERT_EQUAL_UINT8(99, w.lives);
    w.newGame();
    TEST_ASSERT_EQUAL_UINT8(99, w.lives);
    w.debugSetLives(0);
    w.debugStartInLevel(LevelId::World11);
    TEST_ASSERT_EQUAL_UINT8(3, w.lives);
}

void test_stomp_sequence_uses_smb1_floatey_table(void) {
    // SMB1 FloateyNum control 1..11: 100, 200, 400, 500, 800, 1000, 2000,
    // 4000, 5000, 8000, then 1-UP. With a normal bounce rhythm StompTimer
    // decays to zero between stomps, so each stomp selects
    // control = StompChainCounter + 0.
    World w;
    w.newGame();
    w.enemyCount = 0;
    const uint16_t expect[10] = {100, 200, 400, 500, 800,
                                 1000, 2000, 4000, 5000, 8000};
    uint32_t total = 0;
    for (int i = 0; i < 11; ++i) {
        // Fresh Goomba under a falling hero (one per stomp).
        w.enemyCount = 1;
        Enemy& g = w.enemies[0];
        g = Enemy{};
        g.type = EnemyType::Goomba;
        g.state = EnemyState::Walk;
        g.spawned = true;
        g.w = 14;
        g.h = 14;
        g.x = 100.0f;
        g.y = 13.0f * 16.0f - 14.0f;
        g.dir = -1;
        w.player.x = 100.0f;
        w.player.y = g.y - static_cast<float>(w.player.height) + 8.0f;
        w.player.vy = 1.0f;
        w.player.onGround = false;
        w.player.facingRight = true;
        const uint8_t livesBefore = w.lives;
        w.debugStep(InputState{});
        const bool oneUpSfx = hasSfx(w, Sfx::OneUp);
        // Empty frame: no stomp, hero stays airborne (chain is not reset),
        // StompTimer decays one tick.
        w.enemyCount = 0;
        w.player.y = 100.0f;
        w.player.vy = 0.0f;
        w.player.onGround = false;
        w.debugStep(InputState{});
        if (i < 10) {
            total += expect[i];
            TEST_ASSERT_EQUAL_UINT32(total, w.score);
            TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(i + 1), w.stompChain);
            TEST_ASSERT_EQUAL_UINT8(livesBefore, w.lives);
            TEST_ASSERT_FALSE(oneUpSfx);
        } else {
            TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(livesBefore + 1), w.lives);
            TEST_ASSERT_EQUAL_UINT32(total, w.score);
            TEST_ASSERT_TRUE(hasOneUpPopup(w));
            TEST_ASSERT_TRUE(oneUpSfx);
        }
    }
}

void test_shell_stomp_chain_scores_and_one_up_bounce(void) {
    // Kicking an idle shell from the side on the ground awards 400 (SMB1
    // control 3 + StompChainCounter 0).
    {
        World k;
        k.newGame();
        k.enemyCount = 1;
        Enemy& ks = k.enemies[0];
        ks = Enemy{};
        ks.type = EnemyType::Buzzy;
        ks.state = EnemyState::ShellIdle;
        ks.spawned = true;
        ks.w = 14;
        ks.h = 14;
        ks.x = 100.0f;
        ks.y = 13.0f * 16.0f - 14.0f;
        ks.dir = -1;
        k.player.x = ks.x - 6.0f;
        k.player.y = 13.0f * 16.0f - static_cast<float>(k.player.height);
        k.player.vy = 0.0f;
        k.player.onGround = true;
        k.debugStep(InputState{});
        TEST_ASSERT_TRUE(ks.state == EnemyState::ShellMoving);
        TEST_ASSERT_EQUAL_UINT32(400, k.score);
        TEST_ASSERT_EQUAL_UINT8(0, k.stompChain);
    }

    // Bouncing on the shell without touching the ground alternates kick
    // points (idle shell: control 3 + chain) and stomp points (moving shell:
    // HandleStompedShellE). Each stomp is followed by an empty frame so
    // StompTimer decays as in a normal bounce rhythm:
    // 400,100,500,200,800,400,1000,500,2000,800,4000,1000,5000,2000,8000,
    // 4000,1-UP,5000 -> lives 4, score 35700, chain 9.
    const uint16_t expect[18] = {
        400, 100, 500, 200, 800, 400, 1000, 500, 2000,
        800, 4000, 1000, 5000, 2000, 8000, 4000, 0, 5000};
    World w;
    w.newGame();
    w.enemyCount = 1;
    Enemy& s = w.enemies[0];
    s = Enemy{};
    s.type = EnemyType::Buzzy;
    s.state = EnemyState::ShellIdle;
    s.spawned = true;
    s.w = 14;
    s.h = 14;
    s.x = 100.0f;
    s.y = 13.0f * 16.0f - 14.0f;
    s.dir = -1;
    uint32_t total = 0;
    for (int i = 0; i < 18; ++i) {
        w.player.x = s.x;
        w.player.y = s.y - static_cast<float>(w.player.height) + 8.0f;
        w.player.vy = 1.0f;
        w.player.onGround = false;
        w.player.facingRight = true;
        w.debugStep(InputState{});
        const bool oneUpSfx = hasSfx(w, Sfx::OneUp);
        total += expect[i];
        TEST_ASSERT_EQUAL_UINT32(total, w.score);
        TEST_ASSERT_TRUE(w.player.vy < 0.0f);
        TEST_ASSERT_FALSE(w.player.onGround);
        TEST_ASSERT_EQUAL_UINT8(i >= 16 ? 4 : 3, w.lives);
        TEST_ASSERT_EQUAL(i == 16, oneUpSfx);
        // Idle shell is kicked away / moving shell stops again, alternating.
        TEST_ASSERT_TRUE(s.state == ((i % 2 == 0) ? EnemyState::ShellMoving
                                                   : EnemyState::ShellIdle));
        // Empty frame: StompTimer decays, hero stays airborne (chain lives).
        w.player.y = 100.0f;
        w.player.vy = 0.0f;
        w.player.onGround = false;
        w.debugStep(InputState{});
    }
    TEST_ASSERT_EQUAL_UINT8(4, w.lives);
    TEST_ASSERT_EQUAL_UINT32(35700, w.score);
    TEST_ASSERT_EQUAL_UINT8(9, w.stompChain);
    TEST_ASSERT_TRUE(hasOneUpPopup(w));
}

void test_moving_shell_bounce_sfx_only_on_screen(void) {
    auto placeShellAtPipe28 = [](World& w) -> Enemy& {
        w.debugStartInLevel(LevelId::World11);
        w.enemyCount = 1;
        Enemy& s = w.enemies[0];
        s = Enemy{};
        s.type = EnemyType::Buzzy;
        s.state = EnemyState::ShellMoving;
        s.spawned = true;
        s.w = 14;
        s.h = 14;
        s.x = 28.0f * 16.0f - 14.0f - 2.0f;  // just left of the pipe at col 28
        s.y = 13.0f * 16.0f - 14.0f;
        s.dir = 1;
        s.vy = 0.0f;
        return s;
    };

    // On screen: the bounce plays Sfx::Bump and reverses the shell.
    World on;
    Enemy& onShell = placeShellAtPipe28(on);
    on.cameraX = 221.0f;
    on.teleportPlayerFeet(20.0f * 16.0f, 13.0f * 16.0f);
    on.player.onGround = true;
    on.debugStep(InputState{});
    TEST_ASSERT_EQUAL_INT(-1, onShell.dir);
    TEST_ASSERT_TRUE(hasSfx(on, Sfx::Bump));

    // Off screen but still inside the SMB1 72 px offscreen margin (the shell
    // is 12 px right of the screen edge, so it is not erased yet): the bounce
    // is silent.
    World off;
    Enemy& offShell = placeShellAtPipe28(off);
    off.cameraX = 180.0f;
    off.teleportPlayerFeet(200.0f, 13.0f * 16.0f);
    off.player.onGround = true;
    off.debugStep(InputState{});
    TEST_ASSERT_TRUE(offShell.state == EnemyState::ShellMoving);
    TEST_ASSERT_EQUAL_INT(-1, offShell.dir);
    TEST_ASSERT_FALSE(hasSfx(off, Sfx::Bump));
}

void test_offscreen_bounds_erase_matches_smb1(void) {
    auto makeEnemy = [](World& w, EnemyType type, EnemyState state,
                        float x) -> Enemy& {
        w.debugStartInLevel(LevelId::World11);
        w.enemyCount = 1;
        Enemy& e = w.enemies[0];
        e = Enemy{};
        e.type = type;
        e.state = state;
        e.spawned = true;
        e.w = 14;
        e.h = 14;
        e.x = x;
        e.y = 13.0f * 16.0f - 14.0f;
        e.dir = 1;
        return e;
    };
    // Player to the right pins the camera at 900 (target below the camera,
    // which only scrolls forward).
    auto pinCamera = [](World& w) {
        w.cameraX = 900.0f;
        w.teleportPlayerFeet(950.0f, 13.0f * 16.0f);
        w.player.onGround = true;
    };

    // Normal enemy left margin: erase below cameraX - 72 (828), keep at 828.
    World l1;
    Enemy& el1 = makeEnemy(l1, EnemyType::Buzzy, EnemyState::ShellIdle, 828.0f);
    pinCamera(l1);
    l1.debugStep(InputState{});
    TEST_ASSERT_TRUE(el1.state == EnemyState::ShellIdle);
    World l2;
    Enemy& el2 = makeEnemy(l2, EnemyType::Buzzy, EnemyState::ShellIdle, 827.0f);
    pinCamera(l2);
    l2.debugStep(InputState{});
    TEST_ASSERT_TRUE(el2.state == EnemyState::Dead);

    // Right margin: erase at cameraX + 240 + 72 (1212), keep at 1211.
    World r1;
    Enemy& er1 = makeEnemy(r1, EnemyType::Buzzy, EnemyState::ShellIdle, 1211.0f);
    pinCamera(r1);
    r1.debugStep(InputState{});
    TEST_ASSERT_TRUE(er1.state == EnemyState::ShellIdle);
    World r2;
    Enemy& er2 = makeEnemy(r2, EnemyType::Buzzy, EnemyState::ShellIdle, 1212.0f);
    pinCamera(r2);
    r2.debugStep(InputState{});
    TEST_ASSERT_TRUE(er2.state == EnemyState::Dead);

    // The reported case: a moving shell left far behind is erased instead of
    // bouncing between pipes and coming back.
    World back;
    Enemy& eb = makeEnemy(back, EnemyType::Buzzy, EnemyState::ShellMoving, 432.0f);
    pinCamera(back);
    back.debugStep(InputState{});
    TEST_ASSERT_TRUE(eb.state == EnemyState::Dead);

    // Hammer Bro and Piranha Plant use the narrower 16 px left margin.
    World p1;
    Enemy& ep1 = makeEnemy(p1, EnemyType::PiranhaPlant, EnemyState::Piranha, 884.0f);
    ep1.w = 16;
    ep1.h = 24;
    ep1.dir = 0;
    pinCamera(p1);
    p1.debugStep(InputState{});
    TEST_ASSERT_TRUE(ep1.state == EnemyState::Piranha);
    World p2;
    Enemy& ep2 = makeEnemy(p2, EnemyType::PiranhaPlant, EnemyState::Piranha, 883.0f);
    ep2.w = 16;
    ep2.h = 24;
    ep2.dir = 0;
    pinCamera(p2);
    p2.debugStep(InputState{});
    TEST_ASSERT_TRUE(ep2.state == EnemyState::Dead);

    // Piranha Plant and the Spiny egg are exempt on the right side.
    World pr;
    Enemy& epr = makeEnemy(pr, EnemyType::PiranhaPlant, EnemyState::Piranha, 1300.0f);
    epr.w = 16;
    epr.h = 24;
    epr.dir = 0;
    pinCamera(pr);
    pr.debugStep(InputState{});
    TEST_ASSERT_TRUE(epr.state == EnemyState::Piranha);

    World sp;
    Enemy& esp = makeEnemy(sp, EnemyType::Spiny, EnemyState::Walk, 1300.0f);
    esp.spinyEgg = true;
    esp.y = 100.0f;
    esp.vy = 0.0f;
    pinCamera(sp);
    sp.debugStep(InputState{});
    TEST_ASSERT_TRUE(esp.state == EnemyState::Walk);
    TEST_ASSERT_TRUE(esp.spinyEgg);

    // Flying Cheep-cheeps (dry-room arc) are exempt from the horizontal check.
    World fc;
    Enemy& efc = makeEnemy(fc, EnemyType::CheepRed, EnemyState::Walk, 700.0f);
    efc.y = 100.0f;
    efc.vy = 0.0f;
    pinCamera(fc);
    fc.debugStep(InputState{});
    TEST_ASSERT_TRUE(efc.state == EnemyState::Walk);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_new_game_state);
    RUN_TEST(test_map_solidity_queries);
    RUN_TEST(test_question_coin_block_bump);
    RUN_TEST(test_small_bumps_brick_big_breaks_brick);
    RUN_TEST(test_broken_brick_does_not_swallow_corner_bump);
    RUN_TEST(test_powerup_block_spawns_mushroom_and_grows);
    RUN_TEST(test_powerup_block_gives_fire_flower_when_big);
    RUN_TEST(test_hidden_one_up_block);
    RUN_TEST(test_ten_coin_brick);
    RUN_TEST(test_star_brick_releases_starman_and_invincibility);
    RUN_TEST(test_world11_block_contents_match_original);
    RUN_TEST(test_world11_enemy_table_matches_original);
    RUN_TEST(test_bonus_room_bricks_are_blocks);
    RUN_TEST(test_clear_fireworks_follow_timer_digit);
    RUN_TEST(test_goomba_stomp_bounces_and_scores);
    RUN_TEST(test_side_hit_kills_small_and_shrinks_big);
    RUN_TEST(test_death_costs_a_life_and_respawns);
    RUN_TEST(test_koopa_stomp_to_shell_kick_and_shell_kills);
    RUN_TEST(test_pipe_warp_to_bonus_and_back);
    RUN_TEST(test_flagpole_slide_walk_and_clear_bonus);
    RUN_TEST(test_level_timer_counts_down);
    RUN_TEST(test_player_animation_distance_tracks_ground_travel);
    RUN_TEST(test_enemy_activates_as_camera_approaches);
    RUN_TEST(test_goomba_patrols_and_reverses_on_wall);
    RUN_TEST(test_world12_start_pipe_a_to_underground);
    RUN_TEST(test_world12_intro_is_autonomous);
    RUN_TEST(test_world12_pipe_b_coin_room_and_pipe_c_back);
    RUN_TEST(test_world12_pipe_d_to_end_flagpole_and_world13_card);
    RUN_TEST(test_world13_layout_blocks_and_coins);
    RUN_TEST(test_world13_enemy_table_matches_original);
    RUN_TEST(test_world13_platforms_move_and_wrap);
    RUN_TEST(test_world13_checkpoint_flagpole_and_world14_card);
    RUN_TEST(test_world14_layout_blocks_and_hazards);
    RUN_TEST(test_world14_hidden_coin_blocks);
    RUN_TEST(test_world14_lift_moves_wraps_and_carries);
    RUN_TEST(test_world12_moving_platforms_move_and_carry);
    RUN_TEST(test_world12_brick_break_marks_revision);
    RUN_TEST(test_world12_block_contents_match_original);
    RUN_TEST(test_world12_item_bricks_release_items_and_never_break);
    RUN_TEST(test_world12_enemy_table_matches_original);
    RUN_TEST(test_world12_red_koopa_turns_at_ledge);
    RUN_TEST(test_world12_piranha_plant_cycle_and_pipe_rule);
    RUN_TEST(test_world12_piranha_plant_hurts_and_dies_to_fireball_or_star);
    RUN_TEST(test_title_flow_game_over_and_continue);
    RUN_TEST(test_checkpoint_respawn_after_halfway);
    RUN_TEST(test_athletic_platform_kinds);
    RUN_TEST(test_paratroopas_hop_hover_and_lose_wings);
    RUN_TEST(test_trampoline_bounce_and_high_bounce);
    RUN_TEST(test_castle_lava_kills_like_a_pit);
    RUN_TEST(test_firebar_spins_and_hurts);
    RUN_TEST(test_podoboo_leaps_from_lava_and_hurts);
    RUN_TEST(test_bowser_flame_travels_left_and_hurts);
    RUN_TEST(test_bowser_boss_patrol_jump_and_breath);
    RUN_TEST(test_bowser_fireballs_fake_and_real_boss);
    RUN_TEST(test_axe_bridge_collapse_and_boss_defeat);
    RUN_TEST(test_boss_hammers_and_world_rules);
    RUN_TEST(test_castle_clear_message_then_next_level);
    RUN_TEST(test_world14_retainer_advances_to_world21);
    RUN_TEST(test_world14_flame_stream_and_boss_gate);
    RUN_TEST(test_princess_ending_unlocks_hard_mode_world_select);
    RUN_TEST(test_underwater_swim_stroke_and_buoyancy);
    RUN_TEST(test_underwater_no_stomp);
    RUN_TEST(test_water_current_weakens_swim_and_pulls);
    RUN_TEST(test_coral_reef_is_solid);
    RUN_TEST(test_cheep_red_leaps_from_below_screen);
    RUN_TEST(test_cheep_swimmers_and_blooper);
    RUN_TEST(test_buzzy_beetle_shell_and_fire_immunity);
    RUN_TEST(test_hard_mode_goombas_speed_and_narrow_lifts);
    RUN_TEST(test_hammer_bro_hop_throw_and_hammer_rules);
    RUN_TEST(test_hammer_bro_pair_stomp_and_hard_mode);
    RUN_TEST(test_lakitu_follows_drops_eggs_and_respawns);
    RUN_TEST(test_spiny_egg_hatches_and_spiny_rules);
    RUN_TEST(test_cannon_fires_bullet_bill_and_breaks_off_near_hero);
    RUN_TEST(test_bullet_bill_fireball_immunity_stomp_and_despawn);
    RUN_TEST(test_vine_block_grows_beanstalk_and_climbs_to_coin_heaven);
    RUN_TEST(test_vine_edge_cases_and_world12_coin_heaven);
    RUN_TEST(test_single_active_item_replaces_previous);
    RUN_TEST(test_item_release_direction_always_right);
    RUN_TEST(test_smb1_player_and_enemy_hurtboxes);
    RUN_TEST(test_enemy_scoring_table_for_fireball_block_and_star);
    RUN_TEST(test_stomp_chain_and_shell_bulldozer_chain);
    RUN_TEST(test_hurry_up_threshold_and_time_up_kills_big_hero);
    RUN_TEST(test_pause_toggles_with_start_and_freezes_world);
    RUN_TEST(test_level_spawns_are_clear);
    RUN_TEST(test_big_crouch_slide_under_low_ceiling);
    RUN_TEST(test_world21_layout_blocks_and_coins);
    RUN_TEST(test_world21_enemy_table_matches_original);
    RUN_TEST(test_world21_warps_underground_and_return_pipe);
    RUN_TEST(test_world21_beanstalk_cloud_heaven_lift_and_exit);
    RUN_TEST(test_world21_checkpoint_respawn);
    RUN_TEST(test_world21_flagpole_clear_advances_to_world22);
    RUN_TEST(test_world22_layout_rooms_terrain_enemies_and_coins);
    RUN_TEST(test_world22_intro_water_exit_and_flagpole);
    RUN_TEST(test_world22_checkpoint_ending_respawn_and_hole_death);
    RUN_TEST(test_world22_water_cheep_frenzy);
    RUN_TEST(test_world23_layout_room_terrain_blocks_and_coins);
    RUN_TEST(test_world23_airborne_cheep_frenzy_stop_and_reset);
    RUN_TEST(test_world23_checkpoint_flagpole_and_world24_card);
    RUN_TEST(test_world24_layout_blocks_and_hazards);
    RUN_TEST(test_world24_lifts_move_wrap_and_carry);
    RUN_TEST(test_world24_flame_stream_boss_axe_and_title_flow);
    RUN_TEST(test_world31_layout_blocks_and_rooms);
    RUN_TEST(test_world31_warps_beanstalk_and_checkpoint);
    RUN_TEST(test_world31_flagpole_advances_to_world32);
    RUN_TEST(test_world32_layout_enemies_and_flow);
    RUN_TEST(test_world33_layout_enemies_and_platforms);
    RUN_TEST(test_world34_layout_hazards_and_boss_flow);
    RUN_TEST(test_world41_layout_blocks_and_warps);
    RUN_TEST(test_world42_layout_rooms_warps_and_enemies);
    RUN_TEST(test_world43_layout_enemies_and_platforms);
    RUN_TEST(test_world44_layout_loops_and_boss_flow);
    RUN_TEST(test_world51_layout_blocks_and_warps);
    RUN_TEST(test_world51_hidden_one_up_and_checkpoint_flagpole);
    RUN_TEST(test_world52_layout_rooms_blocks_and_warps);
    RUN_TEST(test_world52_vine_coin_heaven_exit);
    RUN_TEST(test_world52_water_frenzy_and_lift_carry);
    RUN_TEST(test_world53_layout_blocks_and_coins);
    RUN_TEST(test_world53_enemies_and_two_tile_lifts);
    RUN_TEST(test_world53_bullet_bill_frenzy);
    RUN_TEST(test_world53_checkpoint_flagpole_and_world54_card);
    RUN_TEST(test_world54_layout_blocks_and_hazards);
    RUN_TEST(test_world54_lifts_move_wrap_and_carry);
    RUN_TEST(test_world54_secondary_hard_flame_params);
    RUN_TEST(test_world54_boss_axe_and_world61_card_keeping_power);
    RUN_TEST(test_world5_world_select_launches_world51);
    RUN_TEST(test_world6_progression_ids_and_capacities);
    RUN_TEST(test_world61_layout_blocks_and_coins);
    RUN_TEST(test_world61_enemies_lakitu_stop_and_checkpoint_flagpole);
    RUN_TEST(test_world62_layout_blocks_and_enemies);
    RUN_TEST(test_world62_rooms_warps_platforms_and_coin_heaven);
    RUN_TEST(test_world62_secondary_hard_blooper_and_frenzy_caps);
    RUN_TEST(test_world63_layout_blocks_and_platforms);
    RUN_TEST(test_world63_platform_motion_trampolines_and_frenzy);
    RUN_TEST(test_world63_checkpoint_flagpole_and_world64_card);
    RUN_TEST(test_world64_layout_blocks_and_hazards);
    RUN_TEST(test_world64_lift_hidden_blocks_and_lava);
    RUN_TEST(test_world64_boss_hammers_and_secondary_flame_params);
    RUN_TEST(test_world64_axe_retainer_and_world71_card);
    RUN_TEST(test_world6_world_select_launches_world61);
    RUN_TEST(test_world7_progression_ids_and_capacities);
    RUN_TEST(test_world71_layout_blocks_and_coins);
    RUN_TEST(test_world71_rooms_warps_trampoline_and_enemies);
    RUN_TEST(test_world72_layout_rooms_warps_and_secondary_hard);
    RUN_TEST(test_world72_intro_water_exit_frenzy_and_checkpoint);
    RUN_TEST(test_world73_layout_blocks_coins_and_solids);
    RUN_TEST(test_world73_frenzy_checkpoint_and_flying_paratroopa);
    RUN_TEST(test_world74_layout_terrain_and_hazards);
    RUN_TEST(test_world74_flimsy_lifts_firebar_and_secondary_flame);
    RUN_TEST(test_world74_grouped_loop_tally);
    RUN_TEST(test_world7_flying_green_paratroopa_behaviour);
    RUN_TEST(test_world7_progression_flags_and_cards);
    RUN_TEST(test_world7_world_select_and_retainer_title_reset);
    RUN_TEST(test_world8_secondary_hard_cannon_and_hammer_timers);
    RUN_TEST(test_world8_progression_ids_and_capacities);
    RUN_TEST(test_world8_progression_cards_world_select_and_ending);
    RUN_TEST(test_world81_layout_blocks_and_coins);
    RUN_TEST(test_world81_rooms_warps_and_enemies);
    RUN_TEST(test_world82_layout_blocks_coins_enemies_and_warps);
    RUN_TEST(test_world83_layout_blocks_enemies_and_cannons);
    RUN_TEST(test_world84_layout_rooms_tables_and_solids);
    RUN_TEST(test_world84_loops_reload_platforms_and_forward_pipes);
    RUN_TEST(test_world84_lift_over_lava_survival_and_step_off_kills);
    RUN_TEST(test_world84_water_death_respawns_on_pipe_b);
    RUN_TEST(test_world84_flying_frenzy_flame_stream_and_boss_wake);
    RUN_TEST(test_debug_invincible_blocks_hurt_and_toggles_with_select);
    RUN_TEST(test_debug_lives_override_survives_resets_and_death);
    RUN_TEST(test_stomp_sequence_uses_smb1_floatey_table);
    RUN_TEST(test_shell_stomp_chain_scores_and_one_up_bounce);
    RUN_TEST(test_moving_shell_bounce_sfx_only_on_screen);
    RUN_TEST(test_offscreen_bounds_erase_matches_smb1);
    return UNITY_END();
}
