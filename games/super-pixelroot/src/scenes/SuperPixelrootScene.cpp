#include "scenes/SuperPixelrootScene.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include <core/Engine.h>
#include <graphics/Color.h>
#include <graphics/Font.h>
#include <graphics/FontManager.h>
#include <audio/AudioMusicTypes.h>
#include <audio/AudioTypes.h>
#include <input/InputManager.h>
#include <physics/TileAttributes.h>

#include "GameConstants.h"
#include "assets/SpriteBank.h"
#include "assets/level_data.h"
#include "generated/audio/smb_overworld.h"
#include "generated/audio/smb_underground.h"
#include "generated/audio/smb_clear.h"
#include "generated/audio/smb_death.h"
#include "generated/audio/smb_gameover.h"
#include "generated/audio/smb_sfx.h"
#include "generated/tilemaps/superpixelroot_level_1_1.h"

namespace pr32 = pixelroot32;

// Provided by the platform file (platforms/*.h). Never create a second Engine.
extern pr32::core::Engine engine;

namespace superpixelroot {

namespace {

using pr32::graphics::Color;
using pr32::graphics::Font;
using pr32::graphics::Sprite4bpp;
using pr32::math::Scalar;
using pr32::math::Vector2;

// Palette-relative colours. kSpritePalette orders its entries by sorted RGB,
// so these indices resolve to the style palette (see _ref/tools/STYLE_SPEC.md).
constexpr Color kColBlack = static_cast<Color>(0);     // #000000
constexpr Color kColGray = static_cast<Color>(7);      // #868686 (gray mid)
constexpr Color kColWhite = static_cast<Color>(15);    // #FFFFFF
constexpr Color kColRed = static_cast<Color>(11);      // #CD2F50
constexpr Color kColYellow = static_cast<Color>(14);   // #FBCD1E

// Overworld sky: raw RGB565 fill behind the tilemap (blank cells are
// transparent).  Deep sky blue #3568D8, darker than the NES #5C94FC so the
// white clouds keep contrast.  Not part of the 15-colour sprite palette, so it
// is drawn with drawFilledRectangleW instead of a Color index.
constexpr uint16_t kColSkyBlue = 0x335B;               // RGB(53, 104, 216)

inline float sc(Scalar v) {
    return static_cast<float>(v);  // Scalar is float or Fixed16 (explicit operator float)
}

inline int rnd(float v) {
    return static_cast<int>(std::floor(v + 0.5f));
}

constexpr uint16_t kOverworldRoomIndex = 0;
constexpr uint16_t kBonusRoomIndex = 1;

// The overworld and the bonus room share one scene tilemap: the bonus room
// sits below the overworld at its exported Room origin (as painted in the
// reference sheet). The rules layer keeps bonus coordinates local, so drawing
// the map for the bonus room shifts it by this many pixels.
inline int bonusRoomOriginX() {
    return static_cast<int>(
               level_1_1::SUPERPIXELROOT_LEVEL_1_1_ROOM_LAYER.rooms[kBonusRoomIndex].originCol) *
           static_cast<int>(level_1_1::TILE_SIZE);
}

inline int bonusRoomOriginY() {
    return static_cast<int>(
               level_1_1::SUPERPIXELROOT_LEVEL_1_1_ROOM_LAYER.rooms[kBonusRoomIndex].originRow) *
           static_cast<int>(level_1_1::TILE_SIZE);
}

// Jump animation frame (0 takeoff, 1 rise, 2 apex/slow, 3 fall) from vy (px/tick).
inline uint8_t jumpFrameFor(float vy) {
    if (vy < -2.4f) return 0u;
    if (vy < -0.8f) return 1u;
    if (vy < 1.2f) return 2u;
    return 3u;
}

}  // namespace

// ---------------------------------------------------------------------------
// Audio delay scheduler (fires delayed SFX sequence steps)
// ---------------------------------------------------------------------------

void SuperPixelrootScene::SfxScheduler::schedule(float delaySec, const pr32::audio::AudioEvent& event) {
    if (count_ >= kCapacity) return;
    int32_t ms = static_cast<int32_t>(delaySec * 1000.0f);
    if (ms < 1) ms = 1;
    slots_[count_].remainingMs = ms;
    slots_[count_].event = event;
    ++count_;
}

void SuperPixelrootScene::SfxScheduler::update(unsigned long deltaMs) {
    if (count_ == 0 || engine_ == nullptr) return;
    int32_t step = static_cast<int32_t>(deltaMs);
    if (step <= 0) return;
    if (step > 100) step = 100;
    uint8_t i = 0;
    while (i < count_) {
        slots_[i].remainingMs -= step;
        if (slots_[i].remainingMs > 0) {
            ++i;
            continue;
        }
        engine_->playEvent(slots_[i].event);
        --count_;
        slots_[i] = slots_[count_];
    }
}

// ---------------------------------------------------------------------------
// Scene lifecycle
// ---------------------------------------------------------------------------

SuperPixelrootScene::SuperPixelrootScene()
    : playerActor(pr32::math::toScalar(0.0f), pr32::math::toScalar(0.0f),
                  rules::kPlayerWidth, rules::kPlayerSmallHeight) {
    tileBodyCount = 0;
    for (auto& b : blockBodies) b = nullptr;
}

void SuperPixelrootScene::init() {
    Scene::init();  // ALWAYS first: base reset + physics scheduler init

    // Delete any bodies from a previous init (the base reset already cleared
    // the scene and collision system).
    cleanupStaticBodies();

    fixedStep.reset();
    animCounter = 0;

    pr32::graphics::enableDualPaletteMode(true);
    pr32::graphics::setSpriteCustomPaletteSlot(0, generated::kSpritePalette);
    pr32::graphics::setSpriteCustomPaletteSlot(1, generated::kSpritePaletteFire);
    level_1_1::init();
    // The exported Room layer is the single source of truth for both areas:
    // room 0 is the overworld, room 1 the bonus room inside the same tilemap.
    if (pr32::gameplay::buildRoomGraph(level_1_1::SUPERPIXELROOT_LEVEL_1_1_ROOM_LAYER,
                                       roomGraph) > 0) {
        setRoomGraph(&roomGraph);
    }

    // Sound profile is configuration; apply it before the first music play.
    {
        auto& audio = engine.getAudioEngine();
        pr32::audio::AudioCommand cmd{};
        cmd.type = pr32::audio::AudioCommandType::SET_SOUND_PROFILE;
        cmd.soundProfile = static_cast<uint8_t>(
            pr32::generated::music_SMB_Overworld::kSoundProfile);
        audio.submitCommand(cmd);
    }
    sfxScheduler.bind(&engine.getAudioEngine());
    sfxScheduler.clear();

    // Player KinematicActor, driven by rules velocities through the engine
    // physics module.
    playerActor.width = rules::kPlayerWidth;
    playerActor.height = rules::kPlayerSmallHeight;
    playerActor.setCollisionLayer(kLayerPlayer);
    playerActor.setCollisionMask(kLayerTiles);
    addEntity(&playerActor);

    world.newGame();
    builtRevision = 0xFF;
    rebuildForLevel();
    syncActorFromRules();
}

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
}

