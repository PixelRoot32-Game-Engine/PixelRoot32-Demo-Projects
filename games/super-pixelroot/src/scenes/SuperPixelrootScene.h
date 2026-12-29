#pragma once

#include <core/Scene.h>
#include <gameplay/RoomLayout.h>
#include <graphics/Renderer.h>
#include <physics/KinematicActor.h>
#include <physics/StaticActor.h>
#include <physics/TileAttributes.h>
#include <audio/AudioEngine.h>
#include <audio/SfxBankPlayback.h>

#include "rules/FixedStep.h"
#include "rules/World.h"

namespace superpixelroot {

namespace pr32 = pixelroot32;

/**
 * @class SuperPixelrootScene
 * @brief Engine-facing scene for every level (World 1-1, World 1-2, ...).
 *
 * All SMB decisions live in `rules::World` (engine-free, host-tested). This
 * scene turns frame time into fixed 60 Hz ticks, drives the engine physics
 * module for the player (`KinematicActor::moveAndSlide` against `StaticActor`
 * bodies built from the exported tilemap behavior layer + interactive block
 * bodies) and for the moving platforms (`KinematicActor` one-way floors whose
 * velocity is fed from the rules layer), renders the ToolSuite tilemaps/sprites
 * and the HUD, and plays the ToolSuite music/SFX through the engine audio API.
 *
 * Per-level visuals (tilemap, room layer, behavior layer, palette init) are
 * selected by `world.level`; each level's rooms are exported by the Tilemap
 * Editor in the same order as the rules layer's rooms.
 */
class SuperPixelrootScene : public pixelroot32::core::Scene {
public:
    SuperPixelrootScene();

    void init() override;
    void update(unsigned long deltaTime) override;
    void draw(pixelroot32::graphics::Renderer& renderer) override;

    /// Scripted input override for automated tools (bench/autoplay). When set,
    /// `update()` reads this state instead of the engine input manager.
    void setInputOverride(const rules::InputState* input) { inputOverride_ = input; }

    /// Read-only rules state for automated tools (bench/autoplay).
    const rules::World& worldState() const { return world; }

    /// Tool hooks: reset into a level/room and rebuild bodies now.
    void debugStartInBonusRoom();
    void debugStartInLevel(rules::LevelId id);
    void debugStartInRoom(rules::LevelId id, uint8_t roomIndex);
    /// Tool hook: teleport the player to room-local pixels (x, feet y).
    void debugTeleportPlayer(float x, float feetY);
    /// Tool hook: force the big/small form (feet stay planted).
    void debugSetPlayerBig(bool big);
    /// Tool hook: set the remaining level timer (fireworks captures).
    void debugSetTimeLeft(uint16_t t) { world.timeLeft = t; }
    /// Tool hook: remove every enemy of the current room (deterministic tests).
    void debugClearEnemies() { world.enemyCount = 0; }
    /// Tool hook: place a jumping board (trampoline) at tile column tx, top
    /// row ty of the current room and build its 16x32 body.
    void debugAddTrampoline(int tx, int ty);
    /// Tool hooks: place castle hazards of the current room (bench captures).
    void debugAddLava(int tx, int ty, int wTiles, int hTiles);
    void debugAddFireBar(int tx, int ty, int length, int speed, int dir);
    void debugAddPodoboo(int tx, int ty);
    void debugSpawnFlame(float x, float y, int targetY);
    /// Tool hooks: force swim mode in the current room, add a water current
    /// (whirlpool extent) or a coral reef (width/height in tiles).
    void debugSetUnderwater(bool on);
    /// Tool hook: set the Hard Mode flag before a level/room is loaded
    /// (Goombas become Buzzy Beetles, faster walkers, narrow lifts).
    void debugSetHardMode(bool on) { world.debugSetHardMode(on); }
    void debugAddCurrent(int tx, int widthTiles);
    void debugAddCoral(int tx, int ty, int wTiles, int hTiles);
    /// Tool hook: turn tile (tx, ty) into an active vine block (adds one when
    /// the cell is empty) and rebuild bodies; drawn flat by the scene.
    void debugAddVineBlock(int tx, int ty);
    /// Tool hook: place a Turtle Cannon whose top (barrel) row is ty with a
    /// stack `heightTiles` tall and build its solid body.
    void debugAddCannon(int tx, int ty, int heightTiles);
    /// Tool hook: place an enemy entry at (tx, feet row ty) in the current
    /// room (e.g. a leaping Cheep-cheep column or a swimming foe).
    void debugAddEnemy(rules::EnemyType type, int tx, int ty);
    /// Tool hook: arm a boss-room encounter (world picks fake/real Bowser,
    /// flames and hammers) and build the bridge bodies.
    void debugAddBossRoom(int worldNumber, int bossTx, int bossFeetTy,
                          int axeTx, int axeTy, int bridgeTx, int bridgeTy,
                          int bridgeWidth);
    void debugGrabAxe();
    /// Selects the level started by the next `init()` (native `--level 2`).
    void setStartLevel(rules::LevelId id) { startLevelOverride_ = id; }

