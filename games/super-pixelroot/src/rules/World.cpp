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
// Cheep-cheeps and Blooper share SMB1's small bounding box (14x14).
constexpr int kCheepW = 14;
constexpr int kCheepH = 14;
constexpr int kBlooperW = 14;
constexpr int kBlooperH = 14;

// 240x240 canvas: the camera viewport is 240 px wide. The anchor keeps the
// player 16 px left of screen center, as on the NES (128 - 16 = 112 there).
constexpr int kScreenW = 240;
constexpr float kCameraAnchor = static_cast<float>(kScreenW) * 0.5f - 16.0f;

bool aabb(float ax, float ay, int aw, int ah, float bx, float by, int bw, int bh) {
    return ax < bx + static_cast<float>(bw) && ax + static_cast<float>(aw) > bx &&
           ay < by + static_cast<float>(bh) && ay + static_cast<float>(ah) > by;
}

/**
 * SMB1 hurtbox rectangle (BoundBoxCtrlData, disassembly $E1FD). The port keeps
 * the movement/tile boxes unchanged and uses these smaller rectangles only
 * for player contact, stomp, item pickup and hazards, matching the SMB1
 * player-advantage boxes:
 *   control 0 big standing  12 x 24  (offsets 2, 8, 14, 32)
 *   control 1 small         10 x 12  (offsets 3, 20, 13, 32)
 *   control 2 big crouching 12 x 12  (offsets 2, 20, 14, 32)
 */
struct HurtBox {
    float x = 0.0f;
    float y = 0.0f;
    int w = 0;
    int h = 0;
};

HurtBox playerHurtBox(const PlayerState& p) {
    const float feet = p.y + static_cast<float>(p.height);
    if (p.big) {
        if (p.crouching) return {p.x, feet - 12.0f, 12, 12};
        return {p.x, feet - 24.0f, 12, 24};
    }
    // Small: 10 wide centered on the 12 px movement box, 12 tall at the feet.
    return {p.x + 1.0f, feet - 12.0f, 10, 12};
}

HurtBox enemyHurtBox(const Enemy& e) {
    const float cx = e.x + static_cast<float>(e.w) * 0.5f;
    const float feet = e.y + static_cast<float>(e.h);
    switch (e.type) {
        case EnemyType::HammerBro:
            // SMB1 control 11: 8 x 24, offsets (4, 4, 12, 28).
            return {cx - 4.0f, feet - 20.0f, 8, 24};
        case EnemyType::Koopa:
        case EnemyType::RedKoopa:
        case EnemyType::ParatroopaGreen:
        case EnemyType::ParatroopaGreenFly:
        case EnemyType::ParatroopaRed:
        case EnemyType::Buzzy:
        case EnemyType::Lakitu:
            // SMB1 control 3: 12 x 12, bottom 3 px above the feet.
            return {cx - 6.0f, feet - 15.0f, 12, 12};
        case EnemyType::Goomba:
        case EnemyType::CheepRed:
        case EnemyType::CheepGray:
        case EnemyType::Blooper:
        case EnemyType::Spiny:
        case EnemyType::PiranhaPlant:
        case EnemyType::BulletBill:
            // SMB1 control 9 SmallBBox: 10 x 6, bottom 4 px above the feet.
            return {cx - 5.0f, feet - 10.0f, 10, 6};
    }
    return {e.x, e.y, e.w, e.h};
}

HurtBox itemHurtBox(const Item& it) {
    // SMB1 control 3: 12 x 12, bottom 3 px above the 16 px item sprite feet.
    const float feet = it.y + static_cast<float>(it.h);
    return {it.x, feet - 15.0f, 12, 12};
}

bool overlapsHurt(const HurtBox& a, const HurtBox& b) {
    return aabb(a.x, a.y, a.w, a.h, b.x, b.y, b.w, b.h);
}

/// S8 enemy point table: the base award for defeating the enemy by fireball,
/// block bump or Starman, and the fixed award for non-chain stomps
/// (Cheep-cheep/Blooper/Lakitu/Bullet Bill/Paratroopa/Hammer Bro). The
/// Goomba/Koopa/Buzzy stomp chain starts at their 100-point table value.
uint16_t enemyPoints(EnemyType type) {
    switch (type) {
        case EnemyType::Goomba:
        case EnemyType::Koopa:
        case EnemyType::RedKoopa:
        case EnemyType::Buzzy:
            return 100;
        case EnemyType::PiranhaPlant:
        case EnemyType::CheepRed:
        case EnemyType::CheepGray:
        case EnemyType::Blooper:
        case EnemyType::BulletBill:
        case EnemyType::Spiny:
        case EnemyType::Lakitu:
            return 200;
        case EnemyType::ParatroopaGreen:
        case EnemyType::ParatroopaGreenFly:
        case EnemyType::ParatroopaRed:
            return 400;
        case EnemyType::HammerBro:
            return 1000;
    }
    return 200;
}

/// SMB1 shell "bulldozer" chain (ShellChainCounter + FloateyNum control 4..10,
/// then the 1-UP control 11).
constexpr uint16_t kShellChainPts[7] = {500, 800, 1000, 2000, 4000, 5000, 8000};

/// SMB1 FloateyNum point table: control 1..10 (100 .. 8000); control 11 is
/// 1-UP (FloateyNumbersRoutine caps every higher control to 11).
constexpr uint16_t kFloateyPts[10] = {
    100, 200, 400, 500, 800, 1000, 2000, 4000, 5000, 8000};

uint8_t clampFloateyControl(uint16_t control) {
    return control >= 11 ? 11 : static_cast<uint8_t>(control);
}

}  // namespace

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------

void World::buildBlocks(uint8_t roomIndex) {
    blockCount = 0;
    const LevelDef& d = def();
    for (int i = 0; i < d.blockCount && blockCount < kMaxBlocks; ++i) {
        const level_data::BlockDef& bd = d.blocks[i];
        if (bd.room != roomIndex) continue;
        Block b;
        switch (bd.kind) {
            case level_data::kBlockQuestionPower:
                b.kind = BlockKind::QuestionPower;
                break;
            case level_data::kBlockBrick:
                b.kind = BlockKind::Brick;
                break;
            case level_data::kBlockTenCoins:
                b.kind = BlockKind::TenCoinBrick;
                b.coinsLeft = 10;
                break;
            case level_data::kBlockStarBrick:
                b.kind = BlockKind::StarBrick;
                break;
            case level_data::kBlockPowerBrick:
                b.kind = BlockKind::PowerBrick;
                break;
            case level_data::kBlockOneUpBrick:
                b.kind = BlockKind::OneUpBrick;
                break;
            case level_data::kBlockVine:
                b.kind = BlockKind::VineBrick;
                break;
            case level_data::kBlockHiddenCoin:
                b.kind = BlockKind::HiddenCoin;
                break;
            default:
                b.kind = BlockKind::QuestionCoin;
                break;
        }
        b.state = BlockState::Active;
        b.tx = bd.x;
        b.ty = bd.y;
        blocks[blockCount++] = b;
    }
    for (int i = 0; i < d.hiddenBlockCount && blockCount < kMaxBlocks; ++i) {
        const level_data::CellDef& hd = d.hiddenBlocks[i];
        if (hd.room != roomIndex) continue;
        Block h;
        h.kind = BlockKind::HiddenOneUp;
        h.state = BlockState::Active;
        h.tx = hd.x;
        h.ty = hd.y;
        blocks[blockCount++] = h;
    }
}

void World::buildEnemies(uint8_t roomIndex) {
    enemyCount = 0;
    const LevelDef& d = def();
    for (int i = 0; i < d.enemyCount && enemyCount < kMaxEnemies; ++i) {
        const level_data::EnemyDef& ed = d.enemies[i];
        if (ed.room != roomIndex) continue;
        Enemy e;
        switch (ed.type) {
            case 1: e.type = EnemyType::Koopa; break;
            case 2: e.type = EnemyType::RedKoopa; break;
            case 3: e.type = EnemyType::PiranhaPlant; break;
            case 4: e.type = EnemyType::ParatroopaGreen; break;
            case 5: e.type = EnemyType::ParatroopaRed; break;
            case 6: e.type = EnemyType::CheepRed; break;
            case 7: e.type = EnemyType::CheepGray; break;
            case 8: e.type = EnemyType::Blooper; break;
            case 9: e.type = EnemyType::Buzzy; break;
            case 10: e.type = EnemyType::HammerBro; break;
            case 11: e.type = EnemyType::Lakitu; break;
            case 12: e.type = EnemyType::Spiny; break;
            case 13: e.type = EnemyType::ParatroopaGreenFly; break;
            default: e.type = EnemyType::Goomba; break;
        }
        // SMB1 Hard Mode: Little Goombas (single and group entries) become
        // Buzzy Beetles (CheckForEnemyGroup / HandleGroupEnemies).
        if (hardMode_ && e.type == EnemyType::Goomba) {
            e.type = EnemyType::Buzzy;
        }
        e.state = EnemyState::Inactive;
        e.spawnX = ed.x;
        e.spawnFeetRow = ed.y;
        e.spawnRoom = ed.room;
        e.spawnGroup = ed.group;
        e.spawned = false;
        if (e.type == EnemyType::PiranhaPlant) {
            // Bound to the top row of a 2-tile pipe (x is the left tile).
            e.dir = 0;
            e.w = 16;
            e.h = static_cast<int>(kPiranhaHeight);
            e.x = static_cast<float>(ed.x + 1) * 16.0f - 8.0f;
            e.y = static_cast<float>(ed.y) * 16.0f;
        } else {
            e.dir = -1;
            e.w = kGoombaW;
            const bool smallFoe = (e.type == EnemyType::Goomba ||
                                   e.type == EnemyType::CheepRed ||
                                   e.type == EnemyType::CheepGray ||
                                   e.type == EnemyType::Blooper ||
                                   e.type == EnemyType::Buzzy ||
                                   e.type == EnemyType::Spiny);
            e.h = smallFoe ? kGoombaH : kKoopaH;
            e.x = static_cast<float>(ed.x) * 16.0f + 1.0f;
            e.y = static_cast<float>(ed.y) * 16.0f - static_cast<float>(e.h);
            e.baseY = e.y;
        }
        enemies[enemyCount++] = e;
    }
    for (int i = enemyCount; i < kMaxEnemies; ++i) {
        enemies[i] = Enemy{};
    }
}

void World::initCoins() {
    coinCount = 0;
    extraCoinsLoaded_ = false;
    const LevelDef& d = def();
    for (int i = 0; i < d.coinCount && coinCount < kMaxCoins; ++i) {
        Coin c;
        c.room = d.coins[i].room;
        c.tx = d.coins[i].x;
        c.ty = d.coins[i].y;
        c.collected = false;
        coins[coinCount++] = c;
    }
}

void World::initPlatforms() {
    platformCount = 0;
    const LevelDef& d = def();
    for (int i = 0; i < d.platformCount && platformCount < kMaxPlatforms; ++i) {
        const level_data::PlatformDef& pd = d.platforms[i];
        if (pd.room != room) continue;
        Platform p;
        // xOffsetPx centres lifts that ride a rope (2-4: 8 px puts the 32 px
        // platform around the rope line at the tile centre).
        p.x = static_cast<float>(pd.x) * 16.0f +
              static_cast<float>(pd.xOffsetPx);
        p.y = static_cast<float>(pd.startRow) * 16.0f;
        p.w = static_cast<int>(pd.widthTiles) * 16;
        if (secondaryHard() && p.w > kHardModeLiftWidth) {
            // SMB1 SecondaryHardMode (PrimaryHardMode implies it): wide lifts
            // are drawn/bounded narrow (last two 8 px sprites off-screen,
            // bound box $20, SPBBox) from the same left edge.
            p.w = kHardModeLiftWidth;
        }
        p.h = 16;
        p.minY = static_cast<float>(pd.minRow) * 16.0f;
        p.maxY = static_cast<float>(pd.maxRow) * 16.0f;
        p.minX = static_cast<float>(pd.minCol) * 16.0f;
        p.maxX = static_cast<float>(pd.maxCol) * 16.0f;
        p.dir = pd.dir;
        p.speed = static_cast<float>(pd.speed16) / 16.0f;
        p.wrapped = false;
        p.kind = static_cast<PlatformKind>(pd.kind);
        p.link = (pd.link == 0xFF) ? -1 : static_cast<int8_t>(pd.link);
        p.triggered = false;
        p.fallSpeed = 0.0f;
        p.moveX = 0.0f;
        p.moveY = 0.0f;
        platforms[platformCount++] = p;
    }
}

void World::loadRoomObjects(uint8_t roomIndex) {
    vineCount = 0;
    climbVine_ = -1;
    buildBlocks(roomIndex);
    buildEnemies(roomIndex);
    buildRoomHazards(roomIndex);
}

void World::buildRoomHazards(uint8_t roomIndex) {
    buildTrampolines(roomIndex);
    buildLava(roomIndex);
    buildFireBars(roomIndex);
    buildPodoboos(roomIndex);
    buildCurrents(roomIndex);
    buildCorals(roomIndex);
    buildCannons(roomIndex);
    buildBossRoom(roomIndex);
}

void World::armBossRoom(int worldNumber, int bx, int by, int axeTx, int axeTy,
                        int bridgeTx, int bridgeTy, int bridgeWidth) {
    boss = Boss{};
    bridge = Bridge{};
    axe = Axe{};
    for (auto& h : hammers) h = Hammer{};
    bossTick_ = 0;
    collapseTimer_ = 0;
    collapseNeeded_ = false;
    bossAwake_ = true;  // debug/tool boss setups are immediately active
    bridge.present = true;
    bridge.x = static_cast<uint16_t>(bridgeTx);
    bridge.y = static_cast<uint8_t>(bridgeTy);
    bridge.width = static_cast<uint16_t>(bridgeWidth);
    bridge.removed = 0;
    axe.present = true;
    axe.tx = static_cast<uint16_t>(axeTx);
    axe.ty = static_cast<uint8_t>(axeTy);
    axe.collected = false;
    boss.active = true;
    boss.world = static_cast<uint8_t>(worldNumber);
    boss.real = (worldNumber >= 8);
    boss.fakeKind = fakeBossKind(boss.world);
    boss.hp = kBossHitPoints;
    boss.originX = static_cast<float>(bx) * 16.0f;
    boss.x = boss.originX;
    boss.y = static_cast<float>(by) * 16.0f - static_cast<float>(kBossHeight);
    boss.dir = -1;
    boss.frameTimer = kBossJumpPeriod;
    boss.breathTimer = static_cast<uint8_t>(
        kBossBreathTicks - (secondaryHard() ? kFlameTimerHardCut : 0));
    boss.onGround = true;
}

void World::buildBossRoom(uint8_t roomIndex) {
    boss = Boss{};
    bridge = Bridge{};
    axe = Axe{};
    for (auto& h : hammers) h = Hammer{};
    bossTick_ = 0;
    collapseTimer_ = 0;
    collapseNeeded_ = false;
    const LevelDef& d = def();
    if (d.bossRoom < 0 || roomIndex != d.bossRoom) return;
    armBossRoom(d.world, d.bossX, d.bossY, d.axeX, d.axeY,
                d.bridgeX, d.bridgeY, d.bridgeWidth);
    // An authored boss room gates Bowser like SMB1's enemy loader: he sleeps
    // until the screen right + 48 px reaches his column.
    bossAwake_ = false;
}

void World::debugStartBossRoom(int worldNumber, int bx, int by, int axeTx, int axeTy,
                               int bridgeTx, int bridgeTy, int bridgeWidth) {
    armBossRoom(worldNumber, bx, by, axeTx, axeTy, bridgeTx, bridgeTy, bridgeWidth);
}

bool World::isBridgeSolid(int tx, int ty) const {
    if (!bridge.present || ty != bridge.y) return false;
    if (tx < bridge.x) return false;
    return tx < bridge.x + bridge.width - bridge.removed;
}

void World::buildLava(uint8_t roomIndex) {
    lavaCount = 0;
    const LevelDef& d = def();
    for (int i = 0; i < d.lavaCount && lavaCount < kMaxLava; ++i) {
        const level_data::LavaDef& ld = d.lava[i];
        if (ld.room != roomIndex) continue;
        Lava l;
        l.tx = ld.x;
        l.ty = ld.y;
        l.w = ld.widthTiles;
        l.h = ld.heightTiles;
        lava[lavaCount++] = l;
    }
    for (int i = lavaCount; i < kMaxLava; ++i) lava[i] = Lava{};
}

void World::buildFireBars(uint8_t roomIndex) {
    fireBarCount = 0;
    const LevelDef& d = def();
    for (int i = 0; i < d.fireBarCount && fireBarCount < kMaxFireBars; ++i) {
        const level_data::FireBarDef& fd = d.fireBars[i];
        if (fd.room != roomIndex) continue;
        FireBar b;
        b.tx = fd.x;
        b.ty = fd.y;
        b.length = fd.length;
        b.speed = fd.speed ? kFireBarSpeedFast : kFireBarSpeedSlow;
        b.dir = fd.dir ? -1 : 1;
        fireBars[fireBarCount++] = b;
    }
    for (int i = fireBarCount; i < kMaxFireBars; ++i) fireBars[i] = FireBar{};
}

void World::buildPodoboos(uint8_t roomIndex) {
    podobooCount = 0;
    const LevelDef& d = def();
    for (int i = 0; i < d.podobooCount && podobooCount < kMaxPodoboos; ++i) {
        const level_data::PodobooDef& pd = d.podoboos[i];
        if (pd.room != roomIndex) continue;
        Podoboo p;
        p.tx = pd.x;
        p.ty = pd.y;
        p.y = static_cast<float>(pd.y) * 16.0f;  // starts at the lava surface
        podoboos[podobooCount++] = p;
    }
    for (int i = podobooCount; i < kMaxPodoboos; ++i) podoboos[i] = Podoboo{};
}

void World::buildCurrents(uint8_t roomIndex) {
    // SMB1 whirlpools: full-height water columns around whose centre the hero
    // is pulled. They live only in water rooms (the effect is gated on
    // underwater()).
    currentCount = 0;
    const LevelDef& d = def();
    for (int i = 0; i < d.currentCount && currentCount < kMaxCurrents; ++i) {
        const level_data::CurrentDef& cd = d.currents[i];
        if (cd.room != roomIndex) continue;
        Current c;
        c.tx = cd.x;
        c.widthTiles = cd.widthTiles;
        currents[currentCount++] = c;
    }
    for (int i = currentCount; i < kMaxCurrents; ++i) currents[i] = Current{};
}

void World::buildCorals(uint8_t roomIndex) {
    // Coral reefs are drawn by the scene and are not painted in the tilemap;
    // their rectangles are solid through isCellSolid()/isCoralSolid().
    coralCount = 0;
    const LevelDef& d = def();
    for (int i = 0; i < d.coralCount && coralCount < kMaxCorals; ++i) {
        const level_data::CoralDef& cd = d.corals[i];
        if (cd.room != roomIndex) continue;
        Coral c;
        c.tx = cd.x;
        c.ty = cd.y;
        c.w = cd.widthTiles;
        c.h = cd.heightTiles;
        corals[coralCount++] = c;
    }
    for (int i = coralCount; i < kMaxCorals; ++i) corals[i] = Coral{};
}