void SuperPixelrootScene::buildTileBodies(const pr32::physics::TileBehaviorLayer& layer,
                                          const pr32::gameplay::RoomData& room,
                                          bool excludeBlocks) {
    const int layerW = static_cast<int>(layer.width);
    const int layerH = static_cast<int>(layer.height);
    const int colStart = static_cast<int>(room.originCol);
    const int rowStart = static_cast<int>(room.originRow);
    const int w = static_cast<int>(room.cols);
    const int h = static_cast<int>(room.rows);
    if (layer.data == nullptr || w <= 0 || h <= 0) return;
    if (colStart < 0 || rowStart < 0 || colStart + w > layerW || rowStart + h > layerH) return;

    // Each room builds bodies in its own local coordinates: the scene draws
    // and simulates the bonus room with the rules layer's local coordinates.
    if (excludeBlocks) {
        const int count = w * h;
        if (count > static_cast<int>(sizeof(filterLayer))) return;
        for (int y = 0; y < h; ++y) {
            std::memcpy(&filterLayer[y * w],
                        &layer.data[(rowStart + y) * layerW + colStart],
                        static_cast<size_t>(w));
        }
        for (int i = 0; i < world.blockCount; ++i) {
            const int tx = world.blocks[i].tx - colStart;
            const int ty = world.blocks[i].ty - rowStart;
            if (tx >= 0 && tx < w && ty >= 0 && ty < h) {
                filterLayer[ty * w + tx] = 0;
            }
        }
    }

    // Greedy horizontal run merging keeps the static body count small while
    // every solid cell still gets the exported SOLID behaviour.
    for (int y = 0; y < h; ++y) {
        const uint8_t* row = excludeBlocks
            ? &filterLayer[y * w]
            : &layer.data[(rowStart + y) * layerW + colStart];
        int x = 0;
        while (x < w) {
            if (row[x] == 0) {
                ++x;
                continue;
            }
            const int start = x;
            while (x < w && row[x] != 0) ++x;
            if (tileBodyCount >= kMaxTileBodies) return;
            auto* body = new pr32::physics::StaticActor(
                pr32::math::toScalar(static_cast<float>(start * 16)),
                pr32::math::toScalar(static_cast<float>(y * 16)),
                (x - start) * 16, 16);
            body->setCollisionLayer(kLayerTiles);
            body->setCollisionMask(0);  // passive: the player's mask queries it
            addEntity(body);
            tileBodies[tileBodyCount++] = body;
        }
    }
}