    /// Debug invincibility (native `--debug`): enemy/hazard damage is ignored.
    void setDebugInvincible(bool on) { world.debugSetInvincible(on); }

    /// Debug lives override (native `--lives`): every reset starts with N.
    void setDebugLives(uint8_t n) { world.debugSetLives(n); }

    /// Native level-viewer mode: freeze gameplay so the world can be panned
    /// and inspected (Left/Right pan, B fast, Up/Down room, Start next level).
    void setViewerMode(bool on) { viewerMode_ = on; }
    bool viewerMode() const { return viewerMode_; }

    /// Tool counters (bench): entities in the scene and merged tile bodies.
    int entityCountForTools() const { return entityCount; }
    int tileBodyCountForTools() const { return tileBodyCount; }
    int platformActorCountForTools() const { return platformActorCount; }

#ifdef SUPER_PIXELROOT_PROFILE
    /// Per-frame section timings for the bench tool (microseconds).
    struct FrameProfile {
        uint32_t tickUs = 0;
        uint32_t physicsUs = 0;
        uint32_t drawUs = 0;
        uint32_t skyUs = 0;
        uint32_t tilemapUs = 0;
        uint32_t blocksUs = 0;
        uint32_t enemiesUs = 0;
        uint32_t itemsUs = 0;
        uint32_t popupsUs = 0;
        uint32_t playerUs = 0;
        uint32_t hudUs = 0;
        int ticks = 0;
    };
    FrameProfile profile;
    void resetProfile() { profile = FrameProfile{}; }
#endif

private:
    static constexpr int kMaxTileBodies = 128;
    static constexpr int kMaxBridgeTiles = 32;
    static constexpr int kMaxCoralBodies = rules::World::kMaxCorals;
    static constexpr int kMaxMaskBytes = (389 * 30 + 7) / 8;   // largest scene (World 8-1)
    static constexpr int kMaxBrokenBytes = (389 * 15 + 7) / 8; // largest room grid (World 8-1)
    static constexpr int kLayerPlayer = 1;    // bit 0
    static constexpr int kLayerTiles = 16;    // bit 4 (TileCollisionBuilder convention)

    void updateViewer();
    void viewerLoad(rules::LevelId id, uint8_t roomIndex);

    rules::FixedStep fixedStep;
    rules::World world;

    pixelroot32::physics::KinematicActor playerActor;
    pixelroot32::physics::StaticActor* tileBodies[kMaxTileBodies];
    int tileBodyCount = 0;
    pixelroot32::physics::StaticActor* blockBodies[rules::World::kMaxBlocks];
    pixelroot32::physics::StaticActor* trampolineBodies[rules::World::kMaxTrampolines]{};
    pixelroot32::physics::StaticActor* bridgeBodies[kMaxBridgeTiles]{};
    pixelroot32::physics::StaticActor* coralBodies[kMaxCoralBodies]{};
    pixelroot32::physics::StaticActor* cannonBodies[rules::World::kMaxCannons]{};
    pixelroot32::physics::KinematicActor* platformActors[rules::World::kMaxPlatforms];
    int platformActorCount = 0;
    uint8_t builtRevision = 0xFF;
    uint8_t builtBlockRevision = 0xFF;
    uint8_t builtLevel = 0xFF;
    // One bit per scene cell: 1 = non-blank tile. Handed to the active
    // tilemap's runtimeMask so the renderer skips transparent cells.
    uint8_t tileVisibleMask[kMaxMaskBytes];
    // One bit per room cell: 1 = broken brick (excluded from merged bodies).
    uint8_t brokenMask[kMaxBrokenBytes];
    uint32_t animCounter = 0;
    // Rooms exported by the Tilemap Editor (same order as rules rooms).
    pixelroot32::gameplay::RoomGraph<5> roomGraph;
    const rules::InputState* inputOverride_ = nullptr;
    rules::LevelId startLevelOverride_ = rules::LevelId::Count;
    bool viewerMode_ = false;
    rules::InputState viewerPrev_{};
    rules::MusicCue currentMusicCue_ = rules::MusicCue::None;
    float appliedTempoFactor_ = 1.0f;
    bool musicPaused_ = false;