void World::buildCannons(uint8_t roomIndex) {
    // Turtle Cannons: solid objects that fire Bullet Bills (SMB1
    // BulletBillCannon / SetupCannon). SMB1 renders all cannon stacks and
    // cycles Cannon_Offset 0..5 only for which cannons are processed at once;
    // the port keeps every authored stack (kMaxCannons 16, World 7-1 has 13).
    cannonCount = 0;
    const LevelDef& d = def();
    for (int i = 0; i < d.cannonCount && cannonCount < kMaxCannons; ++i) {
        const level_data::CannonDef& cd = d.cannons[i];
        if (cd.room != roomIndex) continue;
        Cannon c;
        c.tx = cd.x;
        c.ty = cd.y;
        c.heightTiles = cd.heightTiles;
        c.timer = 0;  // Cannon_Timer starts clear: the first pick fires
        cannons[cannonCount++] = c;
    }
    for (int i = cannonCount; i < kMaxCannons; ++i) cannons[i] = Cannon{};
}

bool World::isCannonSolid(int tx, int ty) const {
    for (int i = 0; i < cannonCount; ++i) {
        const Cannon& c = cannons[i];
        if (tx == c.tx && ty >= c.ty && ty < c.ty + c.heightTiles) return true;
    }
    return false;
}

bool World::isCoralSolid(int tx, int ty) const {
    for (int i = 0; i < coralCount; ++i) {
        const Coral& c = corals[i];
        if (tx >= c.tx && tx < c.tx + c.w && ty >= c.ty && ty < c.ty + c.h) {
            return true;
        }
    }
    return false;
}

void World::debugSetUnderwater(bool on) {
    underwaterOverride_ = on;
    inCurrent_ = false;
    if (phase == Phase::Playing) {
        musicCue = player.starTicks > 0 ? MusicCue::Star : roomMusic();
    }
}

MusicCue World::roomMusic() const {
    if (underwater()) return MusicCue::Underwater;
    switch (roomDef().theme) {
        case RoomTheme::Underground: return MusicCue::Underground;
        case RoomTheme::Castle: return MusicCue::Castle;
        default: return MusicCue::Overworld;
    }
}

void World::buildTrampolines(uint8_t roomIndex) {
    // Jumping boards are static per-room objects (SMB1 puts them in the enemy
    // buffer, one 16x32 two-tile object each); a room load resets them idle.
    trampolineCount = 0;
    springAnimating_ = false;
    const LevelDef& d = def();
    for (int i = 0; i < d.trampolineCount && trampolineCount < kMaxTrampolines; ++i) {
        const level_data::TrampolineDef& td = d.trampolines[i];
        if (td.room != roomIndex) continue;
        Trampoline t;
        t.tx = td.x;
        t.ty = td.y;
        trampolines[trampolineCount++] = t;
    }
    for (int i = trampolineCount; i < kMaxTrampolines; ++i) trampolines[i] = Trampoline{};
}

void World::startLevel(LevelId id, bool keepPlayerPower) {
    level = id;
    const LevelDef& d = def();
    const bool keepBig = keepPlayerPower && player.big;
    const bool keepFire = keepPlayerPower && player.fire;
    room = d.startRoom;
    const RoomDef& r = d.rooms[room];
    baseSolid_ = r.solid;
    mapW_ = r.width;
    mapH_ = r.height;

    blockCount = 0;
    enemyCount = 0;
    for (auto& it : items) it = Item{};
    for (auto& f : fireballs) f = Fireball{};
    for (auto& p : popups) p = Popup{};
    for (auto& x : debris) x = Debris{};
    for (auto& fw : fireworks) fw = Firework{};
    for (auto& fl : flames) fl = Flame{};
    fireworksDue_ = 0;
    fireworksLeft_ = 0;
    fireworkTimer_ = 0;
    fireworkLaunchCount_ = 0;
    bossAwake_ = true;
    flameStreamArmed_ = false;
    flameStreamTimer_ = 0;
    flameStreamSpawnCount_ = 0;
    waterFrenzyTimer_ = 0;
    waterFrenzyYIndex_ = 0;
    waterFrenzySpawnCount_ = 0;
    flyingFrenzyTimer_ = 0;
    flyingFrenzySpawnCount_ = 0;
    bulletFrenzyTimer_ = 0;
    bulletFrenzyYIndex_ = 0;
    initCoins();
    initPlatforms();
    loadRoomObjects(room);

    savedBlockCount_ = 0;
    savedEnemyCount_ = 0;
    savedVineCount_ = 0;
    climbVine_ = -1;
    savedRoom_ = room;
    savedCameraX_ = 0.0f;

    player = PlayerState{};
    player.big = keepBig;
    player.fire = keepFire;
    player.width = kPlayerWidth;
    player.height = player.big ? kPlayerBigHeight : kPlayerSmallHeight;
    player.x = static_cast<float>(d.startTileX) * 16.0f + 2.0f;
    player.y = static_cast<float>(d.startFeetY) * 16.0f - static_cast<float>(player.height);
    player.facingRight = true;

    cameraX = 0.0f;
    stompChain = 0;
    stompTimer_ = 0;
    flagGrabbed_ = false;
    ceilingHit_ = false;
    engineMovedPlayer_ = false;
    pendingWarp_ = 0xFF;
    timeTick_ = 0;
    timeLeft = d.timeLimit;
    paused = false;
    freezeTick_ = false;
    checkpointReached_ = false;
    resetLoopState();
    underwaterOverride_ = false;
    inCurrent_ = false;
    phase = Phase::Playing;
    phaseTimer = 0;
    ++levelRevision;
    musicCue = roomMusic();
}

void World::enterTitle() {
    phase = Phase::Title;
    phaseTimer = 0;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.visible = false;
    musicCue = MusicCue::Stop;
    ++levelRevision;
}

const char* World::castleMessageLine(bool ending, uint8_t index) {
    static const char* const kRetainer[kRetainerMessageCount] = {
        "THANK YOU MARIO!", "BUT OUR PRINCESS IS IN", "ANOTHER CASTLE!"};
    static const char* const kEnding[kEndingMessageCount] = {
        "THANK YOU MARIO!", "YOUR QUEST IS OVER.",
        "WE PRESENT YOU A NEW QUEST.", "PUSH BUTTON B", "TO SELECT A WORLD"};
    if (ending) {
        return index < kEndingMessageCount ? kEnding[index] : "";
    }
    return index < kRetainerMessageCount ? kRetainer[index] : "";
}

void World::bootTitle() {
    // Load level 1-1 in the background so the scene has a valid room, then
    // show the single-player title screen. A fresh session has no Hard Mode
    // unlock and world selection starts at 1.
    startLevel(LevelId::World11, false);
    lives = debugLives_ ? debugLives_ : 3;
    score = 0;
    coinsCollected = 0;
    continueAvailable_ = false;
    continueLevel_ = LevelId::World11;
    hardModeUnlocked_ = false;
    hardMode_ = false;
    worldSelect_ = 1;
    enterTitle();
}

void World::startLevelWithCard(LevelId id, bool keepPlayerPower) {
    pendingLevel_ = id;
    pendingKeepPower_ = keepPlayerPower;
    phase = Phase::WorldCard;
    phaseTimer = kWorldCardTicks;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.visible = false;
    musicCue = MusicCue::Stop;
}

void World::startFromTitle(bool continueRun) {
    // SMB1 StartWorld1: PrimaryHardMode follows the world-select unlock for
    // both a new game and an A+Start continue.
    hardMode_ = hardModeUnlocked_;
    LevelId target = LevelId::World11;
    if (continueRun && continueAvailable_) {
        target = continueLevel_;
    } else if (hardModeUnlocked_) {
        // SMB1 world select: the first implemented level of the chosen world
        // (only World 1 exists so far; other worlds fall back to 1-1).
        for (int i = 0; i < static_cast<int>(LevelId::Count); ++i) {
            const LevelId id = static_cast<LevelId>(i);
            if (levelDef(id).world == static_cast<int>(worldSelect_)) {
                target = id;
                break;
            }
        }
    }
    lives = debugLives_ ? debugLives_ : 3;
    score = 0;
    coinsCollected = 0;
    player = PlayerState{};
    prevJump_ = false;
    prevRun_ = false;
    prevStart_ = false;
    prevSelect_ = false;
    continueAvailable_ = false;
    continueLevel_ = LevelId::World11;
    startLevelWithCard(target, false);
}

void World::newGame() {
    lives = debugLives_ ? debugLives_ : 3;
    score = 0;
    coinsCollected = 0;
    player = PlayerState{};
    prevJump_ = false;
    prevRun_ = false;
    prevStart_ = false;
    prevSelect_ = false;
    startLevel(LevelId::World11, false);
}

void World::advanceLevel() {
    if (level == LevelId::World11) {
        // Next level keeps the hero's power form, behind the WORLD card.
        startLevelWithCard(LevelId::World12, true);
    } else if (level == LevelId::World12) {
        startLevelWithCard(LevelId::World13, true);
    } else if (level == LevelId::World13) {
        startLevelWithCard(LevelId::World14, true);
    } else if (level == LevelId::World14) {
        // World 1-4's retainer message moves on to World 2-1, keeping the
        // hero's power form.
        startLevelWithCard(LevelId::World21, true);
    } else if (level == LevelId::World21) {
        startLevelWithCard(LevelId::World22, true);
    } else if (level == LevelId::World22) {
        startLevelWithCard(LevelId::World23, true);
    } else if (level == LevelId::World23) {
        startLevelWithCard(LevelId::World24, true);
    } else if (level == LevelId::World24) {
        // World 2-4's retainer message moves on to World 3-1, keeping the
        // hero's power form.
        startLevelWithCard(LevelId::World31, true);
    } else if (level == LevelId::World31) {
        startLevelWithCard(LevelId::World32, true);
    } else if (level == LevelId::World32) {
        startLevelWithCard(LevelId::World33, true);
    } else if (level == LevelId::World33) {
        startLevelWithCard(LevelId::World34, true);
    } else if (level == LevelId::World34) {
        // World 3-4's retainer message moves on to World 4-1, keeping the
        // hero's power form.
        startLevelWithCard(LevelId::World41, true);
    } else if (level == LevelId::World41) {
        startLevelWithCard(LevelId::World42, true);
    } else if (level == LevelId::World42) {
        startLevelWithCard(LevelId::World43, true);
    } else if (level == LevelId::World43) {
        startLevelWithCard(LevelId::World44, true);
    } else if (level == LevelId::World44) {
        // World 4-4's retainer message moves on to World 5-1, keeping the
        // hero's power form.
        startLevelWithCard(LevelId::World51, true);
    } else if (level == LevelId::World51) {
        startLevelWithCard(LevelId::World52, true);
    } else if (level == LevelId::World52) {
        startLevelWithCard(LevelId::World53, true);
    } else if (level == LevelId::World53) {
        startLevelWithCard(LevelId::World54, true);
    } else if (level == LevelId::World54) {
        // World 5-4's retainer message moves on to World 6-1, keeping the
        // hero's power form.
        startLevelWithCard(LevelId::World61, true);
    } else if (level == LevelId::World61) {
        startLevelWithCard(LevelId::World62, true);
    } else if (level == LevelId::World62) {
        startLevelWithCard(LevelId::World63, true);
    } else if (level == LevelId::World63) {
        startLevelWithCard(LevelId::World64, true);
    } else if (level == LevelId::World64) {
        // World 6-4's retainer message moves on to World 7-1 behind the
        // WORLD 7-1 card, keeping the hero's power form (D9).
        startLevelWithCard(LevelId::World71, true);
    } else if (level == LevelId::World71) {
        startLevelWithCard(LevelId::World72, true);
    } else if (level == LevelId::World72) {
        startLevelWithCard(LevelId::World73, true);
    } else if (level == LevelId::World73) {
        startLevelWithCard(LevelId::World74, true);
    } else if (level == LevelId::World74) {
        // World 7-4's retainer message moves on to World 8-1 behind the
        // WORLD 8-1 card, keeping the hero's power form.
        startLevelWithCard(LevelId::World81, true);
    } else if (level == LevelId::World81) {
        startLevelWithCard(LevelId::World82, true);
    } else if (level == LevelId::World82) {
        startLevelWithCard(LevelId::World83, true);
    } else if (level == LevelId::World83) {
        // World 8-3's flagpole clear moves on to World 8-4 behind the
        // WORLD 8-4 card, keeping the hero's power form.
        startLevelWithCard(LevelId::World84, true);
    } else {
        // World 8-4 ends through castleEnding() (Princess ending, never
        // advanceLevel); any future level falls back to the title, keeping
        // the session Hard Mode unlock / world selection.
        lives = debugLives_ ? debugLives_ : 3;
        score = 0;
        coinsCollected = 0;
        continueAvailable_ = false;
        continueLevel_ = LevelId::World11;
        enterTitle();
    }
}

void World::enterRoom(uint8_t targetRoom, WarpArrival arrival, uint16_t toX, uint8_t toFeetY) {
    const LevelDef& d = def();
    const RoomDef& target = d.rooms[targetRoom];
    const bool toSub = target.subRoom;
    const bool fromSub = roomDef().subRoom;

    if (toSub) {
        savedRoom_ = room;
        savedBlockCount_ = blockCount;
        for (int i = 0; i < blockCount && i < kMaxBlocks; ++i) savedBlocks_[i] = blocks[i];
        savedEnemyCount_ = enemyCount;
        for (int i = 0; i < enemyCount && i < kMaxEnemies; ++i) savedEnemies_[i] = enemies[i];
        savedVineCount_ = vineCount;
        for (int i = 0; i < vineCount && i < kMaxVines; ++i) savedVines_[i] = vines[i];
        savedCameraX_ = cameraX;
        blockCount = 0;
        enemyCount = 0;
        vineCount = 0;
    } else if (fromSub) {
        blockCount = savedBlockCount_;
        for (int i = 0; i < blockCount && i < kMaxBlocks; ++i) blocks[i] = savedBlocks_[i];
        enemyCount = savedEnemyCount_;
        for (int i = 0; i < enemyCount && i < kMaxEnemies; ++i) enemies[i] = savedEnemies_[i];
        vineCount = savedVineCount_;
        for (int i = 0; i < vineCount && i < kMaxVines; ++i) vines[i] = savedVines_[i];
    } else {
        blockCount = 0;
        enemyCount = 0;
        vineCount = 0;
    }

    room = targetRoom;
    baseSolid_ = target.solid;
    mapW_ = target.width;
    mapH_ = target.height;
    if (d.extraCoins != nullptr && d.coinHeavenRoom >= 0 &&
        room == static_cast<uint8_t>(d.coinHeavenRoom)) {
        loadExtraCoins();
    }
    // Every room loads its own block/enemy tables; sub-rooms (bonus / coin
    // rooms) get theirs fresh while the main room's state stays saved.
    if (!fromSub) {
        loadRoomObjects(room);
    } else {
        // The main room's static hazards come back in their idle state.
        buildRoomHazards(room);
    }
    initPlatforms();

    for (auto& it : items) it = Item{};
    for (auto& f : fireballs) f = Fireball{};
    for (auto& p : popups) p = Popup{};
    for (auto& x : debris) x = Debris{};
    for (auto& fw : fireworks) fw = Firework{};
    for (auto& fl : flames) fl = Flame{};
    fireworksDue_ = 0;
    fireworksLeft_ = 0;
    fireworkTimer_ = 0;
    fireworkLaunchCount_ = 0;

    if (arrival == WarpArrival::DropFromTop) {
        player.x = static_cast<float>(toX) * 16.0f + 2.0f;
        player.y = -static_cast<float>(player.height);
        cameraX = 0.0f;
    } else {
        player.x = static_cast<float>(toX) * 16.0f - static_cast<float>(player.width) * 0.5f;
        player.y = static_cast<float>(toFeetY) * 16.0f - static_cast<float>(player.height);
        float targetCam = player.x + static_cast<float>(player.width) * 0.5f - kCameraAnchor;
        const float maxCam = static_cast<float>(mapW_ * 16 - kScreenW);
        if (targetCam < 0.0f) targetCam = 0.0f;
        if (targetCam > maxCam) targetCam = maxCam;
        cameraX = targetCam;
    }
    savedCameraX_ = cameraX;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.onGround = false;
    player.crouching = false;
    player.skidding = false;
    player.facingRight = true;
    player.visible = true;
    player.swimTimer = 0;
    player.climbing = false;
    climbVine_ = -1;
    phase = Phase::Playing;
    phaseTimer = 0;
    stompChain = 0;
    stompTimer_ = 0;
    flagGrabbed_ = false;
    ceilingHit_ = false;
    pendingWarp_ = 0xFF;
    underwaterOverride_ = false;
    inCurrent_ = false;
    waterFrenzyTimer_ = 0;
    waterFrenzyYIndex_ = 0;
    waterFrenzySpawnCount_ = 0;
    flyingFrenzyTimer_ = 0;
    flyingFrenzySpawnCount_ = 0;
    resetLoopState();
    // SMB1 skips page loop commands the area parser has already passed: a warp
    // that lands right of an earlier trigger (World 8-4 forward pipes) must
    // not fire that loop on the next tick.
    {
        const float cx = player.x + static_cast<float>(player.width) * 0.5f;
        for (int i = 0; i < d.loopCount && i < kMaxLoops; ++i) {
            const LoopDef& lp = d.loops[i];
            if (lp.room == room &&
                cx >= static_cast<float>(lp.triggerTileX) * 16.0f) {
                loopArmed_[i] = false;
            }
        }
    }
    ++levelRevision;
    musicCue = player.starTicks > 0 ? MusicCue::Star : roomMusic();
}

void World::applyWarp(const WarpDef& warp) {
    enterRoom(warp.toRoom, warp.arrival, warp.toX, warp.toFeetY);
}

// ---------------------------------------------------------------------------
// Queries / helpers
// ---------------------------------------------------------------------------

bool World::canStandTall() const {
    const int standH = player.big ? kPlayerBigHeight : kPlayerSmallHeight;
    if (player.height >= standH) return true;
    const float feet = player.y + static_cast<float>(player.height);
    const float standTop = feet - static_cast<float>(standH);
    const int c0 = static_cast<int>(std::floor((player.x + 0.01f) / 16.0f));
    const int c1 = static_cast<int>(std::floor(
        (player.x + static_cast<float>(player.width) - 0.01f) / 16.0f));
    const int r0 = static_cast<int>(std::floor((standTop + 0.01f) / 16.0f));
    const int r1 = static_cast<int>(std::floor((player.y - 0.01f) / 16.0f));
    for (int r = r0; r <= r1; ++r) {
        for (int c = c0; c <= c1; ++c) {
            if (isCellSolid(c, r)) return false;
        }
    }
    return true;
}