void SuperPixelrootScene::buildBlockBodies() {
    for (auto& b : blockBodies) b = nullptr;
    if (world.level != rules::LevelId::Overworld) return;

    for (int i = 0; i < world.blockCount && i < rules::World::kMaxBlocks; ++i) {
        const rules::Block& b = world.blocks[i];
        if (b.state == rules::BlockState::Broken) continue;
        auto* body = new pr32::physics::StaticActor(
            pr32::math::toScalar(static_cast<float>(b.tx) * 16.0f),
            pr32::math::toScalar(static_cast<float>(b.ty) * 16.0f), 16, 16);
        body->setCollisionLayer(kLayerTiles);
        body->setCollisionMask(0);
        addEntity(body);
        blockBodies[i] = body;
    }
}

void SuperPixelrootScene::syncBlockBodies() {
    if (world.level != rules::LevelId::Overworld) return;
    for (int i = 0; i < world.blockCount && i < rules::World::kMaxBlocks; ++i) {
        if (blockBodies[i] != nullptr && world.blocks[i].state == rules::BlockState::Broken) {
            removeEntity(blockBodies[i]);
            delete blockBodies[i];
            blockBodies[i] = nullptr;
        }
    }
}

void SuperPixelrootScene::rebuildForLevel() {
    builtRevision = world.levelRevision;
    cleanupStaticBodies();
    const bool bonus = world.level == rules::LevelId::Bonus;
    const auto& roomLayer = level_1_1::SUPERPIXELROOT_LEVEL_1_1_ROOM_LAYER;
    const auto& layer = level_1_1::behavior_layers[0];
    if (!bonus) {
        buildTileBodies(layer, roomLayer.rooms[kOverworldRoomIndex], true);
    } else {
        buildTileBodies(layer, roomLayer.rooms[kBonusRoomIndex], false);
    }
    if (roomGraph.roomCount() > 0) {
        roomGraph.enterRoom(bonus ? kBonusRoomIndex : kOverworldRoomIndex, nullptr);
    }
    buildBlockBodies();
}

void SuperPixelrootScene::syncActorFromRules() {
    const int h = world.player.height;
    if (playerActor.width != world.player.width || playerActor.height != h) {
        playerActor.width = world.player.width;
        playerActor.height = h;
    }
    const float ax = sc(playerActor.position.x);
    const float ay = sc(playerActor.position.y);
    if (std::fabs(ax - world.player.x) > 0.001f ||
        std::fabs(ay - world.player.y) > 0.001f) {
        playerActor.setPosition(Vector2(pr32::math::toScalar(world.player.x),
                                        pr32::math::toScalar(world.player.y)));
    }
}

