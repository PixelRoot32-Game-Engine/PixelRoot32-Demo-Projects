#include "scenes/SuperPixelrootScene.h"

#include "GameConstants.h"

namespace superpixelroot {

// ---------------------------------------------------------------------------
// Tool hooks (bench/autoplay/native viewer)
// ---------------------------------------------------------------------------

void SuperPixelrootScene::debugStartInBonusRoom() {
    debugStartInRoom(rules::LevelId::World11, 1);
}

void SuperPixelrootScene::debugStartInLevel(rules::LevelId id) {
    world.debugStartInLevel(id);
    rebuildForLevel();
    syncActorFromRules();
}

void SuperPixelrootScene::debugStartInRoom(rules::LevelId id, uint8_t roomIndex) {
    world.debugStartInRoom(id, roomIndex);
    rebuildForLevel();
    syncActorFromRules();
}

void SuperPixelrootScene::debugTeleportPlayer(float x, float feetY) {
    world.teleportPlayerFeet(x, feetY);
    world.player.onGround = false;
    syncActorFromRules();
}

void SuperPixelrootScene::debugSetPlayerBig(bool big) {
    const float feet = world.player.y + static_cast<float>(world.player.height);
    world.player.big = big;
    world.player.fire = big && world.player.fire;
    world.player.crouching = false;
    world.player.height = big ? rules::kPlayerBigHeight : rules::kPlayerSmallHeight;
    world.player.y = feet - static_cast<float>(world.player.height);
    syncActorFromRules();
}

void SuperPixelrootScene::debugAddTrampoline(int tx, int ty) {
    if (world.trampolineCount >= rules::World::kMaxTrampolines) return;
    rules::Trampoline t;
    t.tx = static_cast<uint16_t>(tx);
    t.ty = static_cast<uint8_t>(ty);
    world.trampolines[world.trampolineCount++] = t;
    buildTrampolineBodies();
}

void SuperPixelrootScene::debugAddLava(int tx, int ty, int wTiles, int hTiles) {
    if (world.lavaCount >= rules::World::kMaxLava) return;
    rules::Lava l;
    l.tx = static_cast<uint16_t>(tx);
    l.ty = static_cast<uint8_t>(ty);
    l.w = static_cast<uint8_t>(wTiles);
    l.h = static_cast<uint8_t>(hTiles);
    world.lava[world.lavaCount++] = l;
}

void SuperPixelrootScene::debugAddFireBar(int tx, int ty, int length, int speed, int dir) {
    if (world.fireBarCount >= rules::World::kMaxFireBars) return;
    rules::FireBar b;
    b.tx = static_cast<uint16_t>(tx);
    b.ty = static_cast<uint8_t>(ty);
    b.length = static_cast<uint8_t>(length);
    b.speed = speed ? rules::World::kFireBarSpeedFast : rules::World::kFireBarSpeedSlow;
    b.dir = dir ? -1 : 1;
    world.fireBars[world.fireBarCount++] = b;
}

void SuperPixelrootScene::debugAddPodoboo(int tx, int ty) {
    if (world.podobooCount >= rules::World::kMaxPodoboos) return;
    rules::Podoboo p;
    p.tx = static_cast<uint16_t>(tx);
    p.ty = static_cast<uint8_t>(ty);
    p.y = static_cast<float>(ty) * TILE_SIZE;
    world.podoboos[world.podobooCount++] = p;
}

void SuperPixelrootScene::debugSpawnFlame(float x, float y, int targetY) {
    world.spawnFlame(x, y, targetY);
}

void SuperPixelrootScene::debugSetUnderwater(bool on) {
    world.debugSetUnderwater(on);
}

void SuperPixelrootScene::debugAddCurrent(int tx, int widthTiles) {
    if (world.currentCount >= rules::World::kMaxCurrents) return;
    rules::Current c;
    c.tx = static_cast<uint16_t>(tx);
    c.widthTiles = static_cast<uint8_t>(widthTiles);
    world.currents[world.currentCount++] = c;
}

void SuperPixelrootScene::debugAddEnemy(rules::EnemyType type, int tx, int ty) {
    if (world.enemyCount >= rules::World::kMaxEnemies) return;
    rules::Enemy e;
    e.type = type;
    e.state = rules::EnemyState::Inactive;
    e.spawnX = static_cast<uint16_t>(tx);
    e.spawnFeetRow = static_cast<uint8_t>(ty);
    e.spawnRoom = world.room;
    e.spawnGroup = 0;
    e.spawned = false;
    e.dir = -1;
    e.w = 14;
    const bool smallFoe = (type == rules::EnemyType::Goomba ||
                           type == rules::EnemyType::CheepRed ||
                           type == rules::EnemyType::CheepGray ||
                           type == rules::EnemyType::Blooper ||
                           type == rules::EnemyType::Buzzy ||
                           type == rules::EnemyType::Spiny);
    e.h = smallFoe ? 14 : 24;
    e.x = static_cast<float>(tx) * TILE_SIZE + 1.0f;
    e.y = static_cast<float>(ty) * TILE_SIZE - static_cast<float>(e.h);
    e.baseY = e.y;
    world.enemies[world.enemyCount++] = e;
}

void SuperPixelrootScene::debugAddVineBlock(int tx, int ty) {
    const int bi = world.findBlock(tx, ty);
    if (bi >= 0) {
        world.blocks[bi].kind = rules::BlockKind::VineBrick;
        world.blocks[bi].state = rules::BlockState::Active;
    } else if (world.blockCount < rules::World::kMaxBlocks) {
        rules::Block b;
        b.kind = rules::BlockKind::VineBrick;
        b.state = rules::BlockState::Active;
        b.tx = static_cast<uint16_t>(tx);
        b.ty = static_cast<uint8_t>(ty);
        world.blocks[world.blockCount++] = b;
    }
    rebuildTileBodiesOnly();
}

void SuperPixelrootScene::debugAddCannon(int tx, int ty, int heightTiles) {
    if (world.cannonCount >= rules::World::kMaxCannons) return;
    rules::Cannon c;
    c.tx = static_cast<uint16_t>(tx);
    c.ty = static_cast<uint8_t>(ty);
    c.heightTiles = static_cast<uint8_t>(heightTiles);
    c.timer = 0;
    world.cannons[world.cannonCount++] = c;
    buildCannonBodies();
}

void SuperPixelrootScene::debugAddCoral(int tx, int ty, int wTiles, int hTiles) {
    if (world.coralCount >= rules::World::kMaxCorals) return;
    rules::Coral c;
    c.tx = static_cast<uint16_t>(tx);
    c.ty = static_cast<uint8_t>(ty);
    c.w = static_cast<uint8_t>(wTiles);
    c.h = static_cast<uint8_t>(hTiles);
    world.corals[world.coralCount++] = c;
    // Coral is not in the exported behavior layer; rebuild the room bodies so
    // the engine collides with the new reef.
    rebuildTileBodiesOnly();
}

void SuperPixelrootScene::debugAddBossRoom(int worldNumber, int bossTx, int bossFeetTy,
                                           int axeTx, int axeTy, int bridgeTx,
                                           int bridgeTy, int bridgeWidth) {
    world.debugStartBossRoom(worldNumber, bossTx, bossFeetTy, axeTx, axeTy,
                             bridgeTx, bridgeTy, bridgeWidth);
    buildBridgeBodies();
}

void SuperPixelrootScene::debugGrabAxe() {
    world.triggerAxeForTest();
}

// ---------------------------------------------------------------------------
// Native level viewer
// ---------------------------------------------------------------------------

void SuperPixelrootScene::viewerLoad(rules::LevelId id, uint8_t roomIndex) {
    const uint8_t roomCount = rules::levelDef(id).roomCount;
    if (roomIndex >= roomCount) roomIndex = 0;
    world.debugStartInRoom(id, roomIndex);
    world.debugRevealEnemies();
    world.cameraX = 0.0f;
}

void SuperPixelrootScene::updateViewer() {
    const rules::InputState in = readInput();
    const auto pressed = [](bool now, bool before) { return now && !before; };
    const rules::LevelDef& d = world.def();

    // Up/Down: previous/next room of the level (wraps; a 1-room level ignores
    // it). Start: next level (1-1 -> ... -> 6-4 -> 7-1 -> 7-2 -> 7-3 -> 7-4 ->
    // 8-1 -> 8-2 -> 8-3 -> 8-4 -> 1-1), always room 0.
    if (d.roomCount > 1) {
        if (pressed(in.up, viewerPrev_.up)) {
            const uint8_t r = (world.room == 0)
                ? static_cast<uint8_t>(d.roomCount - 1)
                : static_cast<uint8_t>(world.room - 1);
            viewerLoad(world.level, r);
        } else if (pressed(in.down, viewerPrev_.down)) {
            const uint8_t r =
                static_cast<uint8_t>((world.room + 1) % d.roomCount);
            viewerLoad(world.level, r);
        }
    }
    if (pressed(in.start, viewerPrev_.start)) {
        viewerLoad(rules::nextLevel(world.level), 0);
    }
    viewerPrev_ = in;

    // Left/Right: pan the camera (hold B to pan fast), clamped to the room.
    const float pan = in.run ? 8.0f : 2.0f;
    if (in.left) world.cameraX -= pan;
    if (in.right) world.cameraX += pan;
    float maxCam = static_cast<float>(world.mapWidth() * TILE_SIZE - 240);
    if (maxCam < 0.0f) maxCam = 0.0f;
    if (world.cameraX < 0.0f) world.cameraX = 0.0f;
    if (world.cameraX > maxCam) world.cameraX = maxCam;

    if (world.levelRevision != builtRevision) {
        rebuildForLevel();
    } else if (world.blockRevision != builtBlockRevision) {
        rebuildTileBodiesOnly();
    }
    syncActorFromRules();
}

}  // namespace superpixelroot