bool World::isCellSolid(int tx, int ty) const {
    if (tx < 0 || tx >= mapW_) return true;
    if (ty < 0) return false;
    if (ty >= mapH_) return false;
    int bi = findBlock(tx, ty);
    if (bi >= 0) {
        return blocks[bi].state != BlockState::Broken;
    }
    for (int i = 0; i < trampolineCount; ++i) {
        const Trampoline& t = trampolines[i];
        if (tx == t.tx && (ty == t.ty || ty == t.ty + 1)) return true;
    }
    if (isBridgeSolid(tx, ty)) return true;
    if (isCoralSolid(tx, ty)) return true;
    if (isCannonSolid(tx, ty)) return true;
    return baseSolid_[ty * mapW_ + tx] != 0;
}

bool World::canShiftPlayerX(float dx) const {
    // Keeps the current pull from pushing the hero into a solid tile.
    const float nx = player.x + dx;
    const int col = static_cast<int>(std::floor(
        (dx > 0.0f ? nx + static_cast<float>(player.width) - 0.01f : nx + 0.01f) / 16.0f));
    const int r0 = static_cast<int>(std::floor((player.y + 0.01f) / 16.0f));
    const int r1 = static_cast<int>(std::floor(
        (player.y + static_cast<float>(player.height) - 0.01f) / 16.0f));
    for (int r = r0; r <= r1; ++r) {
        if (isCellSolid(col, r)) return false;
    }
    return true;
}

int World::findBlock(int tx, int ty) const {
    for (int i = 0; i < blockCount; ++i) {
        if (blocks[i].tx == tx && blocks[i].ty == ty) return i;
    }
    return -1;
}

bool World::overlapPlayer(float x, float y, int w, int h) const {
    return overlapsHurt(playerHurtBox(player), {x, y, w, h});
}

void World::teleportPlayerFeet(float x, float feetY) {
    player.x = x;
    player.y = feetY - static_cast<float>(player.height);
    player.vx = 0.0f;
    player.vy = 0.0f;
}

void World::debugStartInLevel(LevelId id) {
    lives = debugLives_ ? debugLives_ : 3;
    score = 0;
    coinsCollected = 0;
    player = PlayerState{};
    prevJump_ = false;
    prevRun_ = false;
    prevStart_ = false;
    prevSelect_ = false;
    startLevel(id, false);
}

void World::debugStartInRoom(LevelId id, uint8_t roomIndex) {
    debugStartInLevel(id);
    const LevelDef& d = def();
    if (roomIndex >= d.roomCount || roomIndex == room) return;
    for (int i = 0; i < d.warpCount; ++i) {
        const WarpDef& w = d.warps[i];
        if (w.toRoom != roomIndex) continue;
        if (w.fromRoom != room && w.fromRoom < d.roomCount) {
            // Prepare the source room fresh so sub-rooms get its state saved.
            room = w.fromRoom;
            const RoomDef& r = d.rooms[room];
            baseSolid_ = r.solid;
            mapW_ = r.width;
            mapH_ = r.height;
            loadRoomObjects(room);
            initPlatforms();
            savedBlockCount_ = 0;
            savedEnemyCount_ = 0;
            ++levelRevision;
        }
        applyWarp(w);
        return;
    }
    enterRoom(roomIndex, WarpArrival::DropFromTop, 2, 0);
}