// ---------------------------------------------------------------------------
// Update: fixed 60 Hz rules tick + engine physics movement
// ---------------------------------------------------------------------------

void SuperPixelrootScene::update(unsigned long deltaTime) {
    sfxScheduler.update(deltaTime);
    const int ticks = fixedStep.advance(static_cast<uint32_t>(deltaTime));
    for (int i = 0; i < ticks; ++i) {
        runOneTick();
    }
}

void SuperPixelrootScene::runOneTick() {
    rules::InputState in;
    auto& im = engine.getInputManager();
    in.left = im.isButtonDown(BTN_LEFT);
    in.right = im.isButtonDown(BTN_RIGHT);
    in.up = im.isButtonDown(BTN_UP);
    in.down = im.isButtonDown(BTN_DOWN);
    in.jump = im.isButtonDown(BTN_A);
    in.run = im.isButtonDown(BTN_B);
    in.start = im.isButtonDown(BTN_START);
    in.select = im.isButtonDown(BTN_SELECT);

    world.beginTick(in);

    if (world.isEngineDriven()) {
        syncActorFromRules();

        // Engine quirk workaround: Rect::intersects() is inclusive, so an actor
        // whose bottom edge sits exactly on the floor top counts as colliding
        // at every probe along a horizontal move and moveAndSlide() refuses to
        // slide.  Spawn, growth and the snap step can all land on that exact
        // boundary; keep a tiny gap while grounded so horizontal motion works.
        if (world.player.onGround && world.player.vy >= 0.0f) {
            playerActor.setPosition(Vector2(
                playerActor.position.x,
                playerActor.position.y - pr32::math::toScalar(0.05f)));
        }

        constexpr float kDt = 1.0f / 60.0f;
        const Vector2 vel(pr32::math::toScalar(world.player.vx * rules::kTicksPerSecond),
                          pr32::math::toScalar(world.player.vy * rules::kTicksPerSecond));
        const Vector2 snap = (world.player.vy < 0.0f)
            ? Vector2()
            : Vector2(pr32::math::toScalar(0.0f), pr32::physics::KinematicActor::MIN_SNAP);
        playerActor.moveAndSlide(
            vel, pr32::math::toScalar(kDt),
            Vector2(pr32::math::toScalar(0.0f), pr32::math::toScalar(-1.0f)),
            pr32::physics::SnapPolicy::Step, snap);

        world.afterPlayerMove(sc(playerActor.position.x), sc(playerActor.position.y),
                              playerActor.is_on_floor(), playerActor.is_on_ceiling(),
                              playerActor.is_on_wall());
    }

    world.endTick();
    ++animCounter;

    if (world.levelRevision != builtRevision) {
        rebuildForLevel();
    }
    syncBlockBodies();
    syncActorFromRules();

    for (uint8_t i = 0; i < world.sfxCount; ++i) {
        playSfx(world.sfxEvents[i]);
    }
    applyMusicCue(world.consumeMusicCue());
}

// ---------------------------------------------------------------------------
// Audio mapping
// ---------------------------------------------------------------------------

void SuperPixelrootScene::playSfx(rules::Sfx sfx) {
    const auto id = static_cast<generated_sfx::SfxId>(static_cast<uint8_t>(sfx));
    pr32::audio::playSfxBank<generated_sfx::SfxBank>(engine.getAudioEngine(), id, sfxScheduler);
}

void SuperPixelrootScene::applyMusicCue(rules::MusicCue cue) {
    if (cue == rules::MusicCue::None) return;
    auto& mp = engine.getMusicPlayer();
    switch (cue) {
        case rules::MusicCue::None:
            break;
        case rules::MusicCue::Stop:
            mp.stop();
            break;
        case rules::MusicCue::Overworld:
            mp.stop();
            mp.setBPM(pr32::generated::music_SMB_Overworld::kBpm);
            mp.play(pr32::generated::music_SMB_Overworld::kTrack);
            break;
        case rules::MusicCue::Underground:
            mp.stop();
            mp.setBPM(pr32::generated::music_SMB_Underground::kBpm);
            mp.play(pr32::generated::music_SMB_Underground::kTrack);
            break;
        case rules::MusicCue::Clear:
            mp.stop();
            mp.setBPM(pr32::generated::music_SMB_Clear::kBpm);
            mp.play(pr32::generated::music_SMB_Clear::kTrack);
            break;
        case rules::MusicCue::Death:
            mp.stop();
            mp.setBPM(pr32::generated::music_SMB_Death::kBpm);
            mp.play(pr32::generated::music_SMB_Death::kTrack);
            break;
        case rules::MusicCue::GameOver:
            mp.stop();
            mp.setBPM(pr32::generated::music_SMB_GameOver::kBpm);
            mp.play(pr32::generated::music_SMB_GameOver::kTrack);
            break;
    }
}