    class SfxScheduler final : public pixelroot32::audio::SfxDelayScheduler {
    public:
        void bind(pixelroot32::audio::AudioEngine* engine) { engine_ = engine; }
        void clear() { count_ = 0; }
        void update(unsigned long deltaMs);
        void schedule(float delaySec, const pixelroot32::audio::AudioEvent& event) override;

    private:
        static constexpr uint8_t kCapacity = 24;
        struct Slot {
            int32_t remainingMs = 0;
            pixelroot32::audio::AudioEvent event{};
        };
        Slot slots_[kCapacity];
        uint8_t count_ = 0;
        pixelroot32::audio::AudioEngine* engine_ = nullptr;
    };
    SfxScheduler sfxScheduler;

    void runOneTick();
    /// Read the current input: the scripted override when set, else the engine input manager.
    rules::InputState readInput() const;
    void syncActorFromRules();
    void syncPlatformActors();
    void cleanupStaticBodies();
    void cleanupPlatformActors();
    void rebuildForLevel();
    void rebuildTileBodiesOnly();
    /// Rebuild the static bodies of the current room (tiles, blocks, hazards).
    void buildRoomBodies();
    void rebuildPlatforms();
    void buildTileBodies(const pixelroot32::physics::TileBehaviorLayer& layer,
                         const pixelroot32::gameplay::RoomData& room);
    void buildBlockBodies();
    void buildTrampolineBodies();
    void buildBridgeBodies();
    void buildCoralBodies();
    void buildCannonBodies();
    void buildProceduralRoomBodies();
    void applyMusicCue(rules::MusicCue cue);
    void syncMusicPause();
    void syncHurryTempo();
    void playSfx(rules::Sfx sfx);

    void drawPlatforms(pr32::graphics::Renderer& renderer);
    void drawLevelTexts(pr32::graphics::Renderer& renderer);
    void drawCastleMessage(pr32::graphics::Renderer& renderer);
    void drawBlocksOverlay(pr32::graphics::Renderer& renderer);
    void drawTrampolines(pr32::graphics::Renderer& renderer);
    void drawLava(pr32::graphics::Renderer& renderer);
    void drawFireBars(pr32::graphics::Renderer& renderer);
    void drawPodoboos(pr32::graphics::Renderer& renderer);
    void drawFlames(pr32::graphics::Renderer& renderer);
    void drawBridge(pr32::graphics::Renderer& renderer);
    void drawCoral(pr32::graphics::Renderer& renderer);
    void drawCannons(pr32::graphics::Renderer& renderer);
    void drawVines(pr32::graphics::Renderer& renderer);
    void drawProceduralRoom(pr32::graphics::Renderer& renderer);
    void drawCurrents(pr32::graphics::Renderer& renderer);
    void drawAxe(pr32::graphics::Renderer& renderer);
    void drawBoss(pr32::graphics::Renderer& renderer);
    void drawHammers(pr32::graphics::Renderer& renderer);
    void drawEnemies(pr32::graphics::Renderer& renderer);
    void drawItems(pr32::graphics::Renderer& renderer);
    void drawFireworks(pr32::graphics::Renderer& renderer);
    void drawPlayer(pr32::graphics::Renderer& renderer);
    void drawPopups(pr32::graphics::Renderer& renderer);
    void drawHud(pr32::graphics::Renderer& renderer);
    void drawOverlayMessages(pr32::graphics::Renderer& renderer);
};

}  // namespace superpixelroot
