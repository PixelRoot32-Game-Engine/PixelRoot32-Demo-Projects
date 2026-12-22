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
    w.player.y = g.y - static_cast<float>(w.player.height) + 3.0f;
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
    w.player.y = k.y - static_cast<float>(w.player.height) + 4.0f;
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

    // Start advances to the next level (World 1-2) keeping the run state.
    InputState start;
    start.start = true;
    w.debugStep(start);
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
    TEST_ASSERT_EQUAL_INT(33, w.coinCount);       // 17 underground + 16 coin room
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
    TEST_ASSERT_EQUAL_INT(230, w.blockCount);     // 5 ? + 225 bricks
    TEST_ASSERT_EQUAL_INT(19, w.enemyCount);
    TEST_ASSERT_TRUE(w.platformCount == 4);
    TEST_ASSERT_TRUE(w.player.y < 0.0f);          // falling in from the ceiling gap
}

void test_world12_pipe_b_coin_room_and_pipe_c_back(void) {
    World w;
    w.debugStartInRoom(LevelId::World12, 1);
    TEST_ASSERT_EQUAL_UINT8(1, w.room);
    TEST_ASSERT_EQUAL_INT(230, w.blockCount);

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
    TEST_ASSERT_EQUAL_INT(0, w.blockCount);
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
    TEST_ASSERT_EQUAL_INT(230, w.blockCount);     // underground blocks restored
    TEST_ASSERT_TRUE(w.coins[underCoin].collected);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.0f * 16.0f,
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 116.0f * 16.0f,
                             w.player.x + static_cast<float>(w.player.width) * 0.5f);
}

void test_world12_pipe_d_to_end_flagpole_and_new_game(void) {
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

    // Start after the last level begins a fresh game on 1-1.
    InputState start;
    start.start = true;
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.level == LevelId::World11);
    TEST_ASSERT_EQUAL_UINT8(0, w.room);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT32(0, w.score);
    TEST_ASSERT_EQUAL_UINT8(3, w.lives);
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

    // The middle ? block of the 5-block row is the power-up.
    const int qi = w.findBlock(12, 9);
    TEST_ASSERT_TRUE(qi >= 0);
    TEST_ASSERT_TRUE(w.blocks[qi].kind == BlockKind::QuestionPower);
    const int ci = w.findBlock(10, 9);
    TEST_ASSERT_TRUE(ci >= 0);
    TEST_ASSERT_TRUE(w.blocks[ci].kind == BlockKind::QuestionCoin);
}

void test_level_spawns_are_clear(void) {
    // Regression guard (World 1-2 spawned inside the castle doorway at col 2,
    // walled in on both sides): every level's start spawn must have a free
    // body column for small and big hero, free cells to the right, and solid
    // ground under the feet. (Walking from the spawn is an engine-driven path
    // covered by the bench `walk --level 1-2` / `walk --level 1-1` runs.)
    const LevelId levels[] = {LevelId::World11, LevelId::World12};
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

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_new_game_state);
    RUN_TEST(test_map_solidity_queries);
    RUN_TEST(test_question_coin_block_bump);
    RUN_TEST(test_small_bumps_brick_big_breaks_brick);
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
    RUN_TEST(test_enemy_activates_as_camera_approaches);
    RUN_TEST(test_goomba_patrols_and_reverses_on_wall);
    RUN_TEST(test_world12_start_pipe_a_to_underground);
    RUN_TEST(test_world12_pipe_b_coin_room_and_pipe_c_back);
    RUN_TEST(test_world12_pipe_d_to_end_flagpole_and_new_game);
    RUN_TEST(test_world12_moving_platforms_move_and_carry);
    RUN_TEST(test_world12_brick_break_marks_revision);
    RUN_TEST(test_level_spawns_are_clear);
    RUN_TEST(test_big_crouch_slide_under_low_ceiling);
    return UNITY_END();
}