// ---------------------------------------------------------------------------
// Draw
// ---------------------------------------------------------------------------

void SuperPixelrootScene::draw(pr32::graphics::Renderer& renderer) {
    const int camX = rnd(world.cameraX);

    renderer.setDisplayOffset(0, 0);
    if (world.level == rules::LevelId::Overworld) {
        renderer.drawFilledRectangleW(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, kColSkyBlue);
    } else {
        renderer.drawFilledRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, kColBlack);
    }
    renderer.setDisplayOffset(-camX, 0);

    if (world.level == rules::LevelId::Overworld) {
        renderer.drawTileMap(level_1_1::background, 0, 0, pr32::graphics::LayerType::Static);
    } else {
        // Bonus room shares the scene tilemap at its Room origin; the rules
        // layer keeps local bonus coordinates, so the map shifts by the origin.
        renderer.drawTileMap(level_1_1::background, -bonusRoomOriginX(), -bonusRoomOriginY(),
                             pr32::graphics::LayerType::Static);
    }
    drawBlocksOverlay(renderer);
    drawEnemies(renderer);
    drawItems(renderer);
    drawPopups(renderer);
    drawPlayer(renderer);

    renderer.setDisplayOffset(0, 0);
    drawHud(renderer);
    drawOverlayMessages(renderer);
}

void SuperPixelrootScene::drawBlocksOverlay(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    if (world.level == rules::LevelId::Bonus) {
        for (int i = 0; i < world.bonusCoinCount; ++i) {
            const rules::Coin& c = world.bonusCoins[i];
            if (c.collected) {
                renderer.drawFilledRectangle(c.tx * 16, c.ty * 16, 16, 16, kColBlack);
            }
        }
        return;
    }

    // Broken bricks and the picked-up hidden block area are erased to sky.
    for (int i = 0; i < world.blockCount; ++i) {
        const rules::Block& b = world.blocks[i];
        if (b.state == rules::BlockState::Broken) {
            renderer.drawFilledRectangleW(b.tx * 16, b.ty * 16, 16, 16, kColSkyBlue);
        }
    }
    // Used blocks (question blocks after being hit, hidden block revealed).
    for (int i = 0; i < world.blockCount; ++i) {
        const rules::Block& b = world.blocks[i];
        if (b.state == rules::BlockState::Used) {
            renderer.drawSprite(kExtraTiles[kTileUsedBlock], b.tx * 16, b.ty * 16, 0, false);
        }
    }
}