void World::debugRevealEnemies() {
    for (int i = 0; i < enemyCount && i < kMaxEnemies; ++i) {
        Enemy& e = enemies[i];
        e.spawned = true;
        e.animTicks = 0;
        e.timer = 0;
        if (e.type == EnemyType::PiranhaPlant) {
            e.state = EnemyState::Piranha;
            e.dir = 0;
            e.w = 16;
            e.h = static_cast<int>(kPiranhaHeight);
            e.x = static_cast<float>(e.spawnX + 1) * 16.0f - 8.0f;
            e.y = static_cast<float>(e.spawnFeetRow) * 16.0f -
                  static_cast<float>(kPiranhaHeight);
            e.emerge = kPiranhaHeight;
            e.piranhaStage = 2;
            continue;
        }
        e.state = EnemyState::Walk;
        e.dir = -1;
        e.w = kGoombaW;
        const bool smallFoe = (e.type == EnemyType::Goomba ||
                               e.type == EnemyType::CheepRed ||
                               e.type == EnemyType::CheepGray ||
                               e.type == EnemyType::Blooper ||
                               e.type == EnemyType::Buzzy ||
                               e.type == EnemyType::Spiny);
        e.h = smallFoe ? kGoombaH : kKoopaH;
        // Single enemies stand at their column; grouped enemies are shown
        // near their trigger column, spaced 24 px like the SMB1 group spawn.
        e.x = (e.spawnGroup == 0)
            ? static_cast<float>(e.spawnX) * 16.0f + 1.0f
            : static_cast<float>(e.spawnX) * 16.0f +
                  24.0f * static_cast<float>(e.spawnGroup - 1);
        e.y = static_cast<float>(e.spawnFeetRow) * 16.0f -
              static_cast<float>(e.h);
        e.baseY = e.y;
        e.vx = 0.0f;
        e.vy = 0.0f;
    }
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
    ++blockRevision;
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
        if (e.type == EnemyType::Spiny) continue;  // SMB1 block bump cannot kill Spinies
        const float feet = e.y + static_cast<float>(e.h);
        if (std::fabs(feet - top) <= 3.0f && e.x + static_cast<float>(e.w) > left && e.x < right) {
            e.state = EnemyState::Dead;
            addScorePopup(enemyPoints(e.type), e.x + 7.0f, e.y);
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

        case BlockKind::StarBrick:
            // Item brick: turns into a used block on the first hit from below
            // (never breaks, even for the big hero).
            if (b.state == BlockState::Active) {
                b.state = BlockState::Used;
                b.bumpTimer = 8;
                spawnItem(ItemType::Star, tx, ty);
                emitSfx(Sfx::PowerupAppear);
                bumpEnemiesOnBlock(tx, ty);
            } else {
                b.bumpTimer = 4;
                emitSfx(Sfx::Bump);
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

        case BlockKind::HiddenCoin:
            // SMB1 hidden coin block: invisible until bumped from below, then
            // one coin and a used block.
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

        case BlockKind::PowerBrick:
            // Item brick (B-power): releases the power-up on the first hit
            // and turns into a used block; never breaks.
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

        case BlockKind::OneUpBrick:
            // Item brick (B-1up): releases a 1-Up mushroom on the first hit.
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

        case BlockKind::VineBrick:
            // Item brick with a beanstalk: the first hit grows the vine from
            // the block top and turns the block into a used block.
            if (b.state == BlockState::Active) {
                b.state = BlockState::Used;
                b.bumpTimer = 8;
                spawnVine(tx, ty);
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
    // SMB1 has one power-up object slot (enemy slot 5): releasing a new item
    // removes the previous one. Coins are not items and are unaffected.
    for (auto& old : items) old.active = false;
    Item& it = items[0];
    it.type = type;
    it.w = 12;
    it.h = 14;
    it.x = static_cast<float>(tx) * 16.0f + 2.0f;
    it.y = static_cast<float>(ty) * 16.0f;
    // SMB1 SetupPowerUp / GrowThePowerUp: the item rises first; movement is
    // enabled when the emergence finishes (stepItems starts it moving right).
    it.vx = 0.0f;
    it.vy = 0.0f;
    it.emerge = static_cast<uint8_t>(it.h);
    it.active = true;
    it.moving = (type != ItemType::FireFlower);
}

// ---------------------------------------------------------------------------
// Tick: begin
// ---------------------------------------------------------------------------

void World::beginTick(const InputState& input) {
    // SMB1 pipe-intro area (World 1-2 start): autonomous animation. The hero
    // walks right into the side pipe on his own; player input is ignored
    // until the warp to the underground room.
    InputState in = input;
    if (phase == Phase::Playing && def().autoIntro && room == def().startRoom) {
        in = InputState{};
        in.right = true;
    }
    input_ = in;
    sfxCount = 0;
    ceilingHit_ = false;
    engineMovedPlayer_ = false;
    freezeTick_ = false;

    const bool jumpPressed = in.jump && !prevJump_;
    const bool runPressed = in.run && !prevRun_;
    const bool startPressed = in.start && !prevStart_;
    const bool selectPressed = in.select && !prevSelect_;
    prevJump_ = in.jump;
    prevRun_ = in.run;
    prevStart_ = in.start;
    prevSelect_ = in.select;

    // S10 single-player pause: Start toggles it during play (edge-triggered);
    // both the pause and the resume tick are frozen so no rules time passes
    // while the pause sound plays, and held inputs cannot move the hero.
    if (phase == Phase::Playing) {
        // Debug invincibility toggle (Select, unused in single-player play):
        // edge-triggered, feedback through the pause tone, HUD shows DEBUG.
        if (selectPressed) {
            debugInvincible_ = !debugInvincible_;
            emitSfx(Sfx::Pause);
        }
        if (startPressed) {
            paused = !paused;
            freezeTick_ = true;
            emitSfx(Sfx::Pause);
            return;
        }
        if (paused) {
            freezeTick_ = true;
            return;
        }
    }

    if (phase == Phase::LevelComplete && startPressed) {
        advanceLevel();
        return;
    }
    if (phase == Phase::Title) {
        // Single-player title: Start starts a new game, A+Start continues
        // from the last Game Over (start of the saved world). Once the new
        // quest is unlocked (world 8 ending), B cycles the world selection.
        if (startPressed) {
            startFromTitle(in.jump);
        } else if (hardModeUnlocked_ && runPressed) {
            worldSelect_ = static_cast<uint8_t>((worldSelect_ % 8) + 1);
        }
        return;
    }
    if (phase == Phase::GameOver && startPressed) {
        enterTitle();
        return;
    }
    if (phase == Phase::CastleMessage) {
        // SMB1 PlayerEndWorld: after the world-8 Princess ending, B enables
        // the world select (Hard Mode / New Quest) and returns to the title.
        if (ending_ && castleMsgStage_ + 1 >= kEndingMessageCount && runPressed) {
            hardModeUnlocked_ = true;
            hardMode_ = false;
            enterTitle();
        }
        return;
    }

    if (phase != Phase::Playing) {
        return;
    }

    springJumpPressed_ = jumpPressed;
    stepPlatforms();

    if (springAnimating_) {
        // SMB1 JumpspringHandler: while the board cycles, the hero's own
        // horizontal and vertical movement is suspended; the board moves him.
        // His horizontal speed stays frozen for the launch (SMB1 keeps it).
        player.vy = 0.0f;
        player.onGround = false;
        return;
    }

    if (player.climbing) {
        stepClimb(in, jumpPressed);
        return;
    }
    // SMB1 HandleClimbing: Up or Down while overlapping a grown vine grabs
    // it (the rules then move the hero directly, like the jumping board).
    if (in.up || in.down) {
        const int vi = findClimbVine();
        if (vi >= 0) {
            player.climbing = true;
            climbVine_ = static_cast<int8_t>(vi);
            player.onGround = false;
            stepClimb(in, jumpPressed);
            return;
        }
    }

    const bool swim = underwater();
    const Current* cur = nullptr;
    inCurrent_ = false;
    if (swim) {
        // SMB1 ProcessWhirlpools: membership by the hero's hitbox left edge
        // inside [left extent, right extent]; slots are scanned last to first.
        for (int i = currentCount - 1; i >= 0; --i) {
            const Current& c = currents[i];
            if (player.x >= c.left() && player.x <= c.right()) {
                cur = &c;
                inCurrent_ = true;
                break;
            }
        }
    }

    MotionInput mi;
    mi.moveDir = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    mi.run = in.run;
    mi.jumpHeld = in.jump;
    mi.jumpPressed = jumpPressed;
    mi.down = in.down;
    mi.big = player.big;
    mi.underwater = swim;
    mi.inCurrent = inCurrent_;
    mi.y = player.y;

    MotionState ms;
    ms.vx = player.vx;
    ms.vy = player.vy;
    ms.onGround = player.onGround;
    ms.crouching = player.crouching;
    ms.skidding = player.skidding;
    ms.facingRight = player.facingRight;
    ms.swimTimer = player.swimTimer;

    stepMotion(ms, mi);

    // Crouch changes the hitbox height; keep the feet planted. Releasing Down
    // under a one-tile ceiling keeps the hero crouched until there is headroom.
    if (!ms.crouching && player.crouching && !canStandTall()) {
        // Stay crouched (16 px); ms.crouching already drove normal movement.
    } else {
        player.crouching = ms.crouching;
    }
    const int targetH = player.crouching
        ? kPlayerCrouchHeight
        : (player.big ? kPlayerBigHeight : kPlayerSmallHeight);
    if (targetH != player.height) {
        const float bottom = player.y + static_cast<float>(player.height);
        player.height = targetH;
        player.y = bottom - static_cast<float>(targetH);
    }

    player.skidding = ms.skidding;
    player.facingRight = ms.facingRight;
    player.vx = ms.vx;
    player.vy = ms.vy;
    player.onGround = ms.onGround;
    player.swimTimer = ms.swimTimer;

    // Ground travel for the walk/run cycle: only grounded, non-skidding motion
    // counts (the scene maps it to frames every kFrameDistancePx).
    if (player.onGround && !player.skidding && std::fabs(player.vx) > 0.1f) {
        player.animDistance += std::fabs(player.vx);
    }

    if (ms.justJumped) {
        emitSfx(player.big ? Sfx::JumpBig : Sfx::JumpSmall);
    }
    if (ms.justSwam) {
        // SMB1 queues Sfx_EnemyStomp for a swim stroke.
        emitSfx(Sfx::Stomp);
    }

    if (cur != nullptr && (frameCounter_ & 1) == 0) {
        // SMB1 WhirlpoolActivate: every other frame the hero is pulled 1 px
        // toward the current centre (never into a solid tile).
        const float dx = (player.x < cur->center()) ? 1.0f : -1.0f;
        if (canShiftPlayerX(dx)) player.x += dx;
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
        const int bi = findBlock(c, row);
        if (bi < 0) continue;
        // A broken brick is no longer solid: the head passed through it and
        // hit the next overlapping column (e.g. the corner of a neighbouring
        // brick). Skip it instead of consuming the bump with a no-op.
        if (blocks[bi].state == BlockState::Broken) continue;
        bumpBlockAt(c, row);
        return;
    }
}

void World::afterPlayerMove(float x, float y, bool onGround, bool onCeiling, bool onWall) {
    if (phase != Phase::Playing) return;
    engineMovedPlayer_ = true;
    if (underwater() && y < kSwimSurfaceY) {
        // SMB1 keeps the hero from swimming above the water surface ($14).
        y = kSwimSurfaceY;
        if (player.vy < 0.0f) player.vy = 0.0f;
    }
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

void World::stepWaterFrenzy() {
    // SMB1 BulletBillCheepCheep in a water area: the area frenzy objects
    // (World 2-2 cols 80/96, stop col 192) keep a water room spawning
    // swimming Cheep-cheeps from the right screen extent every 0x20 ticks.
    const LevelDef& d = def();
    if (d.waterFrenzyRoom < 0 || room != d.waterFrenzyRoom) return;
    if (!underwater()) return;
    if (cameraX < static_cast<float>(d.waterFrenzyStartX) * 16.0f) return;
    if (d.waterFrenzyStopX >= 0 &&
        cameraX >= static_cast<float>(d.waterFrenzyStopX) * 16.0f) return;
    if (waterFrenzyTimer_ > 0) {
        --waterFrenzyTimer_;
        return;
    }
    int active = 0;
    for (int i = 0; i < enemyCount; ++i) {
        const Enemy& e = enemies[i];
        if (e.spawned && e.state == EnemyState::Walk &&
            (e.type == EnemyType::CheepGray ||
             e.type == EnemyType::CheepRed)) {
            ++active;
        }
    }
    if (active >= (secondaryHard() ? kWaterFrenzyMaxCheepsHard
                                   : kWaterFrenzyMaxCheeps)) return;
    int slot = -1;
    for (int i = 0; i < enemyCount; ++i) {
        if (enemies[i].state == EnemyState::Dead) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (enemyCount >= kMaxEnemies) return;
        slot = enemyCount++;
    }
    Enemy& e = enemies[slot];
    e = Enemy{};
    e.type = (waterFrenzySpawnCount_ & 1) ? EnemyType::CheepRed
                                          : EnemyType::CheepGray;
    ++waterFrenzySpawnCount_;
    e.state = EnemyState::Walk;
    e.spawned = true;
    e.spawnRoom = room;
    e.dir = -1;
    e.w = kCheepW;
    e.h = kCheepH;
    e.x = cameraX + static_cast<float>(kScreenW) + kWaterFrenzyEdgeOffset;
    e.y = kWaterFrenzyYPos[waterFrenzyYIndex_ & 7] + 8.0f;
    e.baseY = e.y;
    e.vy = -kCheepWaveSpeed;
    ++waterFrenzyYIndex_;
    // Reaches 0 after kWaterFrenzyInterval ticks (the spawn tick counts as 0).
    waterFrenzyTimer_ = kWaterFrenzyInterval - 1;
}

void World::stepBulletBillFrenzy() {
    // SMB1 BulletBillCheepCheep / DoBulletBills: the `$17` frenzy objects
    // (World 5-3 cols 18 and 82, Stop_Frenzy at col 141) fire Bullet Bills
    // from 32 px past the right screen edge (Enemy17YPosData + 8 px) one at
    // a time on the shared 32-tick FrenzyEnemyTimer. A bill already in flight
    // holds the timer at 0 so the next one launches the tick after it leaves
    // the screen (or is defeated).
    const LevelDef& d = def();
    if (d.bulletFrenzyRoom < 0 || room != d.bulletFrenzyRoom) return;
    if (cameraX < static_cast<float>(d.bulletFrenzyStartX) * 16.0f) return;
    if (d.bulletFrenzyStopX >= 0 &&
        cameraX >= static_cast<float>(d.bulletFrenzyStopX) * 16.0f) {
        return;
    }
    if (bulletFrenzyTimer_ > 0) {
        --bulletFrenzyTimer_;
        return;
    }
    int active = 0;
    for (int i = 0; i < enemyCount; ++i) {
        const Enemy& e = enemies[i];
        if (e.spawned && e.state == EnemyState::Walk &&
            e.type == EnemyType::BulletBill) {
            ++active;
        }
    }
    if (active > 0) return;
    int slot = -1;
    for (int i = 0; i < enemyCount; ++i) {
        if (enemies[i].state == EnemyState::Dead) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (enemyCount >= kMaxEnemies) return;
        slot = enemyCount++;
    }
    Enemy& e = enemies[slot];
    e = Enemy{};
    e.type = EnemyType::BulletBill;
    e.state = EnemyState::Walk;
    e.spawned = true;
    e.spawnRoom = room;
    e.w = kBulletBillW;
    e.h = kBulletBillH;
    e.dir = -1;
    e.x = cameraX + static_cast<float>(kScreenW) + kBulletBillFrenzyEdgeOffset;
    // Enemy17YPosData entry + 8 px (CheckpointEnemyID); the 14 px hitbox is
    // centred in the 16 px cell (+1 px).
    e.y = kBulletBillFrenzyYPos[bulletFrenzyYIndex_ & 7] + 8.0f +
          kBulletBillBarrelCenterOffset;
    e.baseY = e.y;
    e.vx = -kBulletBillSpeed;
    e.vy = 0.0f;
    ++bulletFrenzyYIndex_;
    emitSfx(Sfx::Firework);
    // Reaches 0 after kBulletBillFrenzyInterval ticks (the spawn tick counts
    // as 0).
    bulletFrenzyTimer_ = kBulletBillFrenzyInterval - 1;
}

void World::stepFlyingFrenzy() {
    // SMB1 InitFlyingCheepCheep (World 2-3 `$14` FrenzyEnemyBuffer): the
    // area frenzy objects at cols 26/137 keep airborne red Cheep-cheeps
    // leaping in from below the screen until the col 197 Stop_Frenzy stone
    // steps. At most 3 in the air (4 in Hard Mode); each spawn is offset
    // from the hero by one FlyCCXPositionData entry and starts the next
    // FlyCCTimerData countdown.
    const LevelDef& d = def();
    if (d.flyingFrenzyRoom < 0 || room != d.flyingFrenzyRoom) return;
    if (cameraX < static_cast<float>(d.flyingFrenzyStartX) * 16.0f) return;
    if (d.flyingFrenzyStopX >= 0 &&
        cameraX >= static_cast<float>(d.flyingFrenzyStopX) * 16.0f) return;
    if (flyingFrenzyTimer_ > 0) {
        --flyingFrenzyTimer_;
        return;
    }
    int active = 0;
    for (int i = 0; i < enemyCount; ++i) {
        const Enemy& e = enemies[i];
        if (e.type == EnemyType::CheepRed && e.state == EnemyState::Walk) {
            ++active;
        }
    }
    if (active >= (secondaryHard() ? kFlyingCheepMaxHard : kFlyingCheepMax)) return;
    int slot = -1;
    for (int i = 0; i < enemyCount; ++i) {
        if (enemies[i].state == EnemyState::Dead) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (enemyCount >= kMaxEnemies) return;
        slot = enemyCount++;
    }
    const uint8_t k = flyingFrenzySpawnCount_;
    ++flyingFrenzySpawnCount_;
    Enemy& e = enemies[slot];
    e = Enemy{};
    e.type = EnemyType::CheepRed;
    e.state = EnemyState::Walk;
    e.spawned = true;
    e.spawnRoom = room;
    const bool fromRight = ((k & 1) == 0);
    const float off = kFlyingFrenzyOffsets[k & 15];
    e.dir = fromRight ? -1 : 1;
    e.w = kCheepW;
    e.h = kCheepH;
    e.x = player.x + (fromRight ? off : -off);
    e.y = kCheepLeapSpawnY;
    e.baseY = e.y;
    e.vx = static_cast<float>(e.dir) * kCheepLeapSpeedX;
    e.vy = -kCheepLeapSpeedUp;
    e.animTicks = 0;
    e.timer = 0;
    // Reaches 0 after FlyCCTimerData ticks (the spawn tick counts as 0).
    flyingFrenzyTimer_ =
        static_cast<uint8_t>(kFlyingFrenzyTimers[k & 3] - 1);
}

bool World::eraseIfOffscreen(Enemy& e) {
    // SMB1 OffscreenBoundsCheck (RunNormalEnemies, after the enemy movement):
    // normal enemies are erased once they are more than 72 px past the screen
    // edge (left or right). Hammer Bro and Piranha Plant use a 16 px left
    // margin; Piranha Plant and the Spiny egg are not erased on the right
    // side; FlyingCheepCheep is skipped entirely. The port's canvas is 240 px
    // wide (NES 256) with the same 72 px margins. Bullet Bills already run
    // their own SMB1 OffscreenBoundsCheck-equivalent in their handler.
    if (e.state == EnemyState::Inactive || e.state == EnemyState::Dead) {
        return false;
    }
    if (e.type == EnemyType::CheepRed && !underwater()) return false;
    if (e.type == EnemyType::BulletBill) return false;
    const float leftMargin =
        (e.type == EnemyType::HammerBro || e.type == EnemyType::PiranhaPlant)
            ? 16.0f : 72.0f;
    if (e.x < cameraX - leftMargin) {
        e.state = EnemyState::Dead;
        return true;
    }
    if (e.x >= cameraX + static_cast<float>(kScreenW) + 72.0f) {
        const bool exemptRight =
            e.type == EnemyType::PiranhaPlant ||
            (e.type == EnemyType::Spiny && e.spinyEgg);
        if (!exemptRight) {
            e.state = EnemyState::Dead;
            return true;
        }
    }
    return false;
}

void World::stepEnemies() {
    stepWaterFrenzy();
    stepFlyingFrenzy();
    stepBulletBillFrenzy();
    for (int i = 0; i < enemyCount; ++i) {
        Enemy& e = enemies[i];
        if (!e.spawned) {
            // SMB1: an enemy appears once the screen's right edge plus 48 px
            // reaches its column. Singles appear at their column's left edge;
            // groups appear at the screen's right edge, 24 px apart.
            const float trigger = cameraX + static_cast<float>(kScreenW) + 48.0f;
            if (static_cast<float>(e.spawnX) * 16.0f <= trigger) {
                if (e.type == EnemyType::Lakitu) {
                    // SMB1 Lakitu frenzy: the cloud always appears 32 px past
                    // the right screen edge at Y = $20 (PutAtRightExtent).
                    // Stop_Frenzy (lakituStopX) ends new spawns from there on.
                    if (lakituSpawnStopped()) continue;
                    e.spawned = true;
                    activateLakitu(e);
                    continue;
                }
                if (e.type == EnemyType::CheepRed && !underwater()) {
                    // Red leaping Cheep-cheep (SMB1 FlyingCheepCheep): starts
                    // below the screen; at most kFlyingCheepMax in the air.
                    int inAir = 0;
                    for (int j = 0; j < enemyCount; ++j) {
                        if (enemies[j].type == EnemyType::CheepRed &&
                            enemies[j].state == EnemyState::Walk) {
                            ++inAir;
                        }
                    }
                    if (inAir >= (secondaryHard() ? kFlyingCheepMaxHard : kFlyingCheepMax)) {
                        continue;  // retry next tick
                    }
                    e.spawned = true;
                    e.animTicks = 0;
                    e.timer = 0;
                    e.state = EnemyState::Walk;
                    e.w = kCheepW;
                    e.h = kCheepH;
                    // Deterministic stand-ins for SMB1's LFSR choices: even
                    // spawn columns leap from the hero's right (moving left),
                    // odd columns from the left; the offset cycles through
                    // SMB1 FlyCCXPositionData (0x80, 0x30, 0x40).
                    const bool fromRight = ((e.spawnX & 1) == 0);
                    const float off = kCheepLeapOffsets[(e.spawnX >> 1) % 3];
                    e.dir = fromRight ? -1 : 1;
                    e.x = player.x + (fromRight ? off : -off);
                    e.y = kCheepLeapSpawnY;
                    e.vx = static_cast<float>(e.dir) * kCheepLeapSpeedX;
                    e.vy = -kCheepLeapSpeedUp;
                    continue;
                }
                e.spawned = true;
                e.animTicks = 0;
                e.timer = 0;
                if (e.type == EnemyType::PiranhaPlant) {
                    e.state = EnemyState::Piranha;
                    e.dir = 0;
                    e.w = 16;
                    e.h = static_cast<int>(kPiranhaHeight);
                    e.x = static_cast<float>(e.spawnX + 1) * 16.0f - 8.0f;
                    e.y = static_cast<float>(e.spawnFeetRow) * 16.0f;
                    e.emerge = 0;
                    e.piranhaStage = 0;
                    continue;
                }
                e.state = EnemyState::Walk;
                e.dir = -1;
                e.w = kGoombaW;
                const bool smallFoe = (e.type == EnemyType::Goomba ||
                                       e.type == EnemyType::CheepRed ||
                                       e.type == EnemyType::CheepGray ||
                                       e.type == EnemyType::Blooper ||
                                       e.type == EnemyType::Buzzy ||
                                       e.type == EnemyType::Spiny);
                e.h = smallFoe ? kGoombaH : kKoopaH;
                e.x = (e.spawnGroup == 0)
                    ? static_cast<float>(e.spawnX) * 16.0f + 1.0f
                    : cameraX + static_cast<float>(kScreenW) +
                          24.0f * static_cast<float>(e.spawnGroup - 1);
                e.y = static_cast<float>(e.spawnFeetRow) * 16.0f - static_cast<float>(e.h);
                e.baseY = e.y;
                e.vx = 0.0f;
                e.vy = 0.0f;
                e.swimState = 0;
                e.floatTimer = 0;
                if (e.type == EnemyType::CheepGray ||
                    (e.type == EnemyType::CheepRed && underwater())) {
                    // Swimming Cheep-cheep: left swim with a vertical wave,
                    // starting upward (SMB1 CheepCheepMoveMFlag bit clear).
                    e.vy = -kCheepWaveSpeed;
                } else if (e.type == EnemyType::Blooper) {
                    const float pcx = player.x + static_cast<float>(player.width) * 0.5f;
                    const float ecx = e.x + static_cast<float>(e.w) * 0.5f;
                    e.dir = (pcx >= ecx) ? 1 : -1;
                } else if (e.type == EnemyType::HammerBro) {
                    // SMB1 InitHammerBro: walking timer starts at $80/$50
                    // interval ticks (SecondaryHardMode $50); the jump timer
                    // starts at 0 so the first ProcHammerBro tick hops
                    // immediately; the throwing timer starts at 0 so a hammer
                    // is readied on the second tick.
                    e.hammerWalkTimer = secondaryHard()
                        ? kHammerBroWalkTicksHard : kHammerBroWalkTicks;
                    e.hammerJumpTimer = 0;
                    e.hammerThrowTimer = 0;
                    e.hammerAirTimer = 0;
                    e.hammerJumping = false;
                    e.dir = (e.x < player.x) ? 1 : -1;
                }
            } else {
                continue;
            }
        }
        // A defeated Lakitu (Squashed -> Inactive) reappears at the right
        // extent once its respawn countdown expires (SMB1 Lakitu frenzy).
        if (e.type == EnemyType::Lakitu && e.state == EnemyState::Inactive &&
            e.spawned) {
            if (e.lakituRespawnTimer > 0 && --e.lakituRespawnTimer == 0 &&
                !lakituSpawnStopped()) {
                activateLakitu(e);
            }
            continue;
        }
        if (e.type == EnemyType::PiranhaPlant) {
            if (e.state == EnemyState::Piranha) stepPiranha(e);
            continue;
        }
        // Red Koopa Paratroopa hovers up and down in place (32 px patrol).
        if (e.type == EnemyType::ParatroopaRed && e.state == EnemyState::Walk) {
            const int phase = static_cast<int>(e.animTicks % 128);
            const float off = (phase < 64)
                ? static_cast<float>(phase) * 0.5f
                : static_cast<float>(128 - phase) * 0.5f;
            e.y = e.baseY + off;
            ++e.animTicks;
            continue;
        }
        if (e.type == EnemyType::ParatroopaGreenFly &&
            e.state == EnemyState::Walk) {
            stepFlyingParatroopa(e);
            continue;
        }
        if (e.state == EnemyState::Inactive || e.state == EnemyState::Dead) continue;
        if (e.state == EnemyState::Squashed) {
            if (e.type == EnemyType::HammerBro ||
                e.type == EnemyType::Lakitu ||
                e.type == EnemyType::BulletBill) {
                // SMB1 EnemyStomped -> SetStun + d5 defeated state: the Hammer
                // Bro / Lakitu / Bullet Bill tumbles straight down
                // (MoveDefeatedEnemy: gravity $3D/256, max 3, no horizontal
                // speed) and leaves the screen. A Lakitu then waits to respawn
                // at the right extent.
                e.vy += kHammerBroGravity;
                if (e.vy > kHammerBroMaxFall) e.vy = kHammerBroMaxFall;
                e.y += e.vy;
                ++e.animTicks;
                if (e.y > 260.0f) {
                    if (e.type == EnemyType::Lakitu) {
                        e.state = EnemyState::Inactive;
                        e.lakituRespawnTimer = kLakituRespawnTicks;
                    } else {
                        e.state = EnemyState::Dead;
                    }
                }
                continue;
            }
            ++e.timer;
            if (e.timer >= kSquashTicks) e.state = EnemyState::Dead;
            continue;
        }
        if (e.type == EnemyType::CheepRed && !underwater() &&
            e.state == EnemyState::Walk) {
            // SMB1 MoveFlyingCheepCheep: a free arc from below the screen (no
            // tile collision); gravity 0x0D/256 with a 5 px/tick fall cap.
            e.vy += kCheepLeapGravity;
            if (e.vy > kCheepLeapMaxFall) e.vy = kCheepLeapMaxFall;
            e.x += e.vx;
            e.y += e.vy;
            ++e.animTicks;
            if (e.y > 260.0f) e.state = EnemyState::Dead;
            continue;
        }
        if ((e.type == EnemyType::CheepGray || e.type == EnemyType::CheepRed ||
             e.type == EnemyType::Blooper) && e.state == EnemyState::Walk) {
            // Underwater swimmers ignore tile terrain (SMB1 updates the
            // coordinates directly) and despawn past the screen edges.
            if (e.type == EnemyType::Blooper) {
                stepBlooper(e);
            } else {
                const float speed = (e.type == EnemyType::CheepGray)
                    ? kCheepSwimSlow : kCheepSwimFast;
                e.x -= speed;
                e.y += e.vy;
                if (e.y <= e.baseY - kCheepWaveRange) {
                    e.vy = kCheepWaveSpeed;
                } else if (e.y >= e.baseY + kCheepWaveRange) {
                    e.vy = -kCheepWaveSpeed;
                }
                ++e.animTicks;
            }
            // Despawn once the swimmer scrolls off the left edge (they may
            // spawn up to 48 px past the right edge, like SMB1 enemies).
            if (e.x + static_cast<float>(e.w) < cameraX - 16.0f) {
                e.state = EnemyState::Dead;
            }
            continue;
        }
        if (e.type == EnemyType::HammerBro && e.state == EnemyState::Walk) {
            stepHammerBro(e, i);
            continue;
        }
        if (e.type == EnemyType::Lakitu && e.state == EnemyState::Walk) {
            stepLakitu(e);
            continue;
        }
        if (e.type == EnemyType::Spiny && e.spinyEgg) {
            stepSpinyEgg(e);
            continue;
        }
        if (e.type == EnemyType::BulletBill && e.state == EnemyState::Walk) {
            // SMB1 BulletBillHandler: straight horizontal flight at
            // BulletBillXSpdData $18/$E8 (1.5 px/tick), no gravity or terrain
            // collision; erased past the off-screen bounds.
            e.vx = static_cast<float>(e.dir) * kBulletBillSpeed;
            e.x += e.vx;
            ++e.animTicks;
            // SMB1 OffscreenBoundsCheck: the right bound leaves room for the
            // frenzy's PutAtRightExtent spawn 32 px off-screen when the bill
            // heads left into view.
            const float rightMargin = (e.dir < 0) ? kBulletBillFrenzyEdgeOffset
                                                  : kBulletBillOffscreen;
            if (e.x + static_cast<float>(e.w) <
                    cameraX - kBulletBillOffscreen ||
                e.x > cameraX + static_cast<float>(kScreenW) + rightMargin) {
                e.state = EnemyState::Dead;
            }
            continue;
        }

        float speed = 0.0f;
        if (e.state == EnemyState::Walk) {
            speed = (e.type == EnemyType::Goomba) ? kGoombaSpeed : kKoopaSpeed;
            // SMB1 Hard Mode: normal walkers step faster (NormalXSpdData $F4).
            if (hardMode_ && (e.type == EnemyType::Goomba ||
                              e.type == EnemyType::Koopa ||
                              e.type == EnemyType::RedKoopa ||
                              e.type == EnemyType::Buzzy)) {
                speed = kHardModeEnemySpeed;
            }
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
            // Only a visible shell chimes on a wall rebound: a shell left
            // bouncing between pipes off screen must stay silent (its tile
            // collision keeps running, only the Sfx is gated).
            const bool shellVisible =
                e.x + static_cast<float>(e.w) > cameraX &&
                e.x < cameraX + static_cast<float>(kScreenW);
            if (e.state == EnemyState::ShellMoving && shellVisible) {
                emitSfx(Sfx::Bump);
            }
            e.dir = static_cast<int8_t>(-e.dir);
        }
        if (floor) e.vy = 0.0f;
        // Green Koopa Paratroopa hops continuously across the ground.
        if (floor && e.state == EnemyState::Walk &&
            e.type == EnemyType::ParatroopaGreen) {
            e.vy = -3.0f;
        }
        ++e.animTicks;

        // Red Koopa Troopas turn around at ledges instead of walking off.
        if (floor && e.state == EnemyState::Walk && e.type == EnemyType::RedKoopa) {
            const float probeX = (e.dir > 0)
                ? e.x + static_cast<float>(e.w) + 1.0f
                : e.x - 1.0f;
            const int ptx = static_cast<int>(std::floor(probeX / 16.0f));
            const int pty = static_cast<int>(
                std::floor((e.y + static_cast<float>(e.h) + 2.0f) / 16.0f));
            if (!isCellSolid(ptx, pty)) {
                e.dir = static_cast<int8_t>(-e.dir);
            }
        }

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
                if (o.type == EnemyType::Lakitu) continue;  // SMB1 EnemiesCollision skips Lakitu
                if (overlapsHurt(enemyHurtBox(e), enemyHurtBox(o))) {
                    o.state = EnemyState::Dead;
                    // SMB1 ProcEnemyCollisions: ShellChainCounter + control 4
                    // awards 500, 800, 1000, 2000, 4000, 5000, 8000, then 1-UP
                    // for each further enemy defeated by this kick.
                    if (e.shellChain < 7) {
                        addScorePopup(kShellChainPts[e.shellChain], o.x + 7.0f, o.y);
                    } else {
                        addLife();
                        addOneUpPopup(o.x + 7.0f, o.y);
                    }
                    if (e.shellChain < 255) ++e.shellChain;
                    emitSfx(Sfx::Kick);
                }
            }
        }
    }
    // SMB1 ProcessCannons: Turtle Cannons fire Bullet Bills after the enemy
    // pass; a fresh bill starts moving on the next tick.
    stepCannons();
}

bool World::playerOverPipe(const Enemy& e) const {
    const float pipeCx = static_cast<float>(e.spawnX + 1) * 16.0f;
    const float pipeTop = static_cast<float>(e.spawnFeetRow) * 16.0f;
    const float pcx = player.x + static_cast<float>(player.width) * 0.5f;
    const float feet = player.y + static_cast<float>(player.height);
    return std::fabs(pcx - pipeCx) <= 28.0f &&
           feet >= pipeTop - 48.0f && feet <= pipeTop + 16.0f;
}

void World::stepPiranha(Enemy& e) {
    switch (e.piranhaStage) {
        case 0:  // hidden inside the pipe
            ++e.timer;
            if (e.timer >= kPiranhaHideTicks) {
                if (playerOverPipe(e)) {
                    e.timer = kPiranhaHideTicks;  // stay down while the hero is on/over the pipe
                } else {
                    e.piranhaStage = 1;
                    e.timer = 0;
                }
            }
            break;
        case 1:  // rising
            ++e.emerge;
            if (e.emerge >= kPiranhaHeight) {
                e.emerge = kPiranhaHeight;
                e.piranhaStage = 2;
                e.timer = 0;
            }
            break;
        case 2:  // out of the pipe
            ++e.timer;
            if (e.timer >= kPiranhaOutTicks) {
                e.piranhaStage = 3;
                e.timer = 0;
            }
            break;
        default:  // lowering
            if (e.emerge > 0) --e.emerge;
            if (e.emerge == 0) {
                e.piranhaStage = 0;
                e.timer = 0;
            }
            break;
    }
    e.y = static_cast<float>(e.spawnFeetRow) * 16.0f - static_cast<float>(e.emerge);
    ++e.animTicks;
}

void World::stepFlyingParatroopa(Enemy& e) {
    // SMB1 MoveFlyGreenPTroopa: XMoveCntr_GreenPTroopa (secondary max $13,
    // updated every 4th frame) + MoveWithXMCntrs horizontal flight + the
    // every-4th-frame +/-1 px vertical sway from FrameCounter bit 6. No
    // gravity and no tile/floor collision.
    const uint8_t fc = static_cast<uint8_t>(frameCounter_ & 0xFF);
    if ((fc & 0x03) == 0) {
        if ((e.flyPrimary & 0x01) == 0) {
            if (e.flySecondary == 0x13) {
                ++e.flyPrimary;
            } else {
                ++e.flySecondary;
            }
        } else if (e.flySecondary == 0) {
            ++e.flyPrimary;
        } else {
            --e.flySecondary;
        }
    }
    // MoveWithXMCntrs: primary d1 set moves right, otherwise left; the
    // secondary counter is the 4.4 fixed speed (0..$13 = 0..19/16 px/tick).
    const bool right = (e.flyPrimary & 0x02) != 0;
    e.dir = right ? 1 : -1;
    e.x += static_cast<float>(e.dir) *
           (static_cast<float>(e.flySecondary) / 16.0f);
    if ((fc & 0x03) == 0) {
        e.y += (fc & 0x40) ? 1.0f : -1.0f;
    }
    e.vx = 0.0f;
    e.vy = 0.0f;
    ++e.animTicks;
}

void World::stepBlooper(Enemy& e) {
    // SMB1 MoveBloober + ProcSwimmingB. Steering re-reads the LFSR every tick
    // on the NES (mask 0x3F; 0x03 in SecondaryHardMode); deterministic
    // stand-in: turn toward the hero every kBlooperSteerTicks ticks.
    ++e.animTicks;
    const uint8_t steerTicks = secondaryHard() ? kBlooperSteerTicksHard
                                               : kBlooperSteerTicks;
    if ((e.animTicks % steerTicks) == 0) {
        const float pcx = player.x + static_cast<float>(player.width) * 0.5f;
        const float ecx = e.x + static_cast<float>(e.w) * 0.5f;
        e.dir = (pcx >= ecx) ? 1 : -1;
    }
    if ((e.swimState & 0x02) != 0) {
        // Float down: 1 px every other tick until 16 px above the hero (SMB1
        // Floatdown / ChkNearPlayer).
        if (e.floatTimer > 0) --e.floatTimer;
        if ((frameCounter_ & 1) == 0) e.y += kBlooperFloatTick;
        if (e.floatTimer == 0 && e.y + 16.0f >= player.y) {
            e.swimState = 0;  // at the hero's height: swim up again
        }
        return;
    }
    // Swim cycle: every 8th tick the speed ramps toward 2 px/tick, then back
    // to 0; at 0 the blooper starts floating down (2-tick interval timer).
    if ((e.animTicks & 0x07) == 0) {
        if ((e.swimState & 0x01) == 0) {
            e.vy += 1.0f;
            if (e.vy >= kBlooperMaxSpeed) {
                e.vy = kBlooperMaxSpeed;
                e.swimState |= 0x01;
            }
        } else {
            e.vy -= 1.0f;
            if (e.vy <= 0.0f) {
                e.vy = 0.0f;
                e.swimState = 0x02;
                e.floatTimer = kBlooperFloatTicks;
            }
        }
    }
    // Move up and sideways at the current speed; the top limit is row $20.
    const float ny = e.y - e.vy;
    if (ny >= kBlooperTopY) e.y = ny;
    e.x += static_cast<float>(e.dir) * e.vy;
}

void World::stepHammerBro(Enemy& e, int enemyIndex) {
    if (e.hammerWalkTimer > 0) --e.hammerWalkTimer;  // EnemyIntervalTimer
    if (e.hammerAirTimer > 0) --e.hammerAirTimer;    // EnemyFrameTimer
    if (e.hammerJumpTimer != 0) {
        // SMB1 ProcHammerBro: count the jump timer down, throw hammers while
        // the Hammer Bro is on screen.
        --e.hammerJumpTimer;
        const bool onScreen = e.x >= cameraX &&
            e.x + static_cast<float>(e.w) <= cameraX + static_cast<float>(kScreenW);
        if (onScreen) {
            if (e.hammerThrowTimer == 0) {
                e.hammerThrowTimer = secondaryHard() ? kHammerBroThrowTicksHard
                                                     : kHammerBroThrowTicks;
                if (!spawnHammerBroHammer(enemyIndex)) {
                    --e.hammerThrowTimer;  // SMB1 DecHT: retry next tick
                }
            } else {
                --e.hammerThrowTimer;
            }
        }
    } else if (!e.hammerJumping) {
        // SMB1 HammerBroJumpCode: pick the hop from the Hammer Bro's height.
        // Deterministic stand-ins for the LFSR bits use the spawn position.
        const bool lsb1 = ((e.spawnX + e.spawnFeetRow) & 1) != 0;
        const bool lsb2 = ((e.spawnX + 1 + e.spawnFeetRow) & 1) != 0;
        float up = kHammerBroJumpHigh;
        uint8_t mask = 0;
        if (e.y >= 128.0f) {
            up = kHammerBroJumpHigh;        // lower half: $FA (-6)
        } else if (e.y < 112.0f) {
            up = kHammerBroJumpLow;         // upper half, above $70: $FD (-3)
            mask = 1;
        } else if (lsb1) {
            up = kHammerBroJumpLow;         // $FD with $00 = 0
        }
        e.vy = -up;
        e.hammerJumping = true;
        e.hammerAirTimer = (secondaryHard() && mask != 0 && lsb2)
            ? kHammerBroJumpAirTicksHard : kHammerBroJumpAirTicks;
        e.hammerJumpTimer = static_cast<uint8_t>(
            kHammerBroJumpTimerBase |
            ((e.spawnX * 5 + e.spawnFeetRow * 3) & 0x3F));
    }

    // SMB1 MoveHammerBroXDir: shimmy +-0.25 px/tick on FrameCounter bit 6,
    // face the hero, and walk left at 0.5 px/tick once the walk timer expired
    // while the hero is to the left.
    const bool enemyLeftOfPlayer = e.x < player.x;
    e.dir = enemyLeftOfPlayer ? 1 : -1;
    float speed = (frameCounter_ & 0x40) ? -kHammerBroShimmySpeed
                                         : kHammerBroShimmySpeed;
    if (!enemyLeftOfPlayer && e.hammerWalkTimer == 0) {
        speed = -kHammerBroChargeSpeed;     // SMB1 $F8
    }
    e.vx = speed;

    if (e.hammerJumping) {
        // SMB1 MoveNormalEnemy jump branch: gravity $3D/256, max fall 3; the
        // Hammer Bro only lands once EnemyFrameTimer has expired.
        e.vy += kHammerBroGravity;
        if (e.vy > kHammerBroMaxFall) e.vy = kHammerBroMaxFall;
        bool wall = false;
        bool floor = false;
        moveBox(e.x, e.y, e.w, e.h, e.vx, e.vy, wall, floor);
        if (floor) {
            e.vy = 0.0f;
            if (e.hammerAirTimer == 0) e.hammerJumping = false;
        }
    } else {
        bool wall = false;
        bool floor = false;
        moveBox(e.x, e.y, e.w, e.h, e.vx, 0.0f, wall, floor);
    }
    // SMB1 NoUnderHammerBro: without a block under the feet, d0 stays set.
    if (!e.hammerJumping && !hasFloorUnder(e)) {
        e.hammerJumping = true;
    }
    ++e.animTicks;
    if (e.y > 260.0f) e.state = EnemyState::Dead;
}

bool World::spawnHammerBroHammer(int enemyIndex) {
    // SMB1 SpawnHammerObj: take a free hammer slot and hold it above the
    // Hammer Bro (ProcHammerObj) until the state counts down to 2.
    for (auto& h : hammers) {
        if (h.active) continue;
        const Enemy& e = enemies[enemyIndex];
        h = Hammer{};
        h.active = true;
        h.holdTicks = kHammerHoldTicks;
        h.owner = static_cast<int8_t>(enemyIndex);
        h.x = e.x + 2.0f;    // SMB1 SetHPos: enemy X + 2
        h.y = e.y - 10.0f;   // SMB1 SetHPos: enemy Y - 10
        return true;
    }
    return false;
}

bool World::hasFloorUnder(const Enemy& e) const {
    const float cx = e.x + static_cast<float>(e.w) * 0.5f;
    const int col = static_cast<int>(std::floor(cx / 16.0f));
    const int row = static_cast<int>(
        std::floor((e.y + static_cast<float>(e.h) + 1.0f) / 16.0f));
    return isCellSolid(col, row);
}

bool World::lakituSpawnStopped() const {
    // SMB1 Stop_Frenzy row-13 object (World 6-1 col 184): the leftover
    // enemy-load boundary ends Lakitu spawns and respawns.
    const int stopX = def().lakituStopX;
    return stopX >= 0 &&
           cameraX + static_cast<float>(kScreenW) + 48.0f >=
               static_cast<float>(stopX) * 16.0f;
}

void World::activateLakitu(Enemy& e) {
    // SMB1 PutAtRightExtent: 32 px beyond the right screen edge, Y = $20.
    e.state = EnemyState::Walk;
    e.spawned = true;
    e.w = kGoombaW;
    e.h = kKoopaH;
    e.x = cameraX + static_cast<float>(kScreenW) + kLakituEdgeOffset;
    e.y = kLakituTopY;
    e.baseY = e.y;
    e.vx = 0.0f;
    e.vy = 0.0f;
    e.dir = -1;
    e.animTicks = 0;
    e.lakituEggTimer = kLakituEggTicks;
    e.lakituRespawnTimer = 0;
    e.lakituDir = 0;  // moving left off the right edge
    e.lakituSpeed = 0.0f;
    e.spinyEgg = false;
    e.hammerJumpTimer = 0;
    e.hammerThrowTimer = 0;
    e.hammerAirTimer = 0;
    e.hammerWalkTimer = 0;
    e.hammerJumping = false;
}

void World::stepLakitu(Enemy& e) {
    ++e.animTicks;
    // SMB1 FrenzyEnemyTimer: one Spiny Egg every $80 frames; the last $10
    // frames draw the raised-arm throw frame (EnemyGfxHandler alt frame).
    if (e.lakituEggTimer > 0) --e.lakituEggTimer;
    if (e.lakituEggTimer == 0) {
        e.lakituEggTimer = kLakituEggTicks;
        // SMB1 CreateSpiny: skip the drop while the hero is above $2C.
        if (player.y >= kLakituMinPlayerY) spawnSpinyEgg(e);
    }
    // SMB1 MoveLakitu / PlayerLakituDiff: horizontal follow with the 60 px
    // direction hysteresis and the distance-based speed (adjuster by hero
    // motion minus (diff & $3C) >> 2 + 1, in 1/16 px/tick).
    const float dx = e.x - player.x;
    const float absDx = (dx >= 0.0f) ? dx : -dx;
    const uint8_t sideDir = (dx >= 0.0f) ? 0 : 1;  // 0 = left, 1 = right
    float diff = absDx;
    bool holdSpeed = false;
    if (diff >= kLakituMaxDiff) {
        diff = kLakituMaxDiff;
        if (sideDir != e.lakituDir) {
            if (e.lakituDir == 0) {
                e.lakituDir = sideDir;  // left -> right changes at once
            } else {
                // Moving right and far past the hero: decelerate 1/16 px/tick
                // until stopped, then turn around.
                e.lakituSpeed -= 1.0f / 16.0f;
                if (e.lakituSpeed > 0.0f) {
                    holdSpeed = true;
                } else {
                    e.lakituSpeed = 0.0f;
                    e.lakituDir = sideDir;
                }
            }
        }
    }
    if (!holdSpeed) {
        const int steps = static_cast<int>(diff) / 4;  // 0..15
        const float pvx = std::fabs(player.vx);
        int adj = kLakituAdjSlow;
        if (player.vx != 0.0f) {
            adj = (pvx > kLakituRunSpeed) ? kLakituAdjRun : kLakituAdjWalk;
        }
        float raw = static_cast<float>(adj - (steps + 1));
        if (raw < 1.0f) raw = 1.0f;
        e.lakituSpeed = raw / 16.0f;
    }
    e.dir = (e.lakituDir == 1) ? 1 : -1;
    e.vx = (e.lakituDir == 1) ? e.lakituSpeed : -e.lakituSpeed;
    e.x += e.vx;
}

void World::spawnSpinyEgg(const Enemy& lakitu) {
    // SMB1 CreateSpiny: a new Spiny in egg state (Enemy_State $05) takes a
    // free enemy slot at the Lakitu's column, 8 px above it, launched upward
    // at $FD with horizontal speed aimed toward the hero.
    int slot = -1;
    for (int i = 0; i < enemyCount; ++i) {
        if (enemies[i].state == EnemyState::Dead) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (enemyCount >= kMaxEnemies) return;
        slot = enemyCount++;
    }
    const float dx = lakitu.x - player.x;
    const float absDx = (dx >= 0.0f) ? dx : -dx;
    const float clamped = (absDx > kLakituMaxDiff) ? kLakituMaxDiff : absDx;
    const int steps = static_cast<int>(clamped) / 4;
    float raw = static_cast<float>(kSpinyEggAdj - (steps + 1));
    if (raw < 4.0f) raw = 4.0f;
    const int dir = (player.x < lakitu.x) ? -1 : 1;
    Enemy& e = enemies[slot];
    e = Enemy{};
    e.type = EnemyType::Spiny;
    e.state = EnemyState::Walk;
    e.spawned = true;
    e.spinyEgg = true;
    e.w = kGoombaW;
    e.h = kGoombaH;
    e.x = lakitu.x;
    e.y = lakitu.y - 8.0f;  // SMB1 Enemy_Y_Position - 8
    e.baseY = e.y;
    e.dir = static_cast<int8_t>(dir);
    e.vx = static_cast<float>(dir) * (raw / 16.0f);
    e.vy = -kSpinyEggSpeedUp;
    e.animTicks = 0;
}

void World::stepSpinyEgg(Enemy& e) {
    // SMB1 Spiny Egg (state $05): gravity $20/256 with max fall 3; landing
    // hatches it into a walking Spiny (LandEnemyProperly -> ProcEnemyDirection).
    e.vy += kSpinyEggGravity;
    if (e.vy > kSpinyEggMaxFall) e.vy = kSpinyEggMaxFall;
    bool wall = false;
    bool floor = false;
    moveBox(e.x, e.y, e.w, e.h, e.vx, e.vy, wall, floor);
    if (wall) e.vx = 0.0f;
    ++e.animTicks;
    if (e.y > 260.0f) {
        e.state = EnemyState::Dead;
        return;
    }
    if (floor) {
        e.spinyEgg = false;
        e.vy = 0.0f;
        e.dir = (player.x < e.x) ? -1 : 1;
        e.vx = static_cast<float>(e.dir) * kSpinySpeed;
    }
}

void World::stepCannons() {
    // SMB1 ProcessCannons: cannons are inactive in water areas.
    if (underwater()) return;
    for (int i = 0; i < cannonCount; ++i) {
        Cannon& c = cannons[i];
        if (c.timer > 0) --c.timer;
        if (c.timer != 0) continue;
        c.timer = secondaryHard() ? kCannonFireTicksHard : kCannonFireTicks;
        spawnBulletBill(c);
    }
}

void World::spawnBulletBill(const Cannon& cannon) {
    const float spawnX = static_cast<float>(cannon.tx) * 16.0f;
    const float dx = spawnX - player.x;
    // SMB1 BulletBillHandler state 0: the bill checks the horizontal
    // difference to the hero ($00 + $28 < $50) and self-destructs when the
    // hero stands next to (or on top of) the cannon.
    if (dx >= -kCannonCloseLeft && dx < kCannonCloseRight) return;
    int slot = -1;
    for (int i = 0; i < enemyCount; ++i) {
        if (enemies[i].state == EnemyState::Dead) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (enemyCount >= kMaxEnemies) return;
        slot = enemyCount++;
    }
    Enemy& e = enemies[slot];
    e = Enemy{};
    e.type = EnemyType::BulletBill;
    e.state = EnemyState::Walk;
    e.spawned = true;
    e.w = kBulletBillW;
    e.h = kBulletBillH;
    e.x = spawnX;  // Enemy_X_Position = Cannon_X_Position
    // Barrel row centre: the port's 14 px hitbox replaces SMB1's 24 px enemy
    // cell (Enemy_Y_Position = Cannon_Y - 8).
    e.y = static_cast<float>(cannon.ty) * 16.0f + kBulletBillBarrelCenterOffset;
    e.baseY = e.y;
    // Default right, or left when the bill is not left of the hero
    // (BulletBillHandler / PlayerEnemyDiff).
    e.dir = (spawnX < player.x) ? 1 : -1;
    e.vx = static_cast<float>(e.dir) * kBulletBillSpeed;
    e.vy = 0.0f;
    emitSfx(Sfx::Firework);
}

void World::loadExtraCoins() {
    if (extraCoinsLoaded_) return;
    extraCoinsLoaded_ = true;
    const LevelDef& d = def();
    for (int i = 0; i < d.extraCoinCount && coinCount < kMaxCoins; ++i) {
        Coin c;
        c.room = d.extraCoins[i].room;
        c.tx = d.extraCoins[i].x;
        c.ty = d.extraCoins[i].y;
        c.collected = false;
        coins[coinCount++] = c;
    }
}

void World::spawnVine(int tx, int ty) {
    int slot = -1;
    for (int i = 0; i < vineCount; ++i) {
        if (!vines[i].active) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (vineCount >= kMaxVines) return;
        slot = vineCount++;
    }
    Vine& v = vines[slot];
    v = Vine{};
    v.active = true;
    v.tx = static_cast<uint8_t>(tx);
    v.blockTy = static_cast<uint8_t>(ty);
    v.baseY = static_cast<float>(ty) * 16.0f;
    v.height = 0.0f;
    v.targetHeight = v.baseY + kVineAboveTop;
}

void World::stepVines() {
    for (int i = 0; i < vineCount; ++i) {
        Vine& v = vines[i];
        if (!v.active || v.height >= v.targetHeight) continue;
        // SMB1 VineObjectHandler: 1 px on frames where FrameCounter bit 1 is
        // set (two frames out of every four).
        if ((frameCounter_ & 0x02u) == 0) continue;
        v.height += kVineGrowSpeed;
        if (v.height > v.targetHeight) v.height = v.targetHeight;
    }
}

int World::findClimbVine() const {
    const float pcx = player.x + static_cast<float>(player.width) * 0.5f;
    const float feet = player.y + static_cast<float>(player.height);
    for (int i = 0; i < vineCount; ++i) {
        const Vine& v = vines[i];
        if (!v.active || v.height <= 0.0f) continue;
        const float cx = static_cast<float>(v.tx) * 16.0f + 8.0f;
        if (std::fabs(pcx - cx) > kVineCenterTolerance) continue;
        // The hero's body must overlap the grown stem above the block top.
        if (player.y + 0.01f >= v.baseY) continue;
        if (feet <= v.topY()) continue;
        return i;
    }
    return -1;
}

void World::stepClimb(const InputState& in, bool jumpPressed) {
    if (climbVine_ < 0 || climbVine_ >= vineCount) {
        player.climbing = false;
        climbVine_ = -1;
        return;
    }
    Vine& v = vines[climbVine_];
    if (!v.active) {
        player.climbing = false;
        climbVine_ = -1;
        return;
    }
    // SMB1 ClimbingSub: no horizontal speed, the hero stays centred on the
    // vine column (ClimbXPosAdder).
    const float cx = static_cast<float>(v.tx) * 16.0f + 8.0f;
    player.x = cx - static_cast<float>(player.width) * 0.5f;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.onGround = false;
    player.crouching = false;
    player.skidding = false;
    if (jumpPressed) {
        // Jumping off the vine returns to normal motion.
        player.climbing = false;
        climbVine_ = -1;
        player.vy = -kJumpSpeed;
        return;
    }
    if (in.up && !in.down) {
        player.y -= kClimbSpeed;
    } else if (in.down && !in.up) {
        player.y += kClimbSpeed;
    }
    const float baseY = v.baseY;
    const float topY = v.topY();
    const float feet = player.y + static_cast<float>(player.height);
    if (feet > baseY) {
        player.y = baseY - static_cast<float>(player.height);
        if (in.down) {
            // Climbed back down onto the block/ground.
            player.climbing = false;
            climbVine_ = -1;
            player.onGround = true;
        }
    } else if (feet < topY) {
        player.y = topY - static_cast<float>(player.height);
    }
}

void World::exitCoinHeaven() {
    const uint8_t target = vineReturnRoom_;
    if (def().coinHeavenExitX >= 0) {
        // SMB1 CloudExit (World 2-1): drop the hero back into the main room
        // at the exit page (page 10 screen left = col 160, X $28 = 40 px),
        // keeping the camera at that page's left edge.
        const uint8_t ex = static_cast<uint8_t>(def().coinHeavenExitX);
        enterRoom(target, WarpArrival::DropFromTop, ex, 0);
        player.x = static_cast<float>(ex) * 16.0f + 40.0f;
        player.y = -static_cast<float>(player.height);
        player.vx = 0.0f;
        player.vy = 0.0f;
        player.onGround = false;
        player.climbing = false;
        climbVine_ = -1;
        cameraX = static_cast<float>(ex) * 16.0f;
        savedCameraX_ = cameraX;
        return;
    }
    const uint8_t tx = vineReturnTx_;
    const uint8_t ty = vineReturnBlockTy_;
    enterRoom(target, WarpArrival::DropFromTop, tx, 0);
    // SMB1 CloudExit puts the hero back at the beanstalk: stand him on top of
    // the used vine block and keep the main-room camera view.
    player.x = static_cast<float>(tx) * 16.0f + 8.0f -
               static_cast<float>(player.width) * 0.5f;
    player.y = static_cast<float>(ty) * 16.0f -
               static_cast<float>(player.height);
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.onGround = true;
    player.climbing = false;
    climbVine_ = -1;
    float targetCam = player.x + static_cast<float>(player.width) * 0.5f -
                      static_cast<float>(kCameraAnchor);
    const float maxCam = static_cast<float>(mapW_ * 16 - kScreenW);
    if (targetCam < 0.0f) targetCam = 0.0f;
    if (targetCam > maxCam) targetCam = maxCam;
    cameraX = targetCam;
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
            if (e.state != EnemyState::Walk && e.state != EnemyState::Piranha) continue;
            if (e.type == EnemyType::PiranhaPlant && e.emerge < 8) continue;
            if (overlapsHurt({f.x, f.y, f.w, f.h}, enemyHurtBox(e))) {
                if (e.type == EnemyType::Buzzy ||
                    e.type == EnemyType::BulletBill) {
                    // SMB1 HandleEnemyFBallCol: Buzzy Beetles and Bullet Bills
                    // are fireproof; the fireball is spent on contact and the
                    // enemy lives.
                    f.active = false;
                    emitSfx(Sfx::Bump);
                    break;
                }
                if (e.type == EnemyType::Lakitu) {
                    // A defeated Lakitu falls off and respawns later.
                    e.state = EnemyState::Squashed;
                    e.vx = 0.0f;
                    e.vy = 0.0f;
                } else {
                    e.state = EnemyState::Dead;
                }
                addScorePopup(enemyPoints(e.type), e.x + 7.0f, e.y);
                emitSfx(Sfx::Kick);
                f.active = false;
                break;
            }
        }
        if (!f.active) continue;
        // SMB1 HurtBowser: each fireball hit costs one of the 5 hit points;
        // the fifth awards 5000 and makes him fall.
        if (boss.active && !boss.defeated &&
            aabb(f.x, f.y, f.w, f.h, boss.x, boss.y, kBossWidth, kBossHeight)) {
            f.active = false;
            emitSfx(Sfx::Kick);
            if (boss.hp > 0) --boss.hp;
            if (boss.hp == 0) defeatBoss();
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
    if (it.type == ItemType::Star) {
        addScorePopup(1000, it.x, it.y);
        emitSfx(Sfx::PowerupPickup);
        player.starTicks = kStarTicks;
        musicCue = MusicCue::Star;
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
    player.animDistance = 0.0f;
}

void World::stepItems() {
    for (auto& it : items) {
        if (!it.active) continue;
        if (it.emerge > 0) {
            it.y -= 1.0f;
            --it.emerge;
            if (it.emerge == 0) {
                if (it.type == ItemType::FireFlower) {
                    // A Fire Flower stays where it rose.
                    it.moving = false;
                    it.vx = 0.0f;
                } else {
                    // SMB1 GrowThePowerUp: the item always starts moving right
                    // ($10 speed, moving direction 1); only a wall reverses it
                    // later in EnemyToBGCollisionDet. It does not depend on
                    // the hero's side or on where the block was hit.
                    it.vx = kItemSpeed;
                }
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
            if (floor) {
                // The Starman bounces along the floor; other items slide.
                it.vy = (it.type == ItemType::Star) ? -kStarBounceSpeed : 0.0f;
            }
            if (it.y > 260.0f ||
                (it.type == ItemType::Star &&
                 (it.x < cameraX - 32.0f ||
                  it.x > cameraX + static_cast<float>(kScreenW) + 32.0f))) {
                it.active = false;
                continue;
            }
        }
        if (phase == Phase::Playing &&
            overlapsHurt(playerHurtBox(player), itemHurtBox(it))) {
            collectItem(it);
            if (phase != Phase::Playing) return;
        }
    }
}

void World::stepCoins() {
    for (int i = 0; i < coinCount; ++i) {
        Coin& c = coins[i];
        if (c.room != room || c.collected) continue;
        const float cx = static_cast<float>(c.tx) * 16.0f;
        const float cy = static_cast<float>(c.ty) * 16.0f;
        if (aabb(player.x, player.y, player.width, player.height,
                 cx, cy, 16, 16)) {
            c.collected = true;
            addCoin();
            addScorePopup(200, cx + 8.0f, cy);
            emitSfx(Sfx::Coin);
        }
    }
}

void World::awardFloateyPoints(uint8_t control, float x, float y) {
    if (control >= 11) {
        // SMB1 FloateyNumbersRoutine control 11: extra life + Sfx_ExtraLife.
        addLife();
        addOneUpPopup(x, y);
        emitSfx(Sfx::OneUp);
        return;
    }
    if (control == 0) return;
    addScorePopup(kFloateyPts[control - 1], x, y);
}

void World::awardStomp(float x, float y) {
    // SMB1 HandleStompedShellE: StompChainCounter increments, the award is
    // control = StompChainCounter + StompTimer (capped to control 11 = 1-UP),
    // then StompTimer increments (the frame timer decays one per tick, so a
    // normal bounce rhythm yields 100, 200, 400, 500, 800, 1000, 2000, 4000,
    // 5000, 8000, then 1-UPs; near-simultaneous stomps add the timer bonus).
    if (stompChain < 255) ++stompChain;
    const uint8_t control = clampFloateyControl(
        static_cast<uint16_t>(stompChain) + stompTimer_);
    awardFloateyPoints(control, x, y);
    if (stompTimer_ < 255) ++stompTimer_;
}

void World::awardShellKick(float x, float y) {
    // SMB1 HandlePECollisions kick branch: a kicked shell awards control
    // 3 + StompChainCounter (400 on the ground, 500 right after a stomp,
    // 1-UP once the counter reaches 8). The kick does not increment either
    // counter; the revival-window KickedShellPtsData special case is not
    // modeled because shells do not revive in this port.
    const uint8_t control = clampFloateyControl(
        static_cast<uint16_t>(stompChain) + 3);
    awardFloateyPoints(control, x, y);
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
    e.shellChain = 0;
    emitSfx(Sfx::Kick);
    awardShellKick(e.x + static_cast<float>(e.w) * 0.5f, e.y);
}

void World::hurtPlayer() {
    if (phase != Phase::Playing || debugInvincible_ || player.invulnerable ||
        player.starTicks > 0) {
        return;
    }
    if (player.big || player.fire) {
        phase = Phase::Shrinking;
        phaseTimer = kShrinkTicks;
        player.vx = 0.0f;
        player.vy = 0.0f;
        player.crouching = false;
        player.skidding = false;
        player.animTicks = 0;
        player.animDistance = 0.0f;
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
    player.climbing = false;
    climbVine_ = -1;
    player.visible = true;
    emitSfx(Sfx::Death);
    musicCue = MusicCue::Death;
}

void World::stepPlayerEnemyInteractions() {
    if (phase != Phase::Playing) return;
    for (int i = 0; i < enemyCount; ++i) {
        Enemy& e = enemies[i];
        if (e.state != EnemyState::Walk && e.state != EnemyState::ShellIdle &&
            e.state != EnemyState::ShellMoving && e.state != EnemyState::Piranha) {
            continue;
        }
        // A hidden (or barely peeking) Piranha Plant inside its pipe is safe.
        if (e.state == EnemyState::Piranha && e.emerge < 8) continue;
        const HurtBox eBox = enemyHurtBox(e);
        if (!overlapsHurt(playerHurtBox(player), eBox)) continue;

        // Invincible (Starman): enemies die on contact, the hero takes no hit.
        if (player.starTicks > 0) {
            if (e.type == EnemyType::Lakitu) {
                // Defeated Lakitu falls off and respawns later.
                e.state = EnemyState::Squashed;
                e.vx = 0.0f;
                e.vy = 0.0f;
            } else {
                e.state = EnemyState::Dead;
            }
            addScorePopup(enemyPoints(e.type),
                          e.x + static_cast<float>(e.w) * 0.5f, e.y);
            emitSfx(Sfx::Kick);
            continue;
        }

        // SMB1 ChkForPlayerInjury: in a water area (AreaType 0) enemy contact
        // always injures; there is no stomp (or shell kick) underwater.
        if (underwater()) {
            hurtPlayer();
            if (phase != Phase::Playing) return;
            continue;
        }

        // Piranha Plants hurt on contact and cannot be stomped.
        if (e.type == EnemyType::PiranhaPlant) {
            hurtPlayer();
            if (phase != Phase::Playing) return;
            continue;
        }

        // SMB1 EnemyStomped: Spinies (and their falling eggs) hurt on any
        // contact, stomping included.
        if (e.type == EnemyType::Spiny) {
            hurtPlayer();
            if (phase != Phase::Playing) return;
            continue;
        }

        const float playerFeet =
            player.y + static_cast<float>(player.height);
        const bool stomp = player.vy > 0.05f &&
            (playerFeet - eBox.y) <= 10.0f;

        if (e.state == EnemyState::Walk) {
            if (stomp) {
                const uint16_t pts = enemyPoints(e.type);
                bool chainStomp = false;
                if (e.type == EnemyType::HammerBro ||
                    e.type == EnemyType::Lakitu ||
                    e.type == EnemyType::BulletBill) {
                    // SMB1 EnemyStomped -> SetStun + defeated state d5: the
                    // Hammer Bro / Lakitu / Bullet Bill tumbles down and
                    // leaves the screen (fixed table award, no chain).
                    e.state = EnemyState::Squashed;
                    e.timer = 0;
                    e.vx = 0.0f;
                    e.vy = 0.0f;
                } else if (e.type == EnemyType::Goomba ||
                    e.type == EnemyType::CheepRed ||
                    e.type == EnemyType::CheepGray ||
                    e.type == EnemyType::Blooper) {
                    e.state = EnemyState::Squashed;
                    e.timer = 0;
                    e.vx = 0.0f;
                    e.vy = 0.0f;
                    // Only the Goomba starts/continues the stomp chain; the
                    // Cheep-cheeps and Blooper award their table value.
                    chainStomp = (e.type == EnemyType::Goomba);
                } else if (e.type == EnemyType::ParatroopaGreen ||
                           e.type == EnemyType::ParatroopaGreenFly ||
                           e.type == EnemyType::ParatroopaRed) {
                    // Stomping a Paratroopa removes its wings; it becomes a
                    // green Koopa Troopa (red ones fall and walk like green)
                    // and awards the 400-point table value.
                    e.type = EnemyType::Koopa;
                    e.dir = -1;
                    e.baseY = e.y;
                    e.vx = 0.0f;
                    e.vy = 0.0f;
                } else {
                    const int oldH = e.h;
                    e.h = kShellH;
                    e.w = kGoombaW;
                    e.y += static_cast<float>(oldH - e.h);
                    e.state = EnemyState::ShellIdle;
                    e.vx = 0.0f;
                    e.vy = 0.0f;
                    e.shellChain = 0;
                    chainStomp = true;
                }
                if (chainStomp) {
                    awardStomp(e.x + static_cast<float>(e.w) * 0.5f, e.y);
                } else {
                    addScorePopup(pts, e.x + static_cast<float>(e.w) * 0.5f, e.y);
                }
                emitSfx(Sfx::Stomp);
                bouncePlayer();
            } else {
                hurtPlayer();
                if (phase != Phase::Playing) return;
            }
        } else if (e.state == EnemyState::ShellIdle) {
            if (stomp) {
                // SMB1 schedule: landing on a still shell is a kick (the kick
                // score is awarded inside kickShell); the port keeps its
                // bounce so repeated shell bounces stay practical.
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
                // SMB1: stomping a moving shell stops it and still awards the
                // stomp-chain points / 1-UP and bounces the hero.
                e.state = EnemyState::ShellIdle;
                e.dir = 0;
                e.vx = 0.0f;
                awardStomp(e.x + static_cast<float>(e.w) * 0.5f, e.y);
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
    // SMB1 frame timers (DecTimers): StompTimer decays one per tick.
    if (stompTimer_ > 0) --stompTimer_;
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

    if (player.starTicks > 0) {
        --player.starTicks;
        if (player.starTicks == 0 && phase == Phase::Playing) {
            // Starman wore off: back to the room theme.
            musicCue = roomMusic();
        }
    }

    for (int i = 0; i < blockCount; ++i) {
        if (blocks[i].bumpTimer > 0) --blocks[i].bumpTimer;
    }

    stepEffects();
}

void World::stepEffects() {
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
    // Fixed-camera sub-rooms (bonus / coin rooms are one screen wide); the
    // 80-column Coin Heaven sub-room scrolls like a normal room.
    if (roomDef().subRoom && roomDef().width <= 16) {
        cameraX = 0.0f;
        return;
    }
    const float maxCam = static_cast<float>(mapW_ * 16 - kScreenW);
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

void World::resetLoopState() {
    for (int i = 0; i < kMaxLoops; ++i) {
        loopArmed_[i] = true;
        loopPassed_[i] = false;
    }
}

void World::performLoopback(const LoopDef& lp) {
    // SMB1 ExecGameLoopback: four pages back to the loop start (standing on
    // the destination surface) and reload the room's objects/hazards
    // (KillAllEnemies + area reload).
    const int standH = player.big ? kPlayerBigHeight : kPlayerSmallHeight;
    player.height = standH;
    player.crouching = false;
    player.skidding = false;
    player.climbing = false;
    player.x = static_cast<float>(lp.destTileX) * 16.0f + 8.0f -
               static_cast<float>(player.width) * 0.5f;
    player.y = static_cast<float>(lp.destFeetRow) * 16.0f -
               static_cast<float>(standH);
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.onGround = true;
    player.animTicks = 0;
    player.animDistance = 0.0f;
    const float maxCam = static_cast<float>(mapW_ * 16 - kScreenW);
    float cam = player.x + static_cast<float>(player.width) * 0.5f -
                kCameraAnchor;
    if (cam < 0.0f) cam = 0.0f;
    if (cam > maxCam) cam = maxCam;
    cameraX = cam;
    stompChain = 0;
    stompTimer_ = 0;
    buildBlocks(room);
    buildEnemies(room);
    buildFireBars(room);
    buildPodoboos(room);
    buildBossRoom(room);
    initPlatforms();
    emitSfx(Sfx::Pipe);
}

void World::handleLoops() {
    const LevelDef& d = def();
    for (int i = 0; i < d.loopCount && i < kMaxLoops; ++i) {
        const LoopDef& lp = d.loops[i];
        if (lp.room != room) continue;
        const float trigger = static_cast<float>(lp.triggerTileX) * 16.0f;
        const float cx = player.x + static_cast<float>(player.width) * 0.5f;
        if (cx < trigger - 8.0f) {
            loopArmed_[i] = true;
            continue;
        }
        if (!loopArmed_[i] || cx < trigger) continue;
        loopArmed_[i] = false;
        const float feet = player.y + static_cast<float>(player.height);
        const bool onSpot = player.onGround &&
            std::fabs(feet - static_cast<float>(lp.reqFeetRow) * 16.0f) <= 1.5f;

        if (lp.puzzle == 0) {
            // Legacy immediate loop (World 4-4): pass keeps going, miss loops
            // back at once.
            if (onSpot) continue;
            loopArmed_[i] = true;
            performLoopback(lp);
            return;
        }

        // Grouped tally (World 7-4): record this check's verdict; only the
        // group's LAST entry acts (all passed -> reset and continue; any
        // miss -> ONE loopback to the shared destination after reset).
        loopPassed_[i] = onSpot;
        int last = i;
        bool allPassed = true;
        for (int j = 0; j < d.loopCount && j < kMaxLoops; ++j) {
            const LoopDef& other = d.loops[j];
            if (other.room != lp.room || other.puzzle != lp.puzzle) continue;
            if (j > last) last = j;
            if (!loopPassed_[j]) allPassed = false;
        }
        if (i != last) continue;
        if (allPassed) {
            // All three passed: reset the tally; disarm each check so it
            // only re-arms once the hero is back to its left (the hero is
            // past these checks and moves on to the next puzzle).
            for (int j = 0; j < d.loopCount && j < kMaxLoops; ++j) {
                const LoopDef& other = d.loops[j];
                if (other.room != lp.room || other.puzzle != lp.puzzle) continue;
                loopArmed_[j] = false;
                loopPassed_[j] = false;
            }
            continue;
        }
        performLoopback(lp);
        for (int j = 0; j < d.loopCount && j < kMaxLoops; ++j) {
            const LoopDef& other = d.loops[j];
            if (other.room != lp.room || other.puzzle != lp.puzzle) continue;
            loopArmed_[j] = true;
            loopPassed_[j] = false;
        }
        return;
    }
}

void World::handleFlagpole() {
    if (flagGrabbed_) return;
    const LevelDef& d = def();
    if (d.flagRoom < 0 || room != d.flagRoom) return;
    const float poleX = static_cast<float>(d.flagpoleX) * 16.0f + 8.0f;
    // The bottom pole tile rests on the ground row, so the slide ends at the
    // tile's bottom edge (ground top), not its top edge.
    const float baseTop = static_cast<float>(d.flagpoleBaseY + 1) * 16.0f;
    const float topY = static_cast<float>(d.flagpoleTopY) * 16.0f;
    if (player.x + static_cast<float>(player.width) < poleX - 8.5f) return;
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

    // Fireworks: the timer's last digit at the grab (1, 3 or 6) is the number
    // of bursts that fire after the time bonus, 500 points each.
    const uint8_t digit = static_cast<uint8_t>(timeLeft % 10);
    fireworksDue_ = (digit == 1 || digit == 3 || digit == 6) ? digit : 0;
    fireworksLeft_ = 0;
    fireworkTimer_ = 0;
    fireworkLaunchCount_ = 0;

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
    player.animDistance = 0.0f;

    phase = Phase::FlagSlide;
    phaseTimer = 0;
}

void World::handleWarps() {
    const LevelDef& d = def();
    for (int i = 0; i < d.warpCount; ++i) {
        const WarpDef& w = d.warps[i];
        if (w.fromRoom != room) continue;
        if (w.trigger == WarpTrigger::VineTop) {
            if (!player.climbing) continue;
            if (climbVine_ < 0 || climbVine_ >= vineCount) continue;
            const float feet = player.y + static_cast<float>(player.height);
            if (feet > 0.0f) continue;  // must climb off the top of the screen
            const Vine& v = vines[climbVine_];
            if (!v.active) continue;
            vineReturnRoom_ = room;
            vineReturnTx_ = v.tx;
            vineReturnBlockTy_ = v.blockTy;
            applyWarp(w);
            return;
        }
        if (w.trigger == WarpTrigger::DownOnPipe) {
            if (!input_.down || !player.onGround) continue;
            const float feet = player.y + static_cast<float>(player.height);
            const float cx = player.x + static_cast<float>(player.width) * 0.5f;
            if (std::fabs(feet - static_cast<float>(w.topY) * 16.0f) > 1.5f) continue;
            if (cx < static_cast<float>(w.x) * 16.0f ||
                cx > static_cast<float>(w.x + 2) * 16.0f) continue;

            const int standH = player.big ? kPlayerBigHeight : kPlayerSmallHeight;
            if (player.height != standH) {
                const float b = player.y + static_cast<float>(player.height);
                player.height = standH;
                player.y = b - static_cast<float>(standH);
            }
            player.x = static_cast<float>(w.x + 1) * 16.0f -
                       static_cast<float>(player.width) * 0.5f;
            player.vx = 0.0f;
            player.vy = 0.0f;
            player.crouching = false;
            player.skidding = false;
            emitSfx(Sfx::Pipe);
            musicCue = MusicCue::Stop;
            phase = Phase::PipeDown;
            phaseTimer = 0;
            pendingWarp_ = static_cast<uint8_t>(i);
            return;
        }
        // RightIntoMouth: walk right into the horizontal pipe mouth rect.
        if (!input_.right) continue;
        const float mouthX = static_cast<float>(w.x) * 16.0f;
        const float top = static_cast<float>(w.topY) * 16.0f;
        const float bottom = static_cast<float>(w.topY + w.rows) * 16.0f;
        if (player.x + static_cast<float>(player.width) < mouthX - 2.0f) continue;
        if (player.y + static_cast<float>(player.height) <= top) continue;
        if (player.y >= bottom) continue;
        player.vx = 0.0f;
        player.vy = 0.0f;
        emitSfx(Sfx::Pipe);
        musicCue = MusicCue::Stop;
        phase = Phase::PipeWarp;
        phaseTimer = 0;
        pendingWarp_ = static_cast<uint8_t>(i);
        return;
    }
}

bool World::standingOnPlatform(const Platform& p) const {
    // Underwater the hero swims (onGround stays false) and can still rest on
    // or be pushed by a lift (5-2 water LargeLiftDown); on land the rider
    // must be grounded.
    if (!player.onGround && !underwater()) return false;
    const float feet = player.y + static_cast<float>(player.height);
    if (std::fabs(feet - p.y) > 2.0f) return false;
    const float cx = player.x + static_cast<float>(player.width) * 0.5f;
    return cx >= p.x && cx <= p.x + static_cast<float>(p.w);
}

void World::stepPlatforms() {
    for (int i = 0; i < platformCount; ++i) {
        platforms[i].wrapped = false;
        platforms[i].moveX = 0.0f;
        platforms[i].moveY = 0.0f;
    }
    for (int i = 0; i < platformCount; ++i) {
        Platform& p = platforms[i];
        switch (p.kind) {
            case PlatformKind::Vertical: {
                float ny = p.y + p.speed * static_cast<float>(p.dir);
                if (p.dir > 0 && ny > p.maxY) {
                    ny = p.minY;
                    p.wrapped = true;
                } else if (p.dir < 0 && ny < p.minY) {
                    ny = p.maxY;
                    p.wrapped = true;
                }
                if (!p.wrapped) p.moveY = ny - p.y;
                p.y = ny;
                break;
            }
            case PlatformKind::Horizontal: {
                float nx = p.x + p.speed * static_cast<float>(p.dir);
                if (p.dir > 0 && nx > p.maxX) {
                    nx = p.minX;
                    p.wrapped = true;
                } else if (p.dir < 0 && nx < p.minX) {
                    nx = p.maxX;
                    p.wrapped = true;
                }
                if (!p.wrapped) p.moveX = nx - p.x;
                p.x = nx;
                break;
            }
            case PlatformKind::Flimsy: {
                if (!p.triggered && standingOnPlatform(p)) {
                    p.triggered = true;
                    p.fallSpeed = 0.0f;
                }
                if (p.triggered) {
                    p.fallSpeed += 0.2f;
                    if (p.fallSpeed > 4.0f) p.fallSpeed = 4.0f;
                    p.y += p.fallSpeed;
                    p.moveY = p.fallSpeed;
                }
                break;
            }
            case PlatformKind::Balance: {
                // Handled once per pair, on the lower index.
                const int partner = p.link;
                if (partner < 0 || partner >= platformCount || i > partner) break;
                Platform& a = platforms[i];
                Platform& b = platforms[partner];
                const bool onA = standingOnPlatform(a);
                const bool onB = standingOnPlatform(b);
                float d = 0.0f;
                if (onA && !onB) d = a.speed;
                else if (onB && !onA) d = -a.speed;
                if (d != 0.0f &&
                    a.y + d >= a.minY && a.y + d <= a.maxY &&
                    b.y - d >= b.minY && b.y - d <= b.maxY) {
                    a.moveY = d;
                    a.y += d;
                    b.moveY = -d;
                    b.y -= d;
                }
                break;
            }
            case PlatformKind::Right: {
                // SMB1 RightPlatform ($2a): no speed until the hero stands on
                // it, then $10 (1 px/tick) right; no wrap, stops at maxX
                // (SMB1 erases it once past the room).
                if (!p.triggered && standingOnPlatform(p)) p.triggered = true;
                if (!p.triggered) break;
                float nx = p.x + p.speed;
                if (nx > p.maxX) nx = p.maxX;
                if (nx > p.x) {
                    p.moveX = nx - p.x;
                    p.x = nx;
                }
                break;
            }
        }
    }
}

void World::applyPlatformCarry() {
    if (!player.onGround && !underwater()) return;
    for (int i = 0; i < platformCount; ++i) {
        const Platform& p = platforms[i];
        if (p.wrapped) continue;
        if (!standingOnPlatform(p)) continue;
        player.x += p.moveX;
        player.y += p.moveY;
        return;
    }
}

void World::stepTrampolines() {
    if (springAnimating_) {
        // SMB1 JumpspringHandler: stages 1-2 push the hero down 2 px/tick as
        // the board plate sinks (+8, +16 px); stages 3-4 lift him back up
        // (+8, 0 px). A fresh A press on stages 2-4 raises the launch speed;
        // the last tick of stage 4 sets it and ends the cycle.
        bool anyActive = false;
        for (int i = 0; i < trampolineCount; ++i) {
            Trampoline& t = trampolines[i];
            if (t.anim == 0) continue;
            const int stage = static_cast<int>(t.anim) - 1;  // 0..3
            if ((stage & 2) == 0) {
                player.y += kTrampolineStep;
            } else {
                player.y -= kTrampolineStep;
            }
            if (stage >= 1 && springJumpPressed_) t.strong = true;
            if (++t.timer >= kTrampolineStageTicks) {
                t.timer = 0;
                if (stage == 3) {
                    player.vy = -(t.strong ? kTrampolineForceHigh : kTrampolineForce);
                    player.onGround = false;
                    t.anim = 0;
                } else {
                    ++t.anim;
                }
            }
            if (t.anim != 0) anyActive = true;
        }
        springAnimating_ = anyActive;
        return;
    }

    // Idle boards: a grounded hero whose feet rest on the top of the spring
    // starts the compression (SMB1 ChkForLandJumpSpring).
    if (!player.onGround) return;
    const float feet = player.y + static_cast<float>(player.height);
    for (int i = 0; i < trampolineCount; ++i) {
        Trampoline& t = trampolines[i];
        if (t.anim != 0) continue;
        const float top = static_cast<float>(t.ty) * 16.0f;
        if (std::fabs(feet - top) > 2.0f) continue;
        const float left = static_cast<float>(t.tx) * 16.0f;
        if (player.x + static_cast<float>(player.width) <= left ||
            player.x >= left + 16.0f) {
            continue;
        }
        // Land on the board: restore the standing hitbox, keep the horizontal
        // speed (SMB1 freezes it through the cycle) and start stage 1.
        const int standH = player.big ? kPlayerBigHeight : kPlayerSmallHeight;
        if (player.height != standH) {
            const float bottom = player.y + static_cast<float>(player.height);
            player.height = standH;
            player.y = bottom - static_cast<float>(standH);
        }
        t.anim = 1;
        t.timer = 0;
        t.strong = false;
        springAnimating_ = true;
        player.vy = 0.0f;
        player.onGround = false;
        player.crouching = false;
        player.skidding = false;
        break;
    }
}

void World::fireBarBall(const FireBar& bar, int part, float& bx, float& by) const {
    const float cx = static_cast<float>(bar.tx) * 16.0f + 8.0f;
    const float cy = static_cast<float>(bar.ty) * 16.0f + 8.0f;
    // SMB1 FirebarSpinState: 32 angle steps per turn, ball `part` at 8 px
    // steps along the ray. State increasing sweeps up -> right -> down -> left
    // (clockwise on screen, matching SMB1 FirebarSpinDirection 0).
    const int angle = static_cast<int>((bar.spin >> 8) & 0x1F);
    const float th = static_cast<float>(angle) * (6.2831853f / 32.0f);
    const float r = static_cast<float>(part) * kFireBarStepPx;
    bx = cx + r * std::sin(th);
    by = cy - r * std::cos(th);
}

void World::spawnFlame(float x, float y, int targetY) {
    for (auto& f : flames) {
        if (f.active) continue;
        f = Flame{};
        f.active = true;
        f.x = x;
        f.y = y;
        f.targetY = targetY;
        f.yDir = (y < static_cast<float>(targetY)) ? 1
               : (y > static_cast<float>(targetY) ? -1 : 0);
        return;
    }
}

void World::stepFireBars() {
    for (int i = 0; i < fireBarCount; ++i) {
        FireBar& bar = fireBars[i];
        // SMB1 FirebarSpin: add/subtract the speed byte into the 8.8 spin
        // state; the high byte is masked to 5 bits (32 angle steps per turn).
        const int delta = static_cast<int>(bar.dir) * static_cast<int>(bar.speed);
        bar.spin = static_cast<uint16_t>(
            (static_cast<int>(bar.spin) + delta) & 0x1FFF);
        const int balls = fireBarBallCount(bar.length);
        for (int part = 0; part < balls; ++part) {
            float bx = 0.0f, by = 0.0f;
            fireBarBall(bar, part, bx, by);
            if (!overlapPlayer(bx - 4.0f, by - 4.0f, 8, 8)) continue;
            hurtPlayer();
            if (phase != Phase::Playing) return;
        }
    }
}

void World::stepPodoboos() {
    for (int i = 0; i < podobooCount; ++i) {
        Podoboo& p = podoboos[i];
        const float surface = static_cast<float>(p.ty) * 16.0f;
        const float cx = static_cast<float>(p.tx) * 16.0f + 8.0f;
        if (!p.active) {
            if (p.wait > 0) {
                --p.wait;
                continue;
            }
            // SMB1 MovePodoboo relaunch: upward speed $F9 (-7 px/tick).
            p.active = true;
            p.y = surface;
            p.vy = -kPodobooJumpSpeed;
        } else {
            // SMB1 MoveJ_EnemyVertically: gravity 0x1C/256, fall cap 3.
            p.vy += kPodobooGravity;
            if (p.vy > kPodobooMaxFall) p.vy = kPodobooMaxFall;
            p.y += p.vy;
            if (p.vy > 0.0f && p.y >= surface) {
                // Back in the lava: hide, then leap again.
                p.active = false;
                p.wait = kPodobooHideTicks;
                continue;
            }
        }
        if (overlapPlayer(cx - 4.0f, p.y - 4.0f, 8, 8)) {
            hurtPlayer();
            if (phase != Phase::Playing) return;
        }
    }
}

void World::stepFlameStream() {
    const LevelDef& d = def();
    if (d.flameSpawnX < 0 || bossAwake_) return;
    if (!flameStreamArmed_) {
        // SMB1 enemy loader: the $15 frenzy object activates once the screen
        // right edge + 48 px reaches its column.
        const float trigger = cameraX + static_cast<float>(kScreenW) + 48.0f;
        if (static_cast<float>(d.flameSpawnX) * 16.0f > trigger) return;
        flameStreamArmed_ = true;
        flameStreamTimer_ = 0;
    }
    if (flameStreamTimer_ > 0) {
        --flameStreamTimer_;
        return;
    }
    // SMB1 InitBowserFlame: FrenzyEnemyTimer from FlameTimerData + $20
    // (-$10 in Hard Mode), Y from FlameYPosData (deterministic 2-bit cycle
    // stand-in for PseudoRandomBitReg) and X 32 px beyond the right edge.
    const uint8_t idx = static_cast<uint8_t>(flameStreamSpawnCount_ & 7u);
    uint16_t timer = static_cast<uint16_t>(kFlameTimerData[idx]) +
                     kFlameTimerBase;
    if (secondaryHard()) {
        timer = timer > kFlameTimerHardCut ? timer - kFlameTimerHardCut : 0;
    }
    flameStreamTimer_ = timer;
    const int y = kFlameStreamY[flameStreamSpawnCount_ & 3u];
    spawnFlame(cameraX + static_cast<float>(kScreenW) + kFlameEdgeOffset,
               static_cast<float>(y), y);
    ++flameStreamSpawnCount_;
}

void World::stepFlames() {
    for (auto& f : flames) {
        if (!f.active) continue;
        // SMB1 ProcBowserFlame: X_MoveForce -= $40 (or $60 with
        // SecondaryHardMode) each tick; the flame moves left 1 px plus a
        // borrow (2, 1, 1, 1 ... -> 1.25 px/tick; 1.375 with $60) and drifts
        // 1 px/tick toward its FlameYPosData row.
        const uint8_t force = secondaryHard() ? 0x60 : 0x40;
        const bool borrow = f.moveForce < force;
        f.moveForce = static_cast<uint8_t>(f.moveForce - force);
        f.x -= borrow ? 2.0f : 1.0f;
        if (f.yDir != 0) {
            const float target = static_cast<float>(f.targetY);
            if (f.y != target) {
                const float ny = f.y + static_cast<float>(f.yDir);
                f.y = (f.yDir > 0) ? (ny > target ? target : ny)
                                   : (ny < target ? target : ny);
                if (f.y == target) f.yDir = 0;
            }
        }
        if (f.x + static_cast<float>(kFlameWidth) < cameraX) {
            f.active = false;  // left the screen (SMB1 OffscreenBoundsCheck)
            continue;
        }
        if (overlapPlayer(f.x, f.y, 16, kFlameHeight)) {
            hurtPlayer();
            if (phase != Phase::Playing) return;
        }
    }
}

float World::bossSupportY() const {
    if (!bridge.present) return 1e9f;
    const int col = static_cast<int>(
        std::floor((boss.x + static_cast<float>(kBossWidth) * 0.5f) / 16.0f));
    if (isBridgeSolid(col, bridge.y)) return static_cast<float>(bridge.y) * 16.0f;
    return 1e9f;
}

void World::throwHammer() {
    for (auto& h : hammers) {
        if (h.active) continue;
        h = Hammer{};
        h.active = true;
        h.x = boss.x + 2.0f;   // SMB1 SetHPos: enemy X + 2
        h.y = boss.y;
        h.vx = static_cast<float>(boss.dir) * kHammerSpeedX;
        h.vy = -kHammerSpeedY; // SMB1 $FE
        return;
    }
}

void World::defeatBoss() {
    // SMB1 HurtBowser: fifth fireball -> hop (speed $FE), 5000 points, then
    // he falls off the screen (fake Bowser reveals BowserIdentities[world]).
    boss.defeated = true;
    boss.vy = -kBossJumpSpeed;
    addScorePopup(kBossAward, boss.x + static_cast<float>(kBossWidth) * 0.5f, boss.y);
}

void World::stepHammers() {
    for (auto& h : hammers) {
        if (!h.active) continue;
        if (h.holdTicks > 0) {
            // SMB1 ProcHammerObj state > 2: the hammer hovers above the
            // Hammer Bro (enemy X + 2, enemy Y - 10) while the state counts
            // down from $10 to 2; then SetHSpd launches it at vy -2 and
            // vx = HammerXSpdData (+-1 px/tick) in the enemy's facing dir.
            if (h.owner >= 0 && h.owner < enemyCount) {
                const Enemy& o = enemies[h.owner];
                h.x = o.x + 2.0f;
                h.y = o.y - 10.0f;
            }
            --h.holdTicks;
            if (h.holdTicks == 0) {
                const float dir = (h.owner >= 0 && h.owner < enemyCount)
                    ? static_cast<float>(enemies[h.owner].dir) : 1.0f;
                h.vx = dir * kHammerSpeedX;
                h.vy = -kHammerSpeedY;  // SMB1 $FE
            }
            continue;
        }
        // SMB1 ProcHammerObj: gravity 0x10/256, max fall 4, horizontal speed
        // HammerXSpdData ($10/$f0 = 1 px/tick).
        h.vy += kHammerGravity;
        if (h.vy > kHammerMaxFall) h.vy = kHammerMaxFall;
        h.x += h.vx;
        h.y += h.vy;
        if (h.y > 260.0f || h.y + 4.0f < -16.0f ||
            h.x < cameraX - 32.0f ||
            h.x > cameraX + static_cast<float>(kScreenW) + 32.0f) {
            h.active = false;
            continue;
        }
        if (overlapPlayer(h.x - 4.0f, h.y - 4.0f, 8, 8)) {
            // SMB1 PlayerHammerCollision: one bounce per overlap; Starman
            // takes no damage.
            if (!h.touchingPlayer) {
                h.touchingPlayer = true;
                h.vx = -h.vx;
                if (player.starTicks == 0) {
                    hurtPlayer();
                    if (phase != Phase::Playing) return;
                }
            }
        } else {
            h.touchingPlayer = false;
        }
    }
}

void World::stepBoss() {
    if (!boss.active) return;
    if (!bossAwake_) {
        // SMB1 enemy loader gate for an authored boss room: Bowser is not
        // active until the screen right edge + 48 px reaches his column.
        const float trigger = cameraX + static_cast<float>(kScreenW) + 48.0f;
        if (static_cast<float>(boss.originX) > trigger) return;
        bossAwake_ = true;
        flameStreamArmed_ = false;  // SpawnFromMouth clears the frenzy buffer
    }
    if (boss.defeated) {
        // SMB1 defeated Bowser: slow fall (MoveEnemySlowVert) off the screen.
        boss.vy += kBossGravity;
        if (boss.vy > kBossMaxFall) boss.vy = kBossMaxFall;
        boss.y += boss.vy;
        if (boss.y >= kBossKillY) boss.active = false;
        return;
    }
    ++bossTick_;
    // SMB1 BowserControl: patrol 2 px every 4th frame within a 33 px range
    // around his origin (deterministic PRandomRange[0]).
    if ((bossTick_ & 3) == 0) {
        boss.x += kBossMoveStep * static_cast<float>(boss.dir);
        if (boss.x > boss.originX + kBossPatrolRange) {
            boss.x = boss.originX + kBossPatrolRange;
            boss.dir = -1;
        } else if (boss.x < boss.originX - kBossPatrolRange) {
            boss.x = boss.originX - kBossPatrolRange;
            boss.dir = 1;
        }
    }
    if (boss.frameTimer > 1) {
        --boss.frameTimer;
    } else if (boss.frameTimer == 1) {
        // SMB1 MakeBJump: DEC Y and vertical speed $FE (-2 px/tick).
        --boss.frameTimer;
        boss.y -= 1.0f;
        boss.vy = -kBossJumpSpeed;
        boss.onGround = false;
    } else {
        // SMB1 frameTimer == 0: slow fall, hammers in worlds 6-8, then reload
        // the jump timer once landed (EnemyFrameTimer is reloaded at Y >= $80).
        boss.vy += kBossGravity;
        if (boss.vy > kBossMaxFall) boss.vy = kBossMaxFall;
        boss.y += boss.vy;
        const float support = bossSupportY();
        const bool landed = support < 1e8f &&
            boss.y + static_cast<float>(kBossHeight) >= support;
        if (landed) {
            boss.y = support - static_cast<float>(kBossHeight);
            boss.vy = 0.0f;
            boss.onGround = true;
        } else {
            boss.onGround = false;
        }
        if (boss.world >= 6 && (bossTick_ & 3) == 0) throwHammer();
        if (landed) {
            boss.frameTimer = kBossJumpPeriod;
            const float heroCx = player.x + static_cast<float>(player.width) * 0.5f;
            boss.dir = (heroCx < boss.x + static_cast<float>(kBossWidth) * 0.5f) ? -1 : 1;
        }
    }
    // SMB1 ChkFireB: worlds 1-5 and 8 breathe flames (6-7 throw hammers).
    if (boss.world != 6 && boss.world != 7) {
        if (boss.breathTimer > 0) --boss.breathTimer;
        if (boss.breathTimer == 0) {
            static constexpr int16_t kFlameY[4] = {144, 128, 112, 144};
            boss.mouthOpen = !boss.mouthOpen;
            spawnFlame(boss.x - 14.0f, boss.y + 8.0f, kFlameY[boss.breathCount & 3]);
            boss.breathCount = static_cast<uint8_t>((boss.breathCount + 1) & 3);
            boss.breathTimer = static_cast<uint8_t>(
                kBossBreathTicks - (secondaryHard() ? kFlameTimerHardCut : 0));
        }
    }
    if (overlapPlayer(boss.x, boss.y, kBossWidth, kBossHeight)) {
        hurtPlayer();
    }
}

void World::triggerAxe() {
    if (!axe.present || axe.collected) return;
    axe.collected = true;
    collapseTimer_ = 0;
    collapseNeeded_ = boss.active && !boss.defeated;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.crouching = false;
    player.skidding = false;
    player.animTicks = 0;
    player.animDistance = 0.0f;
    phase = Phase::CastleVictory;
    phaseTimer = 0;
    musicCue = MusicCue::Stop;
}

void World::stepCastleVictory() {
    ++phaseTimer;
    // SMB1 BridgeCollapse: a living Bowser's bridge drops one tile every 4
    // ticks from the right end; once the whole bridge is gone Bowser's state
    // turns defeated ($40) and he falls slowly into the lava until Y >= $E0.
    if (collapseNeeded_ && bridge.present && bridge.removed < bridge.width) {
        if (++collapseTimer_ >= kBridgeCollapseTicks) {
            collapseTimer_ = 0;
            ++bridge.removed;
            ++blockRevision;  // the scene rebuilds the remaining bridge bodies
        }
    }
    const bool bridgeGone = !bridge.present || bridge.removed >= bridge.width;
    const bool collapseDone = !collapseNeeded_ || bridgeGone;
    if (boss.active) {
        if (!boss.defeated && collapseDone && collapseNeeded_) {
            boss.defeated = true;
            boss.vy = 0.0f;
        }
        if (boss.defeated) {
            boss.vy += kBossGravity;
            if (boss.vy > kBossMaxFall) boss.vy = kBossMaxFall;
            boss.y += boss.vy;
            if (boss.y >= kBossKillY) boss.active = false;
        }
    }
    if (collapseDone && !boss.active) {
        // VictoryMode PrintVictoryMessages: worlds 1-7 show the Mushroom
        // Retainer message and move on; world 8 shows the Princess ending.
        ending_ = boss.world >= 8;
        castleMsgStage_ = 0;
        castleMsgTimer_ = 0;
        phase = Phase::CastleMessage;
        phaseTimer = 0;
        if (ending_) musicCue = MusicCue::Clear;  // SMB1 victory music on the ending
    }
}

void World::stepCastleMessage() {
    const uint8_t count = ending_ ? kEndingMessageCount : kRetainerMessageCount;
    if (++castleMsgTimer_ < kCastleMessageTicks) return;
    castleMsgTimer_ = 0;
    if (castleMsgStage_ + 1 < count) {
        ++castleMsgStage_;
    } else if (!ending_) {
        // Worlds 1-7: the next world starts (same progression as the flagpole).
        advanceLevel();
    }
    // The world-8 ending stays on the last line until B is pressed.
}

bool World::touchesLava() const {
    // D7: a hero standing on a moving platform is supported above the surface
    // (the 8-4 HoriPlatform rides row 13 over the lava pool 66..74).
    for (int i = 0; i < platformCount; ++i) {
        if (standingOnPlatform(platforms[i])) return false;
    }
    const float feet = player.y + static_cast<float>(player.height);
    const float left = player.x;
    const float right = player.x + static_cast<float>(player.width);
    for (int i = 0; i < lavaCount; ++i) {
        const Lava& l = lava[i];
        const float lx = static_cast<float>(l.tx) * 16.0f;
        const float ly = static_cast<float>(l.ty) * 16.0f;
        const float lw = static_cast<float>(l.w) * 16.0f;
        if (right <= lx || left >= lx + lw) continue;
        if (feet >= ly) return true;
    }
    return false;
}

void World::respawnAfterDeath() {
    if (lives > 0) --lives;
    if (lives == 0) {
        phase = Phase::GameOver;
        phaseTimer = 0;
        continueAvailable_ = true;
        continueLevel_ = LevelId::World11;
        for (int i = 0; i < static_cast<int>(LevelId::Count); ++i) {
            const LevelId id = static_cast<LevelId>(i);
            if (levelDef(id).world == def().world) {
                continueLevel_ = id;
                break;
            }
        }
        musicCue = MusicCue::GameOver;
        return;
    }
    const uint8_t respawnRoom = roomDef().subRoom ? savedRoom_ : room;
    const bool hadCheckpoint = checkpointReached_;
    const int cpX = def().checkpointX;
    const uint8_t startFeetY = def().startFeetY;
    const uint8_t startRoom = def().startRoom;
    const uint8_t startTileX = def().startTileX;
    startLevel(level, false);
    if (respawnRoom != room && respawnRoom < def().roomCount) {
        // Died in another room of the level (e.g. the 1-2 underground): keep
        // that room, its own objects and floor.
        const RoomDef& r = def().rooms[respawnRoom];
        room = respawnRoom;
        baseSolid_ = r.solid;
        mapW_ = r.width;
        mapH_ = r.height;
        loadRoomObjects(room);
        initPlatforms();
        musicCue = roomMusic();
        // SMB1 area respawn: place the hero on the arrival into that room when
        // a warp targets it (8-4 water: pipe B, EmergeStanding local toX 4,
        // feet row 11, camera clamped like enterRoom); otherwise keep the
        // legacy start-column placement.
        const WarpDef* arrivalWarp = nullptr;
        for (int i = 0; i < def().warpCount; ++i) {
            const WarpDef& w = def().warps[i];
            if (w.toRoom == respawnRoom &&
                (w.arrival == WarpArrival::EmergeStanding ||
                 w.arrival == WarpArrival::DropFromTop)) {
                arrivalWarp = &w;
                break;
            }
        }
        if (arrivalWarp != nullptr && arrivalWarp->arrival == WarpArrival::DropFromTop) {
            player.x = static_cast<float>(arrivalWarp->toX) * 16.0f + 2.0f;
            player.y = -static_cast<float>(player.height);
            cameraX = 0.0f;
        } else if (arrivalWarp != nullptr) {
            player.x = static_cast<float>(arrivalWarp->toX) * 16.0f -
                       static_cast<float>(player.width) * 0.5f;
            player.y = static_cast<float>(arrivalWarp->toFeetY) * 16.0f -
                       static_cast<float>(player.height);
            float targetCam = player.x + static_cast<float>(player.width) * 0.5f -
                              kCameraAnchor;
            const float maxCam = static_cast<float>(mapW_ * 16 - kScreenW);
            if (targetCam < 0.0f) targetCam = 0.0f;
            if (targetCam > maxCam) targetCam = maxCam;
            cameraX = targetCam;
        } else {
            const float rx = (respawnRoom == startRoom)
                ? static_cast<float>(startTileX) * 16.0f + 2.0f
                : 2.0f * 16.0f + 2.0f;
            player.x = rx;
            player.y = static_cast<float>(startFeetY) * 16.0f -
                       static_cast<float>(player.height);
            cameraX = 0.0f;
        }
    }
    if (hadCheckpoint && cpX >= 0) {
        // SMB1 halfway page: restart at the left edge of the checkpoint page.
        checkpointReached_ = true;
        player.x = static_cast<float>(cpX) * 16.0f + 2.0f;
        player.y = static_cast<float>(startFeetY) * 16.0f -
                   static_cast<float>(player.height);
        cameraX = static_cast<float>(cpX) * 16.0f;
    }
}

// ---------------------------------------------------------------------------
// Tick: end
// ---------------------------------------------------------------------------

void World::endTick() {
    if (freezeTick_) {
        freezeTick_ = false;
        return;
    }
    // SMB1 FrameCounter: increments every frame (drives the every-other-tick
    // current pull and the boss cadence).
    ++frameCounter_;
    // Score popups and debris keep animating during non-playing phases
    // (flagpole slide/walk, clear countdown, fireworks, death).
    if (phase != Phase::Playing) stepEffects();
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
                if (pendingWarp_ < def().warpCount) applyWarp(def().warps[pendingWarp_]);
            }
            return;
        }

        case Phase::PipeWarp: {
            ++phaseTimer;
            // Slide right into the pipe mouth, then vanish behind its rim
            // (SMB1 side-pipe entry; the intro area uses this too).
            if (player.visible && pendingWarp_ < def().warpCount) {
                const WarpDef& w = def().warps[pendingWarp_];
                const float mouthIn = static_cast<float>(w.x) * 16.0f + 8.0f;
                player.x += 0.75f;
                ++player.animTicks;
                if (player.x + static_cast<float>(player.width) * 0.5f >= mouthIn) {
                    player.visible = false;
                }
            }
            if (phaseTimer >= kPipeTicks) {
                if (pendingWarp_ < def().warpCount) applyWarp(def().warps[pendingWarp_]);
            }
            return;
        }

        case Phase::FlagSlide: {
            const float baseTop = static_cast<float>(def().flagpoleBaseY + 1) * 16.0f;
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
            const float doorX = static_cast<float>(def().castleX + 2) * 16.0f;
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
            } else if (fireworksDue_ > 0) {
                phase = Phase::Fireworks;
                fireworksLeft_ = fireworksDue_;
                fireworkTimer_ = 0;
                fireworkLaunchCount_ = 0;
            } else {
                phase = Phase::LevelComplete;
                phaseTimer = 0;
            }
            return;
        }

        case Phase::Fireworks: {
            for (auto& fw : fireworks) {
                if (!fw.active) continue;
                if (++fw.timer >= kFireworkTicks) fw.active = false;
            }
            ++fireworkTimer_;
            if (fireworkTimer_ < kFireworkInterval) return;
            fireworkTimer_ = 0;
            if (fireworksLeft_ > 0) {
                --fireworksLeft_;
                // Alternate bursts around the castle in the sky.
                static constexpr int8_t kOffX[6] = {1, 6, -3, 4, -5, 8};
                static constexpr int8_t kOffY[6] = {5, 6, 4, 3, 6, 5};
                const uint8_t k = fireworkLaunchCount_ % 6;
                Firework* fw = nullptr;
                for (auto& f : fireworks) {
                    if (!f.active) { fw = &f; break; }
                }
                const float fx = static_cast<float>(def().castleX + kOffX[k]) * 16.0f + 8.0f;
                const float fy = static_cast<float>(kOffY[k]) * 16.0f + 8.0f;
                if (fw != nullptr) {
                    fw->active = true;
                    fw->x = fx;
                    fw->y = fy;
                    fw->timer = 0;
                    fw->variant = k;
                }
                addScorePopup(500, fx, fy);
                emitSfx(Sfx::Firework);
                ++fireworkLaunchCount_;
            } else {
                bool anyBurst = false;
                for (const auto& fw : fireworks) anyBurst = anyBurst || fw.active;
                if (!anyBurst) {
                    phase = Phase::LevelComplete;
                    phaseTimer = 0;
                }
            }
            return;
        }

        case Phase::GameOver:
            ++phaseTimer;
            if (phaseTimer >= kGameOverTicks) enterTitle();
            return;

        case Phase::Title:
            return;

        case Phase::WorldCard:
            if (phaseTimer > 0) --phaseTimer;
            if (phaseTimer == 0) {
                const LevelId id = pendingLevel_;
                const bool keep = pendingKeepPower_;
                startLevel(id, keep);
            }
            return;

        case Phase::CastleVictory:
            stepCastleVictory();
            return;

        case Phase::CastleMessage:
            stepCastleMessage();
            return;

        case Phase::LevelComplete:
            return;

        case Phase::Playing:
            break;
    }

    ++player.animTicks;
    stepTimers();
    if (phase != Phase::Playing) return;

    stepVines();
    stepTrampolines();
    stepFireBars();
    if (phase != Phase::Playing) return;
    stepPodoboos();
    if (phase != Phase::Playing) return;
    stepFlameStream();
    stepFlames();
    if (phase != Phase::Playing) return;
    stepBoss();
    if (phase != Phase::Playing) return;
    stepHammers();
    if (phase != Phase::Playing) return;
    stepEnemies();
    if (phase != Phase::Playing) return;
    stepFireballs();
    stepItems();
    if (phase != Phase::Playing) return;
    stepCoins();
    stepPlayerEnemyInteractions();
    if (phase != Phase::Playing) return;

    if (player.onGround) stompChain = 0;

    updateCamera();
    // SMB1 OffscreenBoundsCheck (RunNormalEnemies, after enemy movement and
    // with the frame's screen bounds): erase normal enemies that left the
    // extended screen bounds. A shell left behind cannot bounce back later.
    for (int i = 0; i < enemyCount; ++i) {
        eraseIfOffscreen(enemies[i]);
    }
    handleLoops();
    if (phase != Phase::Playing) return;

    // SMB1 halfway page: reaching it sets the checkpoint for the next life.
    if (!checkpointReached_ && def().checkpointX >= 0 &&
        cameraX >= static_cast<float>(def().checkpointX) * 16.0f) {
        checkpointReached_ = true;
    }

    handleFlagpole();
    if (phase == Phase::Playing) handleWarps();
    if (phase != Phase::Playing) return;

    // SMB1 HandleAxeMetatile: touching the axe tile starts the victory mode
    // (bridge collapse and Bowser's fall).
    if (axe.present && !axe.collected &&
        overlapPlayer(static_cast<float>(axe.tx) * 16.0f,
                      static_cast<float>(axe.ty) * 16.0f, 16, 16)) {
        triggerAxe();
        return;
    }

    if (!engineMovedPlayer_) applyPlatformCarry();

    // SMB1 CloudExit: falling below the Coin Heaven cloud floor returns to
    // the main room on top of the vine block.
    if (inCoinHeaven() && player.y > kCoinHeavenExitY) {
        exitCoinHeaven();
        return;
    }

    if (player.y > 256.0f || touchesLava()) {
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
