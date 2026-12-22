// Host suite: World 1-1 rules (map, blocks, items, enemies, progression).
#include <unity.h>

#include <cmath>

#include "generated/level_data.h"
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
    TEST_ASSERT_TRUE(w.level == LevelId::Overworld);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 34.0f, w.player.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
                             static_cast<float>(superpixelroot::level_data::kGroundY),
                             w.player.y + static_cast<float>(w.player.height));
    TEST_ASSERT_EQUAL_INT(44, w.blockCount);      // 13 ? + 30 bricks + hidden 1-Up
    TEST_ASSERT_EQUAL_INT(15, w.enemyCount);      // 14 Goombas + 1 Koopa
    TEST_ASSERT_EQUAL_INT(19, w.bonusCoinCount);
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
    TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::QuestionPower);
    const int ci = w.findBlock(22, 5);
    TEST_ASSERT_TRUE(ci >= 0);
    TEST_ASSERT_TRUE(w.blocks[ci].kind == BlockKind::QuestionCoin);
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
    w.bumpBlockAt(16, 9);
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
    const int bi = w.findBlock(100, 9);
    TEST_ASSERT_TRUE(bi >= 0);
    TEST_ASSERT_TRUE(w.blocks[bi].kind == BlockKind::TenCoinBrick);
    for (int i = 0; i < 10; ++i) {
        w.bumpBlockAt(100, 9);
    }
    TEST_ASSERT_EQUAL_UINT16(10, w.coinsCollected);
    TEST_ASSERT_EQUAL_UINT32(2000, w.score);
    TEST_ASSERT_EQUAL_UINT8(0, w.blocks[bi].coinsLeft);
    TEST_ASSERT_TRUE(w.blocks[bi].state == BlockState::Used);
    w.bumpBlockAt(100, 9);
    TEST_ASSERT_EQUAL_UINT16(10, w.coinsCollected);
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
    TEST_ASSERT_TRUE(w.level == LevelId::Bonus);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_TRUE(w.levelRevision != rev0);
    TEST_ASSERT_TRUE(w.musicCue == MusicCue::Underground);
    TEST_ASSERT_EQUAL_INT(19, w.bonusCoinCount);

    // Collect a bonus coin.
    const Coin& c = w.bonusCoins[0];
    w.teleportPlayerFeet(static_cast<float>(c.tx) * 16.0f, 13.0f * 16.0f);
    w.player.y = static_cast<float>(c.ty) * 16.0f + 2.0f;
    w.debugStep(InputState{});
    TEST_ASSERT_TRUE(w.bonusCoins[0].collected);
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
    TEST_ASSERT_TRUE(w.level == LevelId::Overworld);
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

    // Start begins a fresh game after a clear.
    InputState start;
    start.start = true;
    w.debugStep(start);
    TEST_ASSERT_TRUE(w.phase == Phase::Playing);
    TEST_ASSERT_EQUAL_UINT32(0, w.score);
    TEST_ASSERT_EQUAL_UINT8(3, w.lives);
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
    RUN_TEST(test_goomba_stomp_bounces_and_scores);
    RUN_TEST(test_side_hit_kills_small_and_shrinks_big);
    RUN_TEST(test_death_costs_a_life_and_respawns);
    RUN_TEST(test_koopa_stomp_to_shell_kick_and_shell_kills);
    RUN_TEST(test_pipe_warp_to_bonus_and_back);
    RUN_TEST(test_flagpole_slide_walk_and_clear_bonus);
    RUN_TEST(test_level_timer_counts_down);
    RUN_TEST(test_enemy_activates_as_camera_approaches);
    RUN_TEST(test_goomba_patrols_and_reverses_on_wall);
    return UNITY_END();
}
