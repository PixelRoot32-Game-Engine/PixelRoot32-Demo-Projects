#include "rules/World.h"

#include <cmath>
#include <cstring>

#include "assets/level_data.h"

namespace superpixelroot::rules {

namespace {

constexpr float kGoombaSpeed = 0.5f;
constexpr float kKoopaSpeed = 0.5f;
constexpr float kShellSpeed = 3.0f;
constexpr float kItemSpeed = 0.5f;
constexpr float kEnemyGravity = 0.4375f;
constexpr float kEnemyMaxFall = 4.0f;
constexpr float kFireballSpeed = 2.5f;
constexpr float kFireballBounce = 2.0f;
constexpr float kFireballGravity = 0.4f;
constexpr float kFlagSlideSpeed = 2.0f;
constexpr float kFlagWalkSpeed = 1.2f;

constexpr int kGoombaW = 14;
constexpr int kGoombaH = 14;
constexpr int kKoopaW = 14;
constexpr int kKoopaH = 24;
constexpr int kShellH = 14;

// Overworld pipe that warps down into the bonus room (tile 57, top row 9).
constexpr float kBonusPipeLeft = 57.0f * 16.0f;
constexpr float kBonusPipeRight = 59.0f * 16.0f;
constexpr float kBonusPipeTop = 9.0f * 16.0f;
// Bonus room exit pipe mouth (left edge of the pipe at col 13, rows 11..12).
constexpr float kBonusExitX = 13.0f * 16.0f;
constexpr float kBonusExitTop = 11.0f * 16.0f;
// Overworld pipe that returns the player (tile 163, top row 11).
constexpr float kReturnPipeCenterX = 164.0f * 16.0f;
constexpr float kReturnPipeTop = 11.0f * 16.0f;

constexpr int kWorldPixelsW = 211 * 16;
// 240x240 canvas: the camera viewport is 240 px wide. The anchor keeps the
// player 16 px left of screen center, as on the NES (128 - 16 = 112 there).
constexpr int kScreenW = 240;
constexpr float kCameraAnchor = static_cast<float>(kScreenW) * 0.5f - 16.0f;

bool aabb(float ax, float ay, int aw, int ah, float bx, float by, int bw, int bh) {
    return ax < bx + static_cast<float>(bw) && ax + static_cast<float>(aw) > bx &&
           ay < by + static_cast<float>(bh) && ay + static_cast<float>(ah) > by;
}

}  // namespace

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------

void World::buildBlocks() {
    blockCount = 0;
    for (const auto& q : level_data::kQuestionBlocks) {
        if (blockCount >= kMaxBlocks) break;
        Block b;
        b.kind = (q.kind == 1) ? BlockKind::QuestionPower : BlockKind::QuestionCoin;
        b.state = BlockState::Active;
        b.tx = q.x;
        b.ty = q.y;
        blocks[blockCount++] = b;
    }
    for (const auto& br : level_data::kBricks) {
        if (blockCount >= kMaxBlocks) break;
        Block b;
        if (br.kind == 2) {
            b.kind = BlockKind::TenCoinBrick;
            b.coinsLeft = 10;
        } else {
            b.kind = BlockKind::Brick;
        }
        b.state = BlockState::Active;
        b.tx = br.x;
        b.ty = br.y;
        blocks[blockCount++] = b;
    }
    if (blockCount < kMaxBlocks) {
        Block h;
        h.kind = BlockKind::HiddenOneUp;
        h.state = BlockState::Active;
        h.tx = level_data::kHiddenOneUp.x;
        h.ty = level_data::kHiddenOneUp.y;
        blocks[blockCount++] = h;
    }
}

void World::buildEnemies() {
    enemyCount = 0;
    for (const auto& ed : level_data::kEnemies) {
        if (enemyCount >= kMaxEnemies) break;
        Enemy e;
        e.type = (ed.type == 1) ? EnemyType::Koopa : EnemyType::Goomba;
        e.state = EnemyState::Inactive;
        e.spawnX = ed.x;
        e.spawnFeetRow = ed.y;
        e.spawned = false;
        e.dir = -1;
        e.w = kGoombaW;
        e.h = (e.type == EnemyType::Koopa) ? kKoopaH : kGoombaH;
        e.x = static_cast<float>(ed.x) * 16.0f + 1.0f;
        e.y = static_cast<float>(ed.y) * 16.0f - static_cast<float>(e.h);
        enemies[enemyCount++] = e;
    }
    for (int i = enemyCount; i < kMaxEnemies; ++i) {
        enemies[i] = Enemy{};
    }
}

void World::enterOverworldStart(bool resetBonusCoins) {
    level = LevelId::Overworld;
    ++levelRevision;

    baseSolid_ = level_data::kWorldSolid;
    mapW_ = level_data::kWorldWidth;
    mapH_ = level_data::kWorldHeight;
    baseW_ = mapW_;
    baseH_ = mapH_;

    buildBlocks();
    buildEnemies();

    for (auto& it : items) it = Item{};
    for (auto& f : fireballs) f = Fireball{};
    for (auto& p : popups) p = Popup{};
    for (auto& d : debris) d = Debris{};

    if (resetBonusCoins || bonusCoinCount == 0) {
        bonusCoinCount = level_data::kBonusCoinCount;
        if (bonusCoinCount > kMaxCoins) bonusCoinCount = kMaxCoins;
        for (int i = 0; i < bonusCoinCount; ++i) {
            bonusCoins[i].tx = level_data::kBonusCoins[i].x;
            bonusCoins[i].ty = level_data::kBonusCoins[i].y;
            bonusCoins[i].collected = false;
        }
    }

    cameraX = 0.0f;
    savedCameraX_ = 0.0f;
    stompChain = 0;
    flagGrabbed_ = false;
    ceilingHit_ = false;
    timeTick_ = 0;

    player.width = kPlayerWidth;
    player.height = player.big ? kPlayerBigHeight : kPlayerSmallHeight;
    player.x = static_cast<float>(level_data::kStartTileX) * 16.0f + 2.0f;
    player.y = static_cast<float>(level_data::kStartFeetY) - static_cast<float>(player.height);
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.onGround = false;
    player.crouching = false;
    player.skidding = false;
    player.facingRight = true;
    player.invulnerable = false;
    player.invulnTimer = 0;
    player.visible = true;
    player.animTicks = 0;

    phase = Phase::Playing;
    phaseTimer = 0;
}

void World::newGame() {
    lives = 3;
    score = 0;
    coinsCollected = 0;
    timeLeft = kInitialTime;
    player = PlayerState{};
    prevJump_ = false;
    prevRun_ = false;
    prevStart_ = false;
    for (auto& it : items) it = Item{};
    for (auto& f : fireballs) f = Fireball{};
    for (auto& p : popups) p = Popup{};
    for (auto& d : debris) d = Debris{};
    enterOverworldStart(true);
    musicCue = MusicCue::Overworld;
}

void World::enterBonusRoom() {
    savedBlockCount_ = blockCount;
    for (int i = 0; i < blockCount; ++i) savedBlocks_[i] = blocks[i];
    savedEnemyCount_ = enemyCount;
    for (int i = 0; i < enemyCount; ++i) savedEnemies_[i] = enemies[i];
    savedCameraX_ = cameraX;

    level = LevelId::Bonus;
    ++levelRevision;

    baseSolid_ = level_data::kBonusSolid;
    mapW_ = level_data::kBonusWidth;
    mapH_ = level_data::kBonusHeight;
    baseW_ = mapW_;
    baseH_ = mapH_;

    blockCount = 0;
    enemyCount = 0;
    for (auto& it : items) it = Item{};
    for (auto& f : fireballs) f = Fireball{};
    for (auto& p : popups) p = Popup{};
    for (auto& d : debris) d = Debris{};

    if (bonusCoinCount == 0) {
        bonusCoinCount = level_data::kBonusCoinCount;
        for (int i = 0; i < bonusCoinCount && i < kMaxCoins; ++i) {
            bonusCoins[i].tx = level_data::kBonusCoins[i].x;
            bonusCoins[i].ty = level_data::kBonusCoins[i].y;
            bonusCoins[i].collected = false;
        }
    }

    // Fall in through the open shaft at the top-left of the room.
    player.x = 2.0f * 16.0f + 2.0f;
    player.y = -static_cast<float>(player.height);
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.onGround = false;
    player.crouching = false;
    player.skidding = false;
    player.facingRight = true;
    player.visible = true;

    cameraX = 0.0f;
    phase = Phase::Playing;
    phaseTimer = 0;
    flagGrabbed_ = false;
    ceilingHit_ = false;
    musicCue = MusicCue::Underground;
}

void World::returnToOverworld() {
    level = LevelId::Overworld;
    ++levelRevision;

    baseSolid_ = level_data::kWorldSolid;
    mapW_ = level_data::kWorldWidth;
    mapH_ = level_data::kWorldHeight;
    baseW_ = mapW_;
    baseH_ = mapH_;

    blockCount = savedBlockCount_;
    for (int i = 0; i < savedBlockCount_; ++i) blocks[i] = savedBlocks_[i];
    enemyCount = savedEnemyCount_;
    for (int i = 0; i < savedEnemyCount_; ++i) enemies[i] = savedEnemies_[i];

    for (auto& it : items) it = Item{};
    for (auto& f : fireballs) f = Fireball{};
    for (auto& p : popups) p = Popup{};
    for (auto& d : debris) d = Debris{};

    // Emerge standing on top of the exit pipe (tile 163, top row 11).
    player.x = kReturnPipeCenterX - static_cast<float>(player.width) * 0.5f;
    player.y = kReturnPipeTop - static_cast<float>(player.height);
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.onGround = false;
    player.crouching = false;
    player.skidding = false;
    player.facingRight = true;
    player.visible = true;

    float target = player.x + static_cast<float>(player.width) * 0.5f - kCameraAnchor;
    const float maxCam = static_cast<float>(kWorldPixelsW - kScreenW);
    if (target < 0.0f) target = 0.0f;
    if (target > maxCam) target = maxCam;
    cameraX = target;
    savedCameraX_ = cameraX;

    phase = Phase::Playing;
    phaseTimer = 0;
    flagGrabbed_ = false;
    ceilingHit_ = false;
    musicCue = MusicCue::Overworld;
}

// ---------------------------------------------------------------------------
// Queries / helpers
// ---------------------------------------------------------------------------

bool World::isCellSolid(int tx, int ty) const {
    if (tx < 0 || tx >= mapW_) return true;
    if (ty < 0) return false;
    if (ty >= mapH_) return false;
    int bi = findBlock(tx, ty);
    if (bi >= 0) {
        return blocks[bi].state != BlockState::Broken;
    }
    return baseSolid_[ty * baseW_ + tx] != 0;
}

int World::findBlock(int tx, int ty) const {
    for (int i = 0; i < blockCount; ++i) {
        if (blocks[i].tx == tx && blocks[i].ty == ty) return i;
    }
    return -1;
}

bool World::overlapPlayer(float x, float y, int w, int h) const {
    return aabb(player.x, player.y, player.width, player.height, x, y, w, h);
}

void World::teleportPlayerFeet(float x, float feetY) {
    player.x = x;
    player.y = feetY - static_cast<float>(player.height);
    player.vx = 0.0f;
    player.vy = 0.0f;
}

void World::debugStartInBonusRoom() {
    newGame();
    enterBonusRoom();
}

// ---------------------------------------------------------------------------
// Events / score
// ---------------------------------------------------------------------------

void World::emitSfx(Sfx s) {
    if (sfxCount < kMaxSfxEvents) {
        sfxEvents[sfxCount++] = s;
    }
}

void World::addScore(uint16_t v) {
    score += v;
}

void World::addPopup(float x, float y, uint16_t value, bool oneUp) {
    for (auto& p : popups) {
        if (!p.active) {
            p.active = true;
            p.x = x;
            p.y = y;
            p.value = value;
            p.timer = 0;
            p.oneUp = oneUp;
            return;
        }
    }
}

void World::addScorePopup(uint16_t v, float x, float y) {
    addScore(v);
    addPopup(x, y, v, false);
}

void World::addOneUpPopup(float x, float y) {
    addPopup(x, y, 0, true);
}

void World::addLife() {
    if (lives < 250) ++lives;
}

void World::addCoin() {
    ++coinsCollected;
    if (coinsCollected >= 100) {
        coinsCollected -= 100;
        addLife();
        emitSfx(Sfx::OneUp);
    }
}

// ---------------------------------------------------------------------------
// Blocks
// ---------------------------------------------------------------------------

void World::spawnDebris(float x, float y) {
    static const float vxs[4] = {-1.2f, 1.2f, -1.5f, 1.5f};
    static const float vys[4] = {-3.2f, -3.2f, -1.8f, -1.8f};
    int spawned = 0;
    for (auto& d : debris) {
        if (d.active) continue;
        d.active = true;
        d.x = x + (spawned % 2 == 0 ? -4.0f : 4.0f);
        d.y = y;
        d.vx = vxs[spawned];
        d.vy = vys[spawned];
        d.timer = 0;
        if (++spawned >= 4) return;
    }
}

void World::breakBrick(int blockIndex) {
    if (blockIndex < 0 || blockIndex >= blockCount) return;
    Block& b = blocks[blockIndex];
    if (b.state == BlockState::Broken) return;
    b.state = BlockState::Broken;
    b.bumpTimer = 0;
    spawnDebris(static_cast<float>(b.tx) * 16.0f + 8.0f,
                static_cast<float>(b.ty) * 16.0f + 8.0f);
    addScore(50);
    emitSfx(Sfx::BrickBreak);
}

void World::bumpEnemiesOnBlock(int tx, int ty) {
    const float top = static_cast<float>(ty) * 16.0f;
    const float left = static_cast<float>(tx) * 16.0f;
    const float right = left + 16.0f;
    for (int i = 0; i < enemyCount; ++i) {
        Enemy& e = enemies[i];
        if (e.state != EnemyState::Walk && e.state != EnemyState::ShellIdle) continue;
        const float feet = e.y + static_cast<float>(e.h);
        if (std::fabs(feet - top) <= 3.0f && e.x + static_cast<float>(e.w) > left && e.x < right) {
            e.state = EnemyState::Dead;
            addScorePopup(100, e.x + 7.0f, e.y);
        }
    }
}

void World::bumpBlockAt(int tx, int ty) {
    const int bi = findBlock(tx, ty);
    if (bi < 0) return;
    Block& b = blocks[bi];

    switch (b.kind) {
        case BlockKind::QuestionCoin:
            if (b.state == BlockState::Active) {
                b.state = BlockState::Used;
                b.bumpTimer = 8;
                addCoin();
                addScorePopup(200, static_cast<float>(tx) * 16.0f + 8.0f,
                              static_cast<float>(ty) * 16.0f);
                emitSfx(Sfx::Coin);
                bumpEnemiesOnBlock(tx, ty);
            } else {
                b.bumpTimer = 4;
                emitSfx(Sfx::Bump);
            }
            break;

        case BlockKind::QuestionPower:
            if (b.state == BlockState::Active) {
                b.state = BlockState::Used;
                b.bumpTimer = 8;
                spawnItem(player.big ? ItemType::FireFlower : ItemType::Mushroom, tx, ty);
                emitSfx(Sfx::PowerupAppear);
                bumpEnemiesOnBlock(tx, ty);
            } else {
                b.bumpTimer = 4;
                emitSfx(Sfx::Bump);
            }
            break;

        case BlockKind::Brick:
            if (b.state == BlockState::Active) {
                if (player.big) {
                    breakBrick(bi);
                } else {
                    b.bumpTimer = 8;
                    emitSfx(Sfx::Bump);
                    bumpEnemiesOnBlock(tx, ty);
                }
            }
            break;

        case BlockKind::TenCoinBrick:
            if (b.state == BlockState::Active) {
                if (b.coinsLeft > 0) {
                    --b.coinsLeft;
                    b.bumpTimer = 8;
                    addCoin();
                    addScorePopup(200, static_cast<float>(tx) * 16.0f + 8.0f,
                                  static_cast<float>(ty) * 16.0f);
                    emitSfx(Sfx::Coin);
                    bumpEnemiesOnBlock(tx, ty);
                    if (b.coinsLeft == 0) {
                        b.state = BlockState::Used;
                    }
                } else {
                    b.bumpTimer = 4;
                    emitSfx(Sfx::Bump);
                }
            }
            break;

        case BlockKind::HiddenOneUp:
            if (b.state == BlockState::Active) {
                b.state = BlockState::Used;
                b.bumpTimer = 8;
                spawnItem(ItemType::OneUp, tx, ty);
                emitSfx(Sfx::PowerupAppear);
                bumpEnemiesOnBlock(tx, ty);
            } else {
                b.bumpTimer = 4;
                emitSfx(Sfx::Bump);
            }
            break;
    }
}

void World::spawnItem(ItemType type, int tx, int ty) {
    for (auto& it : items) {
        if (it.active) continue;
        it.type = type;
        it.w = 12;
        it.h = 14;
        it.x = static_cast<float>(tx) * 16.0f + 2.0f;
        it.y = static_cast<float>(ty) * 16.0f;
        it.vx = it.h > 0 ? kItemSpeed : 0.0f;
        it.vx = kItemSpeed;
        it.vy = 0.0f;
        it.emerge = static_cast<uint8_t>(it.h);
        it.active = true;
        it.moving = (type != ItemType::FireFlower);
        return;
    }
}

// ---------------------------------------------------------------------------
// Tick: begin
// ---------------------------------------------------------------------------

void World::beginTick(const InputState& input) {
    input_ = input;
    sfxCount = 0;
    ceilingHit_ = false;

    const bool jumpPressed = input.jump && !prevJump_;
    const bool runPressed = input.run && !prevRun_;
    const bool startPressed = input.start && !prevStart_;
    prevJump_ = input.jump;
    prevRun_ = input.run;
    prevStart_ = input.start;

    if ((phase == Phase::LevelComplete || phase == Phase::GameOver) && startPressed) {
        newGame();
        return;
    }

    if (phase != Phase::Playing) {
        return;
    }

    MotionInput mi;
    mi.moveDir = (input.right ? 1 : 0) - (input.left ? 1 : 0);
    mi.run = input.run;
    mi.jumpHeld = input.jump;
    mi.jumpPressed = jumpPressed;
    mi.down = input.down;
    mi.big = player.big;

    MotionState ms;
    ms.vx = player.vx;
    ms.vy = player.vy;
    ms.onGround = player.onGround;
    ms.crouching = player.crouching;
    ms.skidding = player.skidding;
    ms.facingRight = player.facingRight;

    stepMotion(ms, mi);

    // Crouch changes the hitbox height; keep the feet planted.
    const int targetH = ms.crouching
        ? kPlayerCrouchHeight
        : (player.big ? kPlayerBigHeight : kPlayerSmallHeight);
    if (targetH != player.height) {
        const float bottom = player.y + static_cast<float>(player.height);
        player.height = targetH;
        player.y = bottom - static_cast<float>(targetH);
    }

    player.crouching = ms.crouching;
    player.skidding = ms.skidding;
    player.facingRight = ms.facingRight;
    player.vx = ms.vx;
    player.vy = ms.vy;
    player.onGround = ms.onGround;

    if (ms.justJumped) {
        emitSfx(player.big ? Sfx::JumpBig : Sfx::JumpSmall);
    }

    if (runPressed && player.fire) {
        spawnFireball();
    }
}

void World::handleCeilingBump() {
    const int row = static_cast<int>(std::floor((player.y - 1.0f) / 16.0f));
    const int c0 = static_cast<int>(std::floor((player.x + 1.0f) / 16.0f));
    const int c1 = static_cast<int>(std::floor((player.x + static_cast<float>(player.width) - 1.0f) / 16.0f));
    for (int c = c0; c <= c1; ++c) {
        if (findBlock(c, row) >= 0) {
            bumpBlockAt(c, row);
            return;
        }
    }
}

void World::afterPlayerMove(float x, float y, bool onGround, bool onCeiling, bool onWall) {
    if (phase != Phase::Playing) return;
    player.x = x;
    player.y = y;
    player.onGround = onGround;
    if (onWall) {
        player.vx = 0.0f;
    }
    if (onCeiling) {
        player.vy = 0.0f;
        ceilingHit_ = true;
        handleCeilingBump();
    }
}

// ---------------------------------------------------------------------------
// Entity steps
// ---------------------------------------------------------------------------

bool World::moveBox(float& x, float& y, int w, int h, float dx, float dy,
                    bool& hitWall, bool& hitFloor) const {
    hitWall = false;
    hitFloor = false;
    const float eps = 0.01f;

    float nx = x + dx;
    if (dx > 0.0f) {
        const int col = static_cast<int>(std::floor((nx + static_cast<float>(w) - eps) / 16.0f));
        const int r0 = static_cast<int>(std::floor(y / 16.0f));
        const int r1 = static_cast<int>(std::floor((y + static_cast<float>(h) - eps) / 16.0f));
        for (int r = r0; r <= r1; ++r) {
            if (isCellSolid(col, r)) {
                nx = static_cast<float>(col) * 16.0f - static_cast<float>(w);
                hitWall = true;
                break;
            }
        }
    } else if (dx < 0.0f) {
        const int col = static_cast<int>(std::floor(nx / 16.0f));
        const int r0 = static_cast<int>(std::floor(y / 16.0f));
        const int r1 = static_cast<int>(std::floor((y + static_cast<float>(h) - eps) / 16.0f));
        for (int r = r0; r <= r1; ++r) {
            if (isCellSolid(col, r)) {
                nx = static_cast<float>(col + 1) * 16.0f;
                hitWall = true;
                break;
            }
        }
    }
    x = nx;

    float ny = y + dy;
    if (dy > 0.0f) {
        const int row = static_cast<int>(std::floor((ny + static_cast<float>(h) - eps) / 16.0f));
        const int c0 = static_cast<int>(std::floor(x / 16.0f));
        const int c1 = static_cast<int>(std::floor((x + static_cast<float>(w) - eps) / 16.0f));
        for (int c = c0; c <= c1; ++c) {
            if (isCellSolid(c, row)) {
                ny = static_cast<float>(row) * 16.0f - static_cast<float>(h);
                hitFloor = true;
                break;
            }
        }
    } else if (dy < 0.0f) {
        const int row = static_cast<int>(std::floor(ny / 16.0f));
        const int c0 = static_cast<int>(std::floor(x / 16.0f));
        const int c1 = static_cast<int>(std::floor((x + static_cast<float>(w) - eps) / 16.0f));
        for (int c = c0; c <= c1; ++c) {
            if (isCellSolid(c, row)) {
                ny = static_cast<float>(row + 1) * 16.0f;
                break;
            }
        }
    }
    y = ny;
    return hitWall || hitFloor;
}

void World::stepEnemies() {
    for (int i = 0; i < enemyCount; ++i) {
        Enemy& e = enemies[i];
        if (!e.spawned) {
            if (static_cast<float>(e.spawnX) * 16.0f <= cameraX + static_cast<float>(kScreenW) + 16.0f) {
                e.spawned = true;
                e.state = EnemyState::Walk;
                e.dir = -1;
                e.w = kGoombaW;
                e.h = (e.type == EnemyType::Koopa) ? kKoopaH : kGoombaH;
                e.x = static_cast<float>(e.spawnX) * 16.0f + 1.0f;
                e.y = static_cast<float>(e.spawnFeetRow) * 16.0f - static_cast<float>(e.h);
                e.vx = 0.0f;
                e.vy = 0.0f;
                e.animTicks = 0;
                e.timer = 0;
            } else {
                continue;
            }
        }
        if (e.state == EnemyState::Inactive || e.state == EnemyState::Dead) continue;
        if (e.state == EnemyState::Squashed) {
            ++e.timer;
            if (e.timer >= kSquashTicks) e.state = EnemyState::Dead;
            continue;
        }

        float speed = 0.0f;
        if (e.state == EnemyState::Walk) {
            speed = (e.type == EnemyType::Koopa) ? kKoopaSpeed : kGoombaSpeed;
        } else if (e.state == EnemyState::ShellMoving) {
            speed = kShellSpeed;
        }
        e.vx = static_cast<float>(e.dir) * speed;
        e.vy += kEnemyGravity;
        if (e.vy > kEnemyMaxFall) e.vy = kEnemyMaxFall;

        bool wall = false;
        bool floor = false;
        moveBox(e.x, e.y, e.w, e.h, e.vx, e.vy, wall, floor);
        if (wall) {
            if (e.state == EnemyState::ShellMoving) emitSfx(Sfx::Bump);
            e.dir = static_cast<int8_t>(-e.dir);
        }
        if (floor) e.vy = 0.0f;
        ++e.animTicks;

        if (e.y > 260.0f) {
            e.state = EnemyState::Dead;
            continue;
        }

        if (e.state == EnemyState::ShellMoving) {
            const float probeX = e.x + (e.dir > 0 ? static_cast<float>(e.w) + 1.0f : -1.0f);
            const int tx = static_cast<int>(std::floor(probeX / 16.0f));
            const int ty = static_cast<int>(std::floor((e.y + static_cast<float>(e.h) * 0.5f) / 16.0f));
            const int bi = findBlock(tx, ty);
            if (bi >= 0 && blocks[bi].state == BlockState::Active &&
                blocks[bi].kind == BlockKind::Brick) {
                breakBrick(bi);
            }
            for (int j = 0; j < enemyCount; ++j) {
                if (j == i) continue;
                Enemy& o = enemies[j];
                if (o.state != EnemyState::Walk && o.state != EnemyState::ShellIdle) continue;
                if (aabb(e.x, e.y, e.w, e.h, o.x, o.y, o.w, o.h)) {
                    o.state = EnemyState::Dead;
                    addScorePopup(200, o.x + 7.0f, o.y);
                    emitSfx(Sfx::Kick);
                }
            }
        }
    }
}

void World::spawnFireball() {
    int activeCount = 0;
    for (const auto& f : fireballs) {
        if (f.active) ++activeCount;
    }
    if (activeCount >= 2) return;
    for (auto& f : fireballs) {
        if (f.active) continue;
        f.active = true;
        f.w = 8;
        f.h = 8;
        f.x = player.x + (player.facingRight
                              ? static_cast<float>(player.width) - 2.0f
                              : -6.0f);
        f.y = player.y + (player.big ? 12.0f : 4.0f);
        f.vx = player.facingRight ? kFireballSpeed : -kFireballSpeed;
        f.vy = 1.0f;
        f.timer = 0;
        f.anim = 0;
        emitSfx(Sfx::Fireball);
        return;
    }
}

void World::stepFireballs() {
    for (auto& f : fireballs) {
        if (!f.active) continue;
        ++f.timer;
        ++f.anim;
        if (f.timer > 240) {
            f.active = false;
            continue;
        }
        f.vy += kFireballGravity;
        if (f.vy > 4.5f) f.vy = 4.5f;
        bool wall = false;
        bool floor = false;
        moveBox(f.x, f.y, f.w, f.h, f.vx, f.vy, wall, floor);
        if (floor) f.vy = -kFireballBounce;
        if (wall || f.y > 260.0f) {
            f.active = false;
            continue;
        }
        if (f.x + static_cast<float>(f.w) < cameraX - 16.0f ||
            f.x > cameraX + static_cast<float>(kScreenW) + 16.0f) {
            f.active = false;
            continue;
        }
        for (int i = 0; i < enemyCount; ++i) {
            Enemy& e = enemies[i];
            if (e.state != EnemyState::Walk) continue;
            if (aabb(f.x, f.y, f.w, f.h, e.x, e.y, e.w, e.h)) {
                e.state = EnemyState::Dead;
                addScorePopup(100, e.x + 7.0f, e.y);
                emitSfx(Sfx::Kick);
                f.active = false;
                break;
            }
        }
    }
}

void World::collectItem(Item& it) {
    it.active = false;
    if (it.type == ItemType::OneUp) {
        addLife();
        addOneUpPopup(it.x, it.y);
        emitSfx(Sfx::OneUp);
        return;
    }
    if (it.type == ItemType::Mushroom) {
        addScorePopup(1000, it.x, it.y);
        emitSfx(Sfx::PowerupPickup);
        if (!player.big) {
            beginGrow();
        }
        return;
    }
    // Fire flower
    addScorePopup(1000, it.x, it.y);
    emitSfx(Sfx::PowerupPickup);
    if (!player.big) {
        beginGrow();
    } else {
        player.fire = true;
    }
}

void World::beginGrow() {
    phase = Phase::Growing;
    phaseTimer = kGrowTicks;
    growToFire_ = player.big;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.crouching = false;
    player.skidding = false;
    player.animTicks = 0;
}

void World::stepItems() {
    for (auto& it : items) {
        if (!it.active) continue;
        if (it.emerge > 0) {
            it.y -= 1.0f;
            --it.emerge;
            if (it.emerge == 0 && it.type == ItemType::FireFlower) {
                it.moving = false;
            }
            continue;
        }
        if (it.moving) {
            it.vy += kEnemyGravity;
            if (it.vy > 4.0f) it.vy = 4.0f;
            bool wall = false;
            bool floor = false;
            moveBox(it.x, it.y, it.w, it.h, it.vx, it.vy, wall, floor);
            if (wall) it.vx = -it.vx;
            if (floor) it.vy = 0.0f;
            if (it.y > 260.0f) {
                it.active = false;
                continue;
            }
        }
        if (phase == Phase::Playing && overlapPlayer(it.x, it.y, it.w, it.h)) {
            collectItem(it);
            if (phase != Phase::Playing) return;
        }
    }
}

void World::stepBonusCoins() {
    if (level != LevelId::Bonus) return;
    for (int i = 0; i < bonusCoinCount; ++i) {
        Coin& c = bonusCoins[i];
        if (c.collected) continue;
        const float cx = static_cast<float>(c.tx) * 16.0f;
        const float cy = static_cast<float>(c.ty) * 16.0f;
        if (overlapPlayer(cx, cy, 16, 16)) {
            c.collected = true;
            addCoin();
            addScorePopup(200, cx + 8.0f, cy);
            emitSfx(Sfx::Coin);
        }
    }
}

void World::awardStomp(float x, float y) {
    static const uint16_t kChainScores[8] = {100, 200, 400, 800, 1000, 2000, 4000, 8000};
    if (stompChain >= 8) {
        addLife();
        addOneUpPopup(x, y);
    } else {
        addScorePopup(kChainScores[stompChain], x, y);
        ++stompChain;
    }
}

void World::bouncePlayer() {
    player.vy = -kStompBounceSpeed;
    player.onGround = false;
    player.crouching = false;
}

void World::kickShell(Enemy& e, int dir) {
    e.dir = static_cast<int8_t>(dir);
    e.state = EnemyState::ShellMoving;
    e.vx = static_cast<float>(dir) * kShellSpeed;
    emitSfx(Sfx::Kick);
}

void World::hurtPlayer() {
    if (phase != Phase::Playing || player.invulnerable) return;
    if (player.big || player.fire) {
        phase = Phase::Shrinking;
        phaseTimer = kShrinkTicks;
        player.vx = 0.0f;
        player.vy = 0.0f;
        player.crouching = false;
        player.skidding = false;
        player.animTicks = 0;
        emitSfx(Sfx::Pipe);
    } else {
        die();
    }
}

void World::die() {
    if (phase == Phase::Dying) return;
    phase = Phase::Dying;
    phaseTimer = 0;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.crouching = false;
    player.skidding = false;
    player.visible = true;
    emitSfx(Sfx::Death);
    musicCue = MusicCue::Death;
}

void World::stepPlayerEnemyInteractions() {
    if (phase != Phase::Playing) return;
    for (int i = 0; i < enemyCount; ++i) {
        Enemy& e = enemies[i];
        if (e.state != EnemyState::Walk && e.state != EnemyState::ShellIdle &&
            e.state != EnemyState::ShellMoving) {
            continue;
        }
        if (!overlapPlayer(e.x, e.y, e.w, e.h)) continue;

        const bool stomp = player.vy > 0.05f &&
            ((player.y + static_cast<float>(player.height)) - e.y) <= 10.0f;

        if (e.state == EnemyState::Walk) {
            if (stomp) {
                if (e.type == EnemyType::Goomba) {
                    e.state = EnemyState::Squashed;
                    e.timer = 0;
                    e.vx = 0.0f;
                } else {
                    const int oldH = e.h;
                    e.h = kShellH;
                    e.w = kGoombaW;
                    e.y += static_cast<float>(oldH - e.h);
                    e.state = EnemyState::ShellIdle;
                    e.vx = 0.0f;
                    e.vy = 0.0f;
                }
                awardStomp(e.x + static_cast<float>(e.w) * 0.5f, e.y);
                emitSfx(Sfx::Stomp);
                bouncePlayer();
            } else {
                hurtPlayer();
                if (phase != Phase::Playing) return;
            }
        } else if (e.state == EnemyState::ShellIdle) {
            if (stomp) {
                kickShell(e, player.facingRight ? 1 : -1);
                bouncePlayer();
            } else {
                const int away =
                    (player.x + static_cast<float>(player.width) * 0.5f) <
                            (e.x + static_cast<float>(e.w) * 0.5f)
                        ? 1
                        : -1;
                kickShell(e, away);
            }
        } else {  // ShellMoving
            if (stomp) {
                e.state = EnemyState::ShellIdle;
                e.dir = 0;
                e.vx = 0.0f;
                bouncePlayer();
                emitSfx(Sfx::Stomp);
            } else {
                hurtPlayer();
                if (phase != Phase::Playing) return;
            }
        }
    }
}

void World::stepTimers() {
    ++timeTick_;
    if (timeTick_ >= kTimeUnitTicks) {
        timeTick_ = 0;
        if (timeLeft > 0) {
            --timeLeft;
            if (timeLeft == 0) {
                die();
                return;
            }
        }
    }

    if (player.invulnerable && player.invulnTimer > 0) {
        --player.invulnTimer;
        if (player.invulnTimer == 0) player.invulnerable = false;
    }

    for (int i = 0; i < blockCount; ++i) {
        if (blocks[i].bumpTimer > 0) --blocks[i].bumpTimer;
    }

    for (auto& p : popups) {
        if (!p.active) continue;
        ++p.timer;
        p.y -= 0.45f;
        if (p.timer >= kPopupTicks) p.active = false;
    }

    for (auto& d : debris) {
        if (!d.active) continue;
        ++d.timer;
        d.vy += 0.22f;
        d.x += d.vx;
        d.y += d.vy;
        if (d.timer >= kDebrisTicks) d.active = false;
    }
}

void World::updateCamera() {
    if (level == LevelId::Bonus) {
        cameraX = 0.0f;
        return;
    }
    const float maxCam = static_cast<float>(kWorldPixelsW - kScreenW);
    float target = player.x + static_cast<float>(player.width) * 0.5f - kCameraAnchor;
    if (target < 0.0f) target = 0.0f;
    if (target > maxCam) target = maxCam;
    if (target > cameraX) cameraX = target;
    if (phase == Phase::Playing && player.x < cameraX) {
        player.x = cameraX;
    }
}

// ---------------------------------------------------------------------------
// Level triggers
// ---------------------------------------------------------------------------

void World::handleFlagpole() {
    if (flagGrabbed_) return;
    const float poleX = static_cast<float>(level_data::kFlagpoleX) * 16.0f + 8.0f;
    // The bottom pole tile rests on the ground row, so the slide ends at the
    // tile's bottom edge (ground top), not its top edge.
    const float baseTop = static_cast<float>(level_data::kFlagpoleBaseY + 1) * 16.0f;
    const float topY = static_cast<float>(level_data::kFlagpoleTopY) * 16.0f;
    if (player.x + static_cast<float>(player.width) < poleX - 4.0f) return;
    if (player.x > poleX + 16.0f) return;
    if (player.y >= baseTop || player.y + static_cast<float>(player.height) <= topY) return;

    flagGrabbed_ = true;
    const float bottom = player.y + static_cast<float>(player.height);
    const int heightPx = static_cast<int>(baseTop - bottom);
    const uint16_t pts = heightPx >= 112 ? 5000
                      : heightPx >= 80  ? 2000
                      : heightPx >= 48  ? 800
                      : heightPx >= 16  ? 400
                                        : 100;
    addScore(pts);
    addPopup(poleX, 40.0f, pts, false);
    emitSfx(Sfx::Flagpole);
    musicCue = MusicCue::Stop;

    const int standH = player.big ? kPlayerBigHeight : kPlayerSmallHeight;
    if (player.height != standH) {
        const float b = player.y + static_cast<float>(player.height);
        player.height = standH;
        player.y = b - static_cast<float>(standH);
    }
    player.x = poleX - static_cast<float>(player.width) * 0.5f;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.crouching = false;
    player.skidding = false;
    player.animTicks = 0;

    phase = Phase::FlagSlide;
    phaseTimer = 0;
}

void World::handlePipes() {
    if (!input_.down || !player.onGround) return;
    const float feet = player.y + static_cast<float>(player.height);
    const float cx = player.x + static_cast<float>(player.width) * 0.5f;
    if (std::fabs(feet - kBonusPipeTop) > 1.5f) return;
    if (cx < kBonusPipeLeft || cx > kBonusPipeRight) return;

    const int standH = player.big ? kPlayerBigHeight : kPlayerSmallHeight;
    if (player.height != standH) {
        const float b = player.y + static_cast<float>(player.height);
        player.height = standH;
        player.y = b - static_cast<float>(standH);
    }
    player.x = (kBonusPipeLeft + kBonusPipeRight) * 0.5f -
               static_cast<float>(player.width) * 0.5f;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.crouching = false;
    player.skidding = false;
    emitSfx(Sfx::Pipe);
    musicCue = MusicCue::Stop;
    phase = Phase::PipeDown;
    phaseTimer = 0;
}

void World::handleBonusExit() {
    if (!input_.right) return;
    if (player.x + static_cast<float>(player.width) < kBonusExitX - 2.0f) return;
    if (player.y + static_cast<float>(player.height) <= kBonusExitTop) return;
    if (player.y >= static_cast<float>(level_data::kGroundRow) * 16.0f + 8.0f) return;
    player.vx = 0.0f;
    player.vy = 0.0f;
    emitSfx(Sfx::Pipe);
    musicCue = MusicCue::Stop;
    phase = Phase::PipeWarp;
    phaseTimer = 0;
}

void World::respawnAfterDeath() {
    if (lives > 0) --lives;
    if (lives == 0) {
        phase = Phase::GameOver;
        phaseTimer = 0;
        musicCue = MusicCue::GameOver;
        return;
    }
    player.big = false;
    player.fire = false;
    player.invulnerable = false;
    player.invulnTimer = 0;
    timeLeft = kInitialTime;
    timeTick_ = 0;
    enterOverworldStart(true);
    musicCue = MusicCue::Overworld;
}

// ---------------------------------------------------------------------------
// Tick: end
// ---------------------------------------------------------------------------

void World::endTick() {
    switch (phase) {
        case Phase::Growing:
        case Phase::Shrinking: {
            ++player.animTicks;
            if (phaseTimer > 0) --phaseTimer;
            if (phaseTimer == 0) {
                const float bottom = player.y + static_cast<float>(player.height);
                if (phase == Phase::Growing) {
                    player.big = true;
                    if (growToFire_) player.fire = true;
                } else {
                    player.big = false;
                    player.fire = false;
                    player.invulnerable = true;
                    player.invulnTimer = kInvulnTicks;
                }
                player.height = player.big ? kPlayerBigHeight : kPlayerSmallHeight;
                player.y = bottom - static_cast<float>(player.height);
                phase = Phase::Playing;
            }
            return;
        }

        case Phase::Dying: {
            ++phaseTimer;
            if (phaseTimer == 30) {
                player.vy = -4.0f;
            } else if (phaseTimer > 30) {
                player.vy += kGravityHold;
                if (player.vy > kMaxFallSpeed) player.vy = kMaxFallSpeed;
                player.y += player.vy;
            }
            if ((phaseTimer > 30 && player.y > 280.0f) || phaseTimer > 240) {
                respawnAfterDeath();
            }
            return;
        }

        case Phase::PipeDown: {
            ++phaseTimer;
            player.y += 1.0f;
            if (phaseTimer >= kPipeTicks) {
                enterBonusRoom();
            }
            return;
        }

        case Phase::PipeWarp: {
            ++phaseTimer;
            if (phaseTimer >= kPipeTicks) {
                returnToOverworld();
            }
            return;
        }

        case Phase::FlagSlide: {
            const float baseTop = static_cast<float>(level_data::kFlagpoleBaseY + 1) * 16.0f;
            player.y += kFlagSlideSpeed;
            ++player.animTicks;
            if (player.y + static_cast<float>(player.height) >= baseTop) {
                player.y = baseTop - static_cast<float>(player.height);
                player.facingRight = true;
                phase = Phase::FlagWalk;
                phaseTimer = 0;
            }
            return;
        }

        case Phase::FlagWalk: {
            player.x += kFlagWalkSpeed;
            ++player.animTicks;
            const float doorX = static_cast<float>(level_data::kCastleX + 2) * 16.0f;
            if (player.x + static_cast<float>(player.width) * 0.5f >= doorX + 8.0f) {
                player.visible = false;
                phase = Phase::ClearCountdown;
                phaseTimer = 0;
                musicCue = MusicCue::Clear;
            }
            return;
        }

        case Phase::ClearCountdown: {
            if (timeLeft > 0) {
                --timeLeft;
                addScore(50);
                if ((timeLeft & 3) == 0) emitSfx(Sfx::Coin);
            } else {
                phase = Phase::LevelComplete;
                phaseTimer = 0;
                emitSfx(Sfx::Firework);
            }
            return;
        }

        case Phase::LevelComplete:
        case Phase::GameOver:
            return;

        case Phase::Playing:
            break;
    }

    ++player.animTicks;
    stepTimers();
    if (phase != Phase::Playing) return;

    stepEnemies();
    if (phase != Phase::Playing) return;
    stepFireballs();
    stepItems();
    if (phase != Phase::Playing) return;
    stepBonusCoins();
    stepPlayerEnemyInteractions();
    if (phase != Phase::Playing) return;

    if (player.onGround) stompChain = 0;

    updateCamera();

    if (level == LevelId::Overworld) {
        handleFlagpole();
        if (phase == Phase::Playing) handlePipes();
    } else {
        handleBonusExit();
    }
    if (phase != Phase::Playing) return;

    if (player.y > 256.0f) {
        die();
    }
}

// ---------------------------------------------------------------------------
// Helpers exposed for tests
// ---------------------------------------------------------------------------

void World::debugStep(const InputState& input) {
    beginTick(input);
    endTick();
}

}  // namespace superpixelroot::rules
