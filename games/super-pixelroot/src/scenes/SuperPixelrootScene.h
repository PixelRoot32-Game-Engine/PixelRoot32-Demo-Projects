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
 * @brief Engine-facing World 1-1 scene.
 *
 * All SMB decisions live in `rules::World` (engine-free, host-tested). This
 * scene turns frame time into fixed 60 Hz ticks, drives the engine physics
 * module for the player (`KinematicActor::moveAndSlide` against `StaticActor`
 * bodies built from the exported tilemap behavior layer + interactive block
 * bodies), renders the ToolSuite tilemaps/sprites and the HUD, and plays the
 * ToolSuite music/SFX through the engine audio API.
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

    /// Tool hook: reset into the bonus room and rebuild its bodies now.
    void debugStartInBonusRoom();

    /// Tool counters (bench): entities in the scene and merged tile bodies.
    int entityCountForTools() const { return entityCount; }
    int tileBodyCountForTools() const { return tileBodyCount; }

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
    static constexpr int kLayerPlayer = 1;    // bit 0
    static constexpr int kLayerTiles = 16;    // bit 4 (TileCollisionBuilder convention)

    rules::FixedStep fixedStep;
    rules::World world;

    pixelroot32::physics::KinematicActor playerActor;
    pixelroot32::physics::StaticActor* tileBodies[kMaxTileBodies];
    int tileBodyCount = 0;
    pixelroot32::physics::StaticActor* blockBodies[rules::World::kMaxBlocks];
    uint8_t builtRevision = 0xFF;
    // One bit per scene cell: 1 = non-blank tile. Handed to the tilemap's
    // runtimeMask so the renderer skips the transparent cells (the exported
    // map is mostly sky; each skipped cell saves a full 16x16 pixel loop).
    uint8_t tileVisibleMask[(211 * 30 + 7) / 8];
    uint32_t animCounter = 0;
    // Rooms exported by the Tilemap Editor (0 = overworld, 1 = bonus room).
    pixelroot32::gameplay::RoomGraph<4> roomGraph;
    const rules::InputState* inputOverride_ = nullptr;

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
    void syncActorFromRules();
    void cleanupStaticBodies();
    void rebuildForLevel();
    void buildTileBodies(const pixelroot32::physics::TileBehaviorLayer& layer,
                         const pixelroot32::gameplay::RoomData& room,
                         bool excludeBreakableBricks);
    bool isBreakableBrickAt(int tx, int ty) const;
    void buildBlockBodies();
    void syncBlockBodies();
    void applyMusicCue(rules::MusicCue cue);
    void applySfx(rules::Sfx sfx);
    void playSfx(rules::Sfx sfx);

    void drawWorld(pr32::graphics::Renderer& renderer, int cameraX);
    void drawBlocksOverlay(pr32::graphics::Renderer& renderer);
    void drawEnemies(pr32::graphics::Renderer& renderer);
    void drawItems(pr32::graphics::Renderer& renderer);
    void drawPlayer(pr32::graphics::Renderer& renderer);
    void drawPopups(pr32::graphics::Renderer& renderer);
    void drawHud(pr32::graphics::Renderer& renderer);
    void drawOverlayMessages(pr32::graphics::Renderer& renderer);
};

}  // namespace superpixelroot
