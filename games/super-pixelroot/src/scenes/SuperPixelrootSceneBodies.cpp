#include "scenes/SuperPixelrootScene.h"

#include <cstring>

#include <physics/TileAttributes.h>

#include "GameConstants.h"
#include "scenes/SuperPixelrootLevelVisuals.h"
#include "scenes/SuperPixelrootPalette.h"

namespace pr32 = pixelroot32;

namespace superpixelroot {

namespace {

using namespace palette;  // kCol*, sc(), rnd(), mask bits, isSkyTheme

}  // namespace

// ---------------------------------------------------------------------------
// Physics bodies from the exported tilemap behavior layers
// ---------------------------------------------------------------------------

void SuperPixelrootScene::cleanupStaticBodies() {
    for (int i = 0; i < tileBodyCount; ++i) {
        if (tileBodies[i] != nullptr) {
            removeEntity(tileBodies[i]);
            delete tileBodies[i];
            tileBodies[i] = nullptr;
        }
    }
    tileBodyCount = 0;
    for (auto& b : blockBodies) {
        if (b != nullptr) {
            removeEntity(b);
            delete b;
            b = nullptr;
        }
    }
    for (auto& b : trampolineBodies) {
        if (b != nullptr) {
            removeEntity(b);
            delete b;
            b = nullptr;
        }
    }
    for (auto& b : bridgeBodies) {
        if (b != nullptr) {
            removeEntity(b);
            delete b;
            b = nullptr;
        }
    }
    for (auto& b : coralBodies) {
        if (b != nullptr) {
            removeEntity(b);
            delete b;
            b = nullptr;
        }
    }
    for (auto& b : cannonBodies) {
        if (b != nullptr) {
            removeEntity(b);
            delete b;
            b = nullptr;
        }
    }
}

void SuperPixelrootScene::cleanupPlatformActors() {
    for (int i = 0; i < platformActorCount; ++i) {
        if (platformActors[i] != nullptr) {
            removeEntity(platformActors[i]);
            delete platformActors[i];
            platformActors[i] = nullptr;
        }
    }
    platformActorCount = 0;
}

void SuperPixelrootScene::buildTileBodies(const pr32::physics::TileBehaviorLayer& layer,
                                          const pr32::gameplay::RoomData& room) {
    const int layerW = static_cast<int>(layer.width);
    const int layerH = static_cast<int>(layer.height);
    const int colStart = static_cast<int>(room.originCol);
    const int rowStart = static_cast<int>(room.originRow);
    const int w = static_cast<int>(room.cols);
    const int h = static_cast<int>(room.rows);
    if (layer.data == nullptr || w <= 0 || h <= 0) return;
    if (colStart < 0 || rowStart < 0 || colStart + w > layerW || rowStart + h > layerH) return;
    // Widest room grid: World 8-1 main 389x15 and World 8-4 castle 320x15.
    if (w > 392 || h > 255) return;

    // Broken bricks are excluded so the player can walk through them; every
    // other solid cell (including active bricks and interactive blocks) is
    // merged into rectangles. `brokenMask` is built once per rebuild instead
    // of scanning the block table per cell.
    std::memset(brokenMask, 0, sizeof(brokenMask));
    for (int i = 0; i < world.blockCount; ++i) {
        const rules::Block& b = world.blocks[i];
        if (b.state != rules::BlockState::Broken) continue;
        if (b.tx < w && b.ty < h) {
            setMaskBit(brokenMask, static_cast<int>(b.ty) * w + static_cast<int>(b.tx));
        }
    }
    auto solid = [&](int x, int y) -> bool {
        if (layer.data[(rowStart + y) * layerW + colStart + x] == 0) return false;
        if (maskBit(brokenMask, y * w + x)) return false;
        return true;
    };

    // Greedy 2D rectangle cover: extend each run to the right, then downward
    // while the whole width stays solid. Fewer StaticActor bodies means fewer
    // entries scanned by every collision query (the engine's checkCollision is
    // a linear scan over the collision system's entity list).
    uint8_t coverEnd[392];
    std::memset(coverEnd, 0, sizeof(coverEnd));
    for (int y = 0; y < h; ++y) {
        int x = 0;
        while (x < w) {
            if (!solid(x, y) || coverEnd[x] > y) {
                ++x;
                continue;
            }
            const int x0 = x;
            while (x < w && solid(x, y) && coverEnd[x] <= y) ++x;
            const int x1 = x;
            int y1 = y + 1;
            while (y1 < h) {
                bool fullRow = true;
                for (int cx = x0; cx < x1; ++cx) {
                    if (!solid(cx, y1) || coverEnd[cx] > y1) {
                        fullRow = false;
                        break;
                    }
                }
                if (!fullRow) break;
                ++y1;
            }
            for (int cx = x0; cx < x1; ++cx) coverEnd[cx] = static_cast<uint8_t>(y1);
            if (tileBodyCount >= kMaxTileBodies) return;
            auto* body = new pr32::physics::StaticActor(
                pr32::math::toScalar(static_cast<float>(x0 * TILE_SIZE)),
                pr32::math::toScalar(static_cast<float>(y * TILE_SIZE)),
                (x1 - x0) * TILE_SIZE, (y1 - y) * TILE_SIZE);
            body->setCollisionLayer(kLayerTiles);
            body->setCollisionMask(0);  // passive: the player's mask queries it
            addEntity(body);
            tileBodies[tileBodyCount++] = body;
        }
    }
}

void SuperPixelrootScene::buildBlockBodies() {
    for (auto& b : blockBodies) b = nullptr;
    // Bricks and question blocks are part of the merged tile rectangles
    // (broken bricks are excluded on rebuild). Invisible hidden blocks and
    // vine blocks (drawn flat by the scene) need their own body.
    for (int i = 0; i < world.blockCount && i < rules::World::kMaxBlocks; ++i) {
        const rules::Block& b = world.blocks[i];
        if (b.kind != rules::BlockKind::HiddenOneUp &&
            b.kind != rules::BlockKind::HiddenCoin &&
            b.kind != rules::BlockKind::VineBrick) {
            continue;
        }
        auto* body = new pr32::physics::StaticActor(
            pr32::math::toScalar(static_cast<float>(b.tx) * TILE_SIZE),
            pr32::math::toScalar(static_cast<float>(b.ty) * TILE_SIZE), TILE_SIZE, TILE_SIZE);
        body->setCollisionLayer(kLayerTiles);
        body->setCollisionMask(0);
        addEntity(body);
        blockBodies[i] = body;
    }
}

void SuperPixelrootScene::buildTrampolineBodies() {
    // Jumping boards are drawn by the scene and are not painted in the
    // tilemap, so each gets its own 16x32 solid body (two tiles tall).
    for (auto& b : trampolineBodies) b = nullptr;
    for (int i = 0; i < world.trampolineCount && i < rules::World::kMaxTrampolines; ++i) {
        const rules::Trampoline& t = world.trampolines[i];
        auto* body = new pr32::physics::StaticActor(
            pr32::math::toScalar(static_cast<float>(t.tx) * TILE_SIZE),
            pr32::math::toScalar(static_cast<float>(t.ty) * TILE_SIZE), TILE_SIZE, 2 * TILE_SIZE);
        body->setCollisionLayer(kLayerTiles);
        body->setCollisionMask(0);
        addEntity(body);
        trampolineBodies[i] = body;
    }
}

void SuperPixelrootScene::buildBridgeBodies() {
    // Boss-room bridge tiles are drawn by the scene and not painted in the
    // tilemap: every remaining tile gets its own 16x16 solid body (collapsed
    // tiles bump blockRevision, which rebuilds these).
    for (auto& b : bridgeBodies) b = nullptr;
    const rules::Bridge& br = world.bridge;
    if (!br.present) return;
    const int remain = static_cast<int>(br.width) - static_cast<int>(br.removed);
    int n = 0;
    for (int i = 0; i < remain && n < kMaxBridgeTiles; ++i) {
        auto* body = new pr32::physics::StaticActor(
            pr32::math::toScalar(static_cast<float>(br.x + i) * TILE_SIZE),
            pr32::math::toScalar(static_cast<float>(br.y) * TILE_SIZE), TILE_SIZE, TILE_SIZE);
        body->setCollisionLayer(kLayerTiles);
        body->setCollisionMask(0);
        addEntity(body);
        bridgeBodies[n++] = body;
    }
}

void SuperPixelrootScene::buildCoralBodies() {
    // Coral reefs are drawn by the scene and not painted in the tilemap: one
    // solid rectangle per reef (rules solidity comes from isCoralSolid).
    for (auto& b : coralBodies) b = nullptr;
    int n = 0;
    for (int i = 0; i < world.coralCount && i < rules::World::kMaxCorals; ++i) {
        const rules::Coral& c = world.corals[i];
        auto* body = new pr32::physics::StaticActor(
            pr32::math::toScalar(static_cast<float>(c.tx) * TILE_SIZE),
            pr32::math::toScalar(static_cast<float>(c.ty) * TILE_SIZE),
            static_cast<int>(c.w) * TILE_SIZE, static_cast<int>(c.h) * TILE_SIZE);
        body->setCollisionLayer(kLayerTiles);
        body->setCollisionMask(0);
        addEntity(body);
        coralBodies[n++] = body;
    }
}

void SuperPixelrootScene::buildProceduralRoomBodies() {
    // Coin Heaven (and any other unexported sky room) is drawn procedurally:
    // give every solid cloud cell its own static body.
    const int w = world.mapWidth();
    const int h = world.mapHeight();
    for (int ty = 0; ty < h; ++ty) {
        for (int tx = 0; tx < w; ++tx) {
            if (!world.isCellSolid(tx, ty)) continue;
            if (tileBodyCount >= kMaxTileBodies) return;
            auto* body = new pr32::physics::StaticActor(
                pr32::math::toScalar(static_cast<float>(tx * TILE_SIZE)),
                pr32::math::toScalar(static_cast<float>(ty * TILE_SIZE)), TILE_SIZE, TILE_SIZE);
            body->setCollisionLayer(kLayerTiles);
            body->setCollisionMask(0);
            addEntity(body);
            tileBodies[tileBodyCount++] = body;
        }
    }
}

void SuperPixelrootScene::buildCannonBodies() {
    // Turtle Cannons are drawn by the scene and are not painted in the tilemap:
    // one solid body per cannon stack (rules solidity comes from
    // isCannonSolid).
    for (auto& b : cannonBodies) b = nullptr;
    for (int i = 0; i < world.cannonCount && i < rules::World::kMaxCannons; ++i) {
        const rules::Cannon& c = world.cannons[i];
        auto* body = new pr32::physics::StaticActor(
            pr32::math::toScalar(static_cast<float>(c.tx) * TILE_SIZE),
            pr32::math::toScalar(static_cast<float>(c.ty) * TILE_SIZE),
            TILE_SIZE, static_cast<int>(c.heightTiles) * TILE_SIZE);
        body->setCollisionLayer(kLayerTiles);
        body->setCollisionMask(0);
        addEntity(body);
        cannonBodies[i] = body;
    }
}

void SuperPixelrootScene::rebuildPlatforms() {
    cleanupPlatformActors();
    for (int i = 0; i < world.platformCount && i < rules::World::kMaxPlatforms; ++i) {
        const rules::Platform& p = world.platforms[i];
        auto* actor = new pr32::physics::KinematicActor(
            pr32::math::toScalar(p.x), pr32::math::toScalar(p.y), p.w, p.h);
        actor->setCollisionLayer(kLayerTiles);
        actor->setCollisionMask(0);
        actor->setOneWay(true);
        addEntity(actor);
        platformActors[platformActorCount++] = actor;
    }
}

void SuperPixelrootScene::rebuildForLevel() {
    builtRevision = world.levelRevision;
    builtBlockRevision = world.blockRevision;

    const LevelVisuals& vis = visualsFor(world.level);
    const bool levelChanged = builtLevel != static_cast<uint8_t>(world.level);
    if (levelChanged) {
        builtLevel = static_cast<uint8_t>(world.level);
        // Each exported tilemap installs its own background palette; tiles
        // reference that palette's indices.
        vis.initTilemap();
        // The generated headers store MAP_WIDTH/MAP_HEIGHT as uint8_t (the
        // ToolSuite exporter is unchanged), so World 8-1's 389 and World 8-4's
        // 392 column extents truncate on assignment. Sync the tilemap and
        // foreground extents from the exported rooms (max origin + size).
        int sceneW = 0;
        int sceneH = 0;
        for (uint16_t r = 0; r < vis.roomLayer->roomCount; ++r) {
            const auto& room = vis.roomLayer->rooms[r];
            const int right = static_cast<int>(room.originCol + room.cols);
            const int bottom = static_cast<int>(room.originRow + room.rows);
            if (right > sceneW) sceneW = right;
            if (bottom > sceneH) sceneH = bottom;
        }
        if (sceneW > 0 && sceneH > 0) {
            vis.tilemap->width = static_cast<uint16_t>(sceneW);
            vis.tilemap->height = static_cast<uint16_t>(sceneH);
            if (vis.foreground != nullptr) {
                vis.foreground->width = static_cast<uint16_t>(sceneW);
                vis.foreground->height = static_cast<uint16_t>(sceneH);
            }
        }
        std::memset(tileVisibleMask, 0, sizeof(tileVisibleMask));
        const uint8_t* indices = vis.tilemap->indices;
        for (int i = 0; i < vis.cells; ++i) {
            if (indices[i] > 1) setMaskBit(tileVisibleMask, i);
        }
        vis.tilemap->runtimeMask = tileVisibleMask;
        if (pr32::gameplay::buildRoomGraph(*vis.roomLayer, roomGraph) > 0) {
            setRoomGraph(&roomGraph);
        }
    }

    buildRoomBodies();
    if (world.room < vis.roomLayer->roomCount && roomGraph.roomCount() > 0) {
        roomGraph.enterRoom(world.room, nullptr);
    }
    rebuildPlatforms();
    syncPlatformActors();
}

void SuperPixelrootScene::buildRoomBodies() {
    const LevelVisuals& vis = visualsFor(world.level);
    cleanupStaticBodies();
    const uint8_t roomIdx = world.room;
    if (roomIdx < vis.roomLayer->roomCount) {
        buildTileBodies(*vis.behaviorLayer, vis.roomLayer->rooms[roomIdx]);
    } else {
        buildProceduralRoomBodies();
    }
    buildBlockBodies();
    buildTrampolineBodies();
    buildBridgeBodies();
    buildCoralBodies();
    buildCannonBodies();
}

void SuperPixelrootScene::rebuildTileBodiesOnly() {
    builtBlockRevision = world.blockRevision;
    buildRoomBodies();
}

}  // namespace superpixelroot