void SuperPixelrootScene::drawEnemies(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    for (int i = 0; i < world.enemyCount; ++i) {
        const rules::Enemy& e = world.enemies[i];
        if (e.state == rules::EnemyState::Inactive ||
            e.state == rules::EnemyState::Dead) {
            continue;
        }
        const bool flip = e.dir > 0;  // art faces left
        if (e.type == rules::EnemyType::Goomba) {
            const Sprite4bpp* spr = (e.state == rules::EnemyState::Squashed)
                ? &kEnemies[kGoombaFlat]
                : &kEnemies[kGoombaWalk0 + (e.animTicks / 8) % kGoombaWalkFrames];
            renderer.drawSprite(*spr, rnd(e.x - 1.0f), rnd(e.y + static_cast<float>(e.h) - 16.0f),
                                0, flip);
        } else {
            if (e.state == rules::EnemyState::Walk) {
                // Koopa art is 16x24 (NES size) bottom-aligned in its 16x32
                // cell, so the 24 px hitbox lines up with the feet and cap.
                const Sprite4bpp* spr =
                    &kEnemies[kKoopaWalk0 + (e.animTicks / 8) % kKoopaWalkFrames];
                renderer.drawSprite(*spr, rnd(e.x - 1.0f),
                                    rnd(e.y + static_cast<float>(e.h) - 32.0f), 0, flip);
            } else {
                const uint8_t frame = (e.state == rules::EnemyState::ShellMoving)
                    ? static_cast<uint8_t>((e.animTicks / 2) % kShellSpinFrames)
                    : 0;
                const Sprite4bpp* spr = &kEnemies[kShellSpin0 + frame];
                renderer.drawSprite(*spr, rnd(e.x - 1.0f),
                                    rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
            }
        }
    }
}

void SuperPixelrootScene::drawItems(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    for (const rules::Item& it : world.items) {
        if (!it.active) continue;
        const Sprite4bpp* spr = nullptr;
        switch (it.type) {
            case rules::ItemType::Mushroom:
                spr = &kItems[kItemMushroom];
                break;
            case rules::ItemType::OneUp:
                spr = &kItems[kItemOneUp];
                break;
            case rules::ItemType::FireFlower:
                spr = &kItems[kItemFireFlower0 + ((animCounter / 8) % 2)];
                break;
        }
        if (spr != nullptr) {
            renderer.drawSprite(*spr, rnd(it.x - 2.0f),
                                rnd(it.y + static_cast<float>(it.h) - 16.0f), 0, false);
        }
    }
    for (const rules::Fireball& f : world.fireballs) {
        if (!f.active) continue;
        const Sprite4bpp* spr = &kItems[kItemFireball0 + ((f.anim / 4) % 4)];
        renderer.drawSprite(*spr, rnd(f.x - 4.0f), rnd(f.y - 4.0f), 0, false);
    }
    for (const rules::Debris& d : world.debris) {
        if (!d.active) continue;
        renderer.drawSprite(kItems[kItemBrickPiece], rnd(d.x - 8.0f), rnd(d.y - 8.0f), 0, false);
    }
}

void SuperPixelrootScene::drawPopups(pr32::graphics::Renderer& renderer) {
    char buf[12];
    for (const rules::Popup& p : world.popups) {
        if (!p.active) continue;
        if (p.oneUp) {
            std::snprintf(buf, sizeof(buf), "1UP");
        } else {
            std::snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(p.value));
        }
        renderer.drawText(buf, rnd(p.x) - 8, rnd(p.y), kColWhite, 1,
                          &generated::kFont);
    }
}

void SuperPixelrootScene::drawPlayer(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    const rules::PlayerState& p = world.player;
    if (!p.visible) return;
    if (p.invulnerable && ((p.invulnTimer / 4) % 2 == 0)) return;

    bool useBig = p.big;
    if (world.phase == rules::Phase::Growing) {
        useBig = ((p.animTicks / 4) % 2) == 0;
    } else if (world.phase == rules::Phase::Shrinking) {
        useBig = ((p.animTicks / 4) % 2) != 0;
    }

    const uint8_t slot = p.fire ? 1 : 0;
    const Sprite4bpp* spr = nullptr;

    if (world.phase == rules::Phase::Dying) {
        useBig = false;
        spr = &kMarioSmall[kSmallDead];
    } else if (world.phase == rules::Phase::FlagSlide) {
        const bool f1 = ((p.animTicks / 4) % 2) != 0;
        if (useBig) {
            spr = &kMarioBig[f1 ? kBigClimb1 : kBigClimb0];
        } else {
            spr = &kMarioSmall[f1 ? kSmallClimb1 : kSmallClimb0];
        }
    } else if (world.phase == rules::Phase::FlagWalk) {
        // Walk to the castle door along the ground.
        if (useBig) {
            spr = &kMarioBig[kBigWalk0 + (p.animTicks / 6) % kWalkFrames];
        } else {
            spr = &kMarioSmall[kSmallWalk0 + (p.animTicks / 6) % kWalkFrames];
        }
    } else if (useBig) {
        if (p.crouching) {
            spr = &kMarioBig[kBigCrouch];
        } else if (world.phase == rules::Phase::Playing && !p.onGround) {
            spr = &kMarioBig[kBigJump0 + jumpFrameFor(p.vy)];
        } else if (world.phase == rules::Phase::Playing && p.skidding) {
            spr = &kMarioBig[kBigSkid];
        } else if (world.phase == rules::Phase::Playing && std::fabs(p.vx) > 0.1f) {
            const float speed = std::fabs(p.vx);
            if (speed > 1.6f) {
                spr = &kMarioBig[kBigRun0 + (p.animTicks / 3) % kRunFrames];
            } else {
                spr = &kMarioBig[kBigWalk0 + (p.animTicks / 6) % kWalkFrames];
            }
        } else {
            spr = &kMarioBig[((p.animTicks / 32) % 2) ? kBigIdle1 : kBigIdle0];
        }
    } else {
        if (world.phase == rules::Phase::Playing && !p.onGround) {
            spr = &kMarioSmall[kSmallJump0 + jumpFrameFor(p.vy)];
        } else if (world.phase == rules::Phase::Playing && p.skidding) {
            spr = &kMarioSmall[kSmallSkid];
        } else if (world.phase == rules::Phase::Playing && std::fabs(p.vx) > 0.1f) {
            const float speed = std::fabs(p.vx);
            if (speed > 1.6f) {
                spr = &kMarioSmall[kSmallRun0 + (p.animTicks / 3) % kRunFrames];
            } else {
                spr = &kMarioSmall[kSmallWalk0 + (p.animTicks / 6) % kWalkFrames];
            }
        } else {
            spr = &kMarioSmall[((p.animTicks / 32) % 2) ? kSmallIdle1 : kSmallIdle0];
        }
    }

    if (spr == nullptr) return;
    // NES cell sizes: small hero 16x16, big hero 16x32 (row 0 = cap).
    const int spriteH = useBig ? 32 : 16;
    const float px = p.x - 2.0f;
    const float py = p.y + static_cast<float>(p.height) - static_cast<float>(spriteH);
    renderer.drawSprite(*spr, rnd(px), rnd(py), slot, !p.facingRight);
}

void SuperPixelrootScene::drawHud(pr32::graphics::Renderer& renderer) {
    char buf[24];
    const Font* font = &generated::kFont;

    renderer.drawText("MARIO", 24, 12, kColWhite, 1, font);
    std::snprintf(buf, sizeof(buf), "%06u", static_cast<unsigned>(world.score));
    renderer.drawText(buf, 24, 22, kColWhite, 1, font);

    renderer.drawFilledRectangle(96, 24, 6, 6, kColYellow);
    std::snprintf(buf, sizeof(buf), "x%02u", static_cast<unsigned>(world.coinsCollected));
    renderer.drawText(buf, 104, 22, kColWhite, 1, font);

    renderer.drawText("WORLD", 144, 12, kColWhite, 1, font);
    renderer.drawText("1-1", 152, 22, kColWhite, 1, font);

    renderer.drawText("TIME", 208, 12, kColWhite, 1, font);
    std::snprintf(buf, sizeof(buf), "%03u", static_cast<unsigned>(world.timeLeft));
    renderer.drawText(buf, 216, 22, kColWhite, 1, font);

    // Lives are shown at the bottom-left while playing.
    std::snprintf(buf, sizeof(buf), "LIVES x%u", static_cast<unsigned>(world.lives));
    renderer.drawText(buf, 8, 228, kColGray, 1, font);
}

void SuperPixelrootScene::drawOverlayMessages(pr32::graphics::Renderer& renderer) {
    const Font* font = &generated::kFont;
    if (world.phase == rules::Phase::LevelComplete) {
        renderer.drawTextCentered("COURSE CLEAR!", 100, kColYellow, 1, font);
        renderer.drawTextCentered("PRESS START", 116, kColWhite, 1, font);
    } else if (world.phase == rules::Phase::GameOver) {
        renderer.drawTextCentered("GAME OVER", 100, kColRed, 1, font);
        renderer.drawTextCentered("PRESS START", 116, kColWhite, 1, font);
    }
}

}  // namespace superpixelroot
