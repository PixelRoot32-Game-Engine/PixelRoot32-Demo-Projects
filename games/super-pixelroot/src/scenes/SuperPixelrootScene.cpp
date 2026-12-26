#include "scenes/SuperPixelrootScene.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#if defined(PLATFORM_NATIVE)
#include <chrono>
#endif
#if defined(PIXELROOT32_DEBUG_MODE) && !defined(PLATFORM_BENCH)
#include <core/Log.h>
#endif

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
#include "assets/PlayerSprites.h"
#include "assets/level_data.h"
#include "generated/audio/smb_overworld.h"
#include "generated/audio/smb_underground.h"
#include "generated/audio/smb_star.h"
#include "generated/audio/smb_castle.h"
#include "generated/audio/smb_underwater.h"
#include "generated/audio/smb_clear.h"
#include "generated/audio/smb_death.h"
#include "generated/audio/smb_gameover.h"
#include "generated/audio/smb_sfx.h"
#include "generated/tilemaps/superpixelroot_level_1_1.h"
#include "generated/tilemaps/superpixelroot_level_1_2.h"
#include "generated/tilemaps/superpixelroot_level_1_3.h"
#include "generated/tilemaps/superpixelroot_level_1_4.h"
#include "generated/tilemaps/superpixelroot_level_2_1.h"
#include "generated/tilemaps/superpixelroot_level_2_2.h"
#include "generated/tilemaps/superpixelroot_level_2_3.h"
#include "generated/tilemaps/superpixelroot_level_2_4.h"
#include "generated/tilemaps/superpixelroot_level_3_1.h"
#include "generated/tilemaps/superpixelroot_level_3_2.h"
#include "generated/tilemaps/superpixelroot_level_3_3.h"
#include "generated/tilemaps/superpixelroot_level_3_4.h"
#include "generated/tilemaps/superpixelroot_level_4_1.h"
#include "generated/tilemaps/superpixelroot_level_4_2.h"
#include "generated/tilemaps/superpixelroot_level_4_3.h"
#include "generated/tilemaps/superpixelroot_level_4_4.h"
#include "generated/tilemaps/superpixelroot_level_5_1.h"
#include "generated/tilemaps/superpixelroot_level_5_2.h"
#include "generated/tilemaps/superpixelroot_level_5_3.h"
#include "generated/tilemaps/superpixelroot_level_5_4.h"
#include "generated/tilemaps/superpixelroot_level_6_1.h"
#include "generated/tilemaps/superpixelroot_level_6_2.h"
#include "generated/tilemaps/superpixelroot_level_6_3.h"
#include "generated/tilemaps/superpixelroot_level_6_4.h"
#include "generated/tilemaps/superpixelroot_level_7_1.h"
#include "generated/tilemaps/superpixelroot_level_7_3.h"
#include "generated/tilemaps/superpixelroot_level_7_4.h"
#include "generated/tilemaps/superpixelroot_level_8_1.h"
#include "generated/tilemaps/superpixelroot_level_8_2.h"
#include "generated/tilemaps/superpixelroot_level_8_3.h"
#include "generated/tilemaps/superpixelroot_level_8_4.h"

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
constexpr Color kColBlack = static_cast<Color>(0);      // #000000
constexpr Color kColGreenDark = static_cast<Color>(2);   // #2C6335
constexpr Color kColCharcoal = static_cast<Color>(3);   // #3A3634
constexpr Color kColGreen = static_cast<Color>(6);       // #4ECA64
constexpr Color kColGray = static_cast<Color>(7);       // #868686 (gray mid)
constexpr Color kColBrown = static_cast<Color>(8);       // #8A6947
constexpr Color kColMaroon = static_cast<Color>(9);      // #8C2543
constexpr Color kColCrimson = static_cast<Color>(10);    // #BE2856
constexpr Color kColRed = static_cast<Color>(11);       // #CD2F50
constexpr Color kColOrange = static_cast<Color>(12);    // #E76F48
constexpr Color kColSkin = static_cast<Color>(13);      // #F6D7AA
constexpr Color kColYellow = static_cast<Color>(14);    // #FBCD1E
constexpr Color kColWhite = static_cast<Color>(15);     // #FFFFFF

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

// Per-level rendering assets. The room order of every exported Room layer
// matches the rules layer's room order (Levels.cpp).
struct LevelVisuals {
    pr32::graphics::TileMap4bpp* tilemap;
    // Pipe-only layer drawn after the actors so the hero and Piranha Plants
    // are clipped behind the interactive pipes (nullptr = none).
    pr32::graphics::TileMap4bpp* foreground;
    const pr32::gameplay::RoomLayer* roomLayer;
    const pr32::physics::TileBehaviorLayer* behaviorLayer;
    void (*initTilemap)();
    int cells;
};

const LevelVisuals kLevelVisuals[] = {
    {
        &level_1_1::background,
        &level_1_1::foreground,
        &level_1_1::SUPERPIXELROOT_LEVEL_1_1_ROOM_LAYER,
        &level_1_1::behavior_layers[0],
        &level_1_1::init,
        211 * 30,
    },
    {
        &level_1_2::background,
        &level_1_2::foreground,
        &level_1_2::SUPERPIXELROOT_LEVEL_1_2_ROOM_LAYER,
        &level_1_2::behavior_layers[0],
        &level_1_2::init,
        192 * 45,
    },
    {
        &level_1_3::background,
        nullptr,
        &level_1_3::SUPERPIXELROOT_LEVEL_1_3_ROOM_LAYER,
        &level_1_3::behavior_layers[0],
        &level_1_3::init,
        164 * 15,
    },
    {
        &level_1_4::background,
        nullptr,
        &level_1_4::SUPERPIXELROOT_LEVEL_1_4_ROOM_LAYER,
        &level_1_4::behavior_layers[0],
        &level_1_4::init,
        160 * 15,
    },
    {
        // World 2-1: main 213x15 + Coin Heaven 80x15 + underground 16x15 in
        // one 213x30 scene; foreground holds the 8 vertical pipes and the
        // underground exit pipe mouth.
        &level_2_1::background,
        &level_2_1::foreground,
        &level_2_1::SUPERPIXELROOT_LEVEL_2_1_ROOM_LAYER,
        &level_2_1::behavior_layers[0],
        &level_2_1::init,
        213 * 30,
    },
    {
        // World 2-2: start intro 16x15 + water 192x15 + ending 32x15 in one
        // 192x30 scene; foreground holds the intro pipe, water exit pipe and
        // ending-room Piranha/arrival pipe.
        &level_2_2::background,
        &level_2_2::foreground,
        &level_2_2::SUPERPIXELROOT_LEVEL_2_2_ROOM_LAYER,
        &level_2_2::behavior_layers[0],
        &level_2_2::init,
        192 * 30,
    },
    {
        // World 2-3: one 237x15 athletic sky room (clouds, tree ledges,
        // bridge rail/deck rows, pillars, staircase, flagpole and castle).
        &level_2_3::background,
        nullptr,
        &level_2_3::SUPERPIXELROOT_LEVEL_2_3_ROOM_LAYER,
        &level_2_3::behavior_layers[0],
        &level_2_3::init,
        237 * 15,
    },
    {
        // World 2-4: one 160x15 castle room (bricks, ? block, coins, rope
        // tiles; lava, lifts, fire bars, Podoboos, Bowser bridge and axe are
        // drawn dynamically by the scene).
        &level_2_4::background,
        nullptr,
        &level_2_4::SUPERPIXELROOT_LEVEL_2_4_ROOM_LAYER,
        &level_2_4::behavior_layers[0],
        &level_2_4::init,
        160 * 15,
    },
    {
        // World 3-1: main 210x15 + Coin Heaven 96x15 + underground bonus
        // 16x15 in one 210x30 scene; foreground holds the 5 vertical pipes
        // and the bonus exit pipe mouth.
        &level_3_1::background,
        &level_3_1::foreground,
        &level_3_1::SUPERPIXELROOT_LEVEL_3_1_ROOM_LAYER,
        &level_3_1::behavior_layers[0],
        &level_3_1::init,
        210 * 30,
    },
    {
        // World 3-2: one 219x15 night overworld ground room; foreground
        // holds the single Piranha pipe at (169,10).
        &level_3_2::background,
        &level_3_2::foreground,
        &level_3_2::SUPERPIXELROOT_LEVEL_3_2_ROOM_LAYER,
        &level_3_2::behavior_layers[0],
        &level_3_2::init,
        219 * 15,
    },
    {
        // World 3-3: one 163x15 night athletic room (tree ledges, pulleys,
        // ? block, coins, flagpole and castles; lifts are drawn dynamically).
        &level_3_3::background,
        nullptr,
        &level_3_3::SUPERPIXELROOT_LEVEL_3_3_ROOM_LAYER,
        &level_3_3::behavior_layers[0],
        &level_3_3::init,
        163 * 15,
    },
    {
        // World 3-4: one 160x15 castle room (bricks, 3 ? blocks, 3 coins;
        // lava, pits, lift, fire bars, Podoboos, bridge and axe drawn
        // dynamically by the scene).
        &level_3_4::background,
        nullptr,
        &level_3_4::SUPERPIXELROOT_LEVEL_3_4_ROOM_LAYER,
        &level_3_4::behavior_layers[0],
        &level_3_4::init,
        160 * 15,
    },
    {
        // World 4-1: main 240x15 + underground bonus 16x15 in one 240x30
        // scene; foreground holds the 4 Piranha pipes and the bonus exit
        // pipe mouth.
        &level_4_1::background,
        &level_4_1::foreground,
        &level_4_1::SUPERPIXELROOT_LEVEL_4_1_ROOM_LAYER,
        &level_4_1::behavior_layers[0],
        &level_4_1::init,
        240 * 30,
    },
    {
        // World 4-2: start intro 16x15 + underground 224x15 + warp zone
        // 64x15 + bonus 16x15 + ending 32x15 in one 224x30 scene; foreground
        // holds the pipes the hero enters.
        &level_4_2::background,
        &level_4_2::foreground,
        &level_4_2::SUPERPIXELROOT_LEVEL_4_2_ROOM_LAYER,
        &level_4_2::behavior_layers[0],
        &level_4_2::init,
        224 * 30,
    },
    {
        // World 4-3: one 159x15 athletic room (mushroom ledges, pulleys,
        // ? block, coins, flagpole, castles and end wall; lifts are drawn
        // dynamically).
        &level_4_3::background,
        nullptr,
        &level_4_3::SUPERPIXELROOT_LEVEL_4_3_ROOM_LAYER,
        &level_4_3::behavior_layers[0],
        &level_4_3::init,
        159 * 15,
    },
    {
        // World 4-4: one 192x15 castle maze room (gray bricks + the deco
        // pipe; lava, fire bars, Podoboos, Bowser bridge/axe drawn
        // dynamically by the scene).
        &level_4_4::background,
        nullptr,
        &level_4_4::SUPERPIXELROOT_LEVEL_4_4_ROOM_LAYER,
        &level_4_4::behavior_layers[0],
        &level_4_4::init,
        192 * 15,
    },
    {
        // World 5-1: main 208x15 + underground bonus 16x15 in one 208x30
        // scene; foreground holds the 4 Piranha pipes and the bonus exit
        // pipe mouth. Cannons, coins/Bullet Bills drawn by the scene.
        &level_5_1::background,
        &level_5_1::foreground,
        &level_5_1::SUPERPIXELROOT_LEVEL_5_1_ROOM_LAYER,
        &level_5_1::behavior_layers[0],
        &level_5_1::init,
        208 * 30,
    },
    {
        // World 5-2: main 213x15 + water 64x15 + Coin Heaven 80x15 in one
        // 213x30 scene; foreground holds the 3 main Piranha pipes and the
        // water exit pipe mouth.
        &level_5_2::background,
        &level_5_2::foreground,
        &level_5_2::SUPERPIXELROOT_LEVEL_5_2_ROOM_LAYER,
        &level_5_2::behavior_layers[0],
        &level_5_2::init,
        213 * 30,
    },
    {
        // World 5-3: one 164x15 athletic room (tree ledges, ? block, coins,
        // flagpole and tall castle; 2-tile lifts and Bullet Bills drawn
        // dynamically).
        &level_5_3::background,
        nullptr,
        &level_5_3::SUPERPIXELROOT_LEVEL_5_3_ROOM_LAYER,
        &level_5_3::behavior_layers[0],
        &level_5_3::init,
        164 * 15,
    },
    {
        // World 5-4: one 160x15 castle room (gray bricks, ? block, 6 coins,
        // ropes; lava, lifts, fire bars, Podoboos, Bowser bridge/axe drawn
        // dynamically by the scene).
        &level_5_4::background,
        nullptr,
        &level_5_4::SUPERPIXELROOT_LEVEL_5_4_ROOM_LAYER,
        &level_5_4::behavior_layers[0],
        &level_5_4::init,
        160 * 15,
    },
    {
        // World 6-1: one 199x15 Night room; foreground holds the single deco
        // pipe at (102,10) with its Piranha Plant.
        &level_6_1::background,
        &level_6_1::foreground,
        &level_6_1::SUPERPIXELROOT_LEVEL_6_1_ROOM_LAYER,
        &level_6_1::behavior_layers[0],
        &level_6_1::init,
        199 * 15,
    },
    {
        // World 6-2: main 227x15 + bonus1/water/Coin Heaven/bonus2 in one
        // 227x30 scene; foreground holds the 28 main Piranha pipes and the 3
        // sub-room exit pipes.
        &level_6_2::background,
        &level_6_2::foreground,
        &level_6_2::SUPERPIXELROOT_LEVEL_6_2_ROOM_LAYER,
        &level_6_2::behavior_layers[0],
        &level_6_2::init,
        227 * 30,
    },
    {
        // World 6-3: one 179x15 Night athletic room (tree ledges, ? block,
        // coins, flagpole/castle; lifts, pulleys, ropes, trampolines and
        // Bullet Bills drawn dynamically by the scene).
        &level_6_3::background,
        nullptr,
        &level_6_3::SUPERPIXELROOT_LEVEL_6_3_ROOM_LAYER,
        &level_6_3::behavior_layers[0],
        &level_6_3::init,
        179 * 15,
    },
    {
        // World 6-4: one 160x15 castle room (gray bricks, ? block, 6 hidden
        // coin blocks; lava, 11 fire bars, 3 Podoboos, lift, bridge/axe,
        // Bowser and retainer drawn dynamically by the scene).
        &level_6_4::background,
        nullptr,
        &level_6_4::SUPERPIXELROOT_LEVEL_6_4_ROOM_LAYER,
        &level_6_4::behavior_layers[0],
        &level_6_4::init,
        160 * 15,
    },
    {
        // World 7-1: main 192x15 Overworld + underground bonus 16x15 in one
        // 192x30 scene; foreground holds the 5 Piranha pipes and the bonus
        // exit pipe mouth. Cannons, coins and Bullet Bills drawn by the scene.
        &level_7_1::background,
        &level_7_1::foreground,
        &level_7_1::SUPERPIXELROOT_LEVEL_7_1_ROOM_LAYER,
        &level_7_1::behavior_layers[0],
        &level_7_1::init,
        192 * 30,
    },
    {
        // World 7-2: identical SMB1 streams to 2-2 (area $29 intro, $01 water,
        // $25 page 11 ending); D4 reuses the existing level_2_2 scene symbols.
        // 14 enemies, water/coin/current tables live in kLevel72.
        &level_2_2::background,
        &level_2_2::foreground,
        &level_2_2::SUPERPIXELROOT_LEVEL_2_2_ROOM_LAYER,
        &level_2_2::behavior_layers[0],
        &level_2_2::init,
        192 * 30,
    },
    {
        // World 7-3: one 237x15 Athletic room (clouds, tree ledges, bridge
        // rail/deck rows, pillars, staircase capped at 8, foreground wall,
        // flagpole and tall castle; flying Paratroopas drawn by the scene).
        &level_7_3::background,
        nullptr,
        &level_7_3::SUPERPIXELROOT_LEVEL_7_3_ROOM_LAYER,
        &level_7_3::behavior_layers[0],
        &level_7_3::init,
        237 * 15,
    },
    {
        // World 7-4: one 224x15 castle room (gray bricks, 1 hard fire-bar
        // pivot; 4 lava pools, 2 flimsy lifts, 1 fire bar, 2 Podoboos, flame
        // stream, 6 grouped loop checks, bridge/axe, Bowser and retainer
        // drawn dynamically by the scene).
        &level_7_4::background,
        nullptr,
        &level_7_4::SUPERPIXELROOT_LEVEL_7_4_ROOM_LAYER,
        &level_7_4::behavior_layers[0],
        &level_7_4::init,
        224 * 15,
    },
    {
        // World 8-1: main 389x15 Overworld + underground bonus 16x15 in one
        // 389x30 scene; foreground holds the 12 main Piranha pipes and the
        // bonus exit pipe mouth. 38 blocks + hidden 1-Up, 32 coins, 62 enemies.
        &level_8_1::background,
        &level_8_1::foreground,
        &level_8_1::SUPERPIXELROOT_LEVEL_8_1_ROOM_LAYER,
        &level_8_1::behavior_layers[0],
        &level_8_1::init,
        389 * 30,
    },
    {
        // World 8-2: main 227x15 Overworld + underground bonus 16x15 in one
        // 227x30 scene; foreground holds the 4 main Piranha pipes and the
        // bonus exit pipe mouth. 71 blocks, 10 cannons, 1 trampoline, 23 enemies.
        &level_8_2::background,
        &level_8_2::foreground,
        &level_8_2::SUPERPIXELROOT_LEVEL_8_2_ROOM_LAYER,
        &level_8_2::behavior_layers[0],
        &level_8_2::init,
        227 * 30,
    },
    {
        // World 8-3: one 229x15 Overworld room (foreground wall, 33 bricks,
        // 3 Piranha pipes, 3 cannons, 14 enemies; cannons drawn by the scene).
        &level_8_3::background,
        &level_8_3::foreground,
        &level_8_3::SUPERPIXELROOT_LEVEL_8_3_ROOM_LAYER,
        &level_8_3::behavior_layers[0],
        &level_8_3::init,
        229 * 15,
    },
    {
        // World 8-4: castle 320x15 + underwater 72x15 in one 392x15 scene;
        // foreground holds the 15 main Piranha pipes, the water deco pipe and
        // the water side exit pipe. 1117+364 bricks, hidden coin (150,9),
        // 6 lava pools, HoriPlatform, Podoboo, flying Cheep frenzy, 5 water
        // fire bars, 3 Bloopers, 3 immediate loops, bridge/axe/Bowser drawn
        // dynamically by the scene.
        &level_8_4::background,
        &level_8_4::foreground,
        &level_8_4::SUPERPIXELROOT_LEVEL_8_4_ROOM_LAYER,
        &level_8_4::behavior_layers[0],
        &level_8_4::init,
        392 * 15,
    },
};

inline const LevelVisuals& visualsFor(rules::LevelId level) {
    const int idx = static_cast<int>(level);
    if (idx < 0 || idx >= static_cast<int>(sizeof(kLevelVisuals) / sizeof(kLevelVisuals[0]))) {
        return kLevelVisuals[0];
    }
    return kLevelVisuals[idx];
}

#ifdef SUPER_PIXELROOT_PROFILE
inline uint32_t profileMicros() {
#if defined(PLATFORM_NATIVE)
    return static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch())
            .count());
#else
    return static_cast<uint32_t>(micros());
#endif
}
#endif

// Jump animation frame (0 takeoff, 1 rise, 2 apex/slow, 3 fall) from vy (px/tick).
inline uint8_t jumpFrameFor(float vy) {
    if (vy < -2.4f) return 0u;
    if (vy < -0.8f) return 1u;
    if (vy < 1.2f) return 2u;
    return 3u;
}

inline bool maskBit(const uint8_t* mask, int index) {
    return (mask[index >> 3] & static_cast<uint8_t>(1u << (index & 7))) != 0;
}

// Overworld, athletic and underwater rooms show the sky/water blue backdrop
// (SMB1 water palette background); underground and castle rooms keep the
// black backdrop.
inline bool isSkyTheme(rules::RoomTheme theme) {
    return theme == rules::RoomTheme::Overworld ||
           theme == rules::RoomTheme::Athletic ||
           theme == rules::RoomTheme::Underwater;
}

inline void setMaskBit(uint8_t* mask, int index) {
    mask[index >> 3] |= static_cast<uint8_t>(1u << (index & 7));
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
    platformActorCount = 0;
    for (auto& b : blockBodies) b = nullptr;
    for (auto& p : platformActors) p = nullptr;
}

void SuperPixelrootScene::init() {
    Scene::init();  // ALWAYS first: base reset + physics scheduler init

    // Delete any bodies from a previous init (the base reset already cleared
    // the scene and collision system).
    cleanupStaticBodies();
    cleanupPlatformActors();

    fixedStep.reset();
    animCounter = 0;

    pr32::graphics::enableDualPaletteMode(true);
    pr32::graphics::setSpriteCustomPaletteSlot(0, generated::kSpritePalette);
    pr32::graphics::setSpriteCustomPaletteSlot(1, generated::kSpritePaletteFire);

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

    builtRevision = 0xFF;
    builtBlockRevision = 0xFF;
    builtLevel = 0xFF;
    world.bootTitle();
    if (viewerMode_ && startLevelOverride_ == rules::LevelId::Count) {
        startLevelOverride_ = rules::LevelId::World11;
    }
    if (startLevelOverride_ != rules::LevelId::Count) {
        world.debugStartInLevel(startLevelOverride_);
        startLevelOverride_ = rules::LevelId::Count;
    }
    if (viewerMode_) {
        // Native level viewer: show every enemy of the start room and park
        // the camera at the left edge; updateViewer() keeps the world frozen.
        world.debugRevealEnemies();
        world.cameraX = 0.0f;
        viewerPrev_ = rules::InputState{};
    }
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
                pr32::math::toScalar(static_cast<float>(x0 * 16)),
                pr32::math::toScalar(static_cast<float>(y * 16)),
                (x1 - x0) * 16, (y1 - y) * 16);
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
            pr32::math::toScalar(static_cast<float>(b.tx) * 16.0f),
            pr32::math::toScalar(static_cast<float>(b.ty) * 16.0f), 16, 16);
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
            pr32::math::toScalar(static_cast<float>(t.tx) * 16.0f),
            pr32::math::toScalar(static_cast<float>(t.ty) * 16.0f), 16, 32);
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
            pr32::math::toScalar(static_cast<float>(br.x + i) * 16.0f),
            pr32::math::toScalar(static_cast<float>(br.y) * 16.0f), 16, 16);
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
            pr32::math::toScalar(static_cast<float>(c.tx) * 16.0f),
            pr32::math::toScalar(static_cast<float>(c.ty) * 16.0f),
            static_cast<int>(c.w) * 16, static_cast<int>(c.h) * 16);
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
                pr32::math::toScalar(static_cast<float>(tx * 16)),
                pr32::math::toScalar(static_cast<float>(ty * 16)), 16, 16);
            body->setCollisionLayer(kLayerTiles);
            body->setCollisionMask(0);
            addEntity(body);
            tileBodies[tileBodyCount++] = body;
        }
    }
}

void SuperPixelrootScene::buildCannonBodies() {
    // Turtle Cannons are drawn by the scene and not painted in the tilemap:
    // one solid body per cannon stack (rules solidity comes from
    // isCannonSolid).
    for (auto& b : cannonBodies) b = nullptr;
    for (int i = 0; i < world.cannonCount && i < rules::World::kMaxCannons; ++i) {
        const rules::Cannon& c = world.cannons[i];
        auto* body = new pr32::physics::StaticActor(
            pr32::math::toScalar(static_cast<float>(c.tx) * 16.0f),
            pr32::math::toScalar(static_cast<float>(c.ty) * 16.0f),
            16, static_cast<int>(c.heightTiles) * 16);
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

    cleanupStaticBodies();
    const uint8_t roomIdx = world.room;
    if (roomIdx < vis.roomLayer->roomCount) {
        buildTileBodies(*vis.behaviorLayer, vis.roomLayer->rooms[roomIdx]);
        if (roomGraph.roomCount() > 0) {
            roomGraph.enterRoom(roomIdx, nullptr);
        }
    } else {
        buildProceduralRoomBodies();
    }
    buildBlockBodies();
    buildTrampolineBodies();
    buildBridgeBodies();
    buildCoralBodies();
    buildCannonBodies();
    rebuildPlatforms();
    syncPlatformActors();
}

void SuperPixelrootScene::rebuildTileBodiesOnly() {
    builtBlockRevision = world.blockRevision;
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
    p.y = static_cast<float>(ty) * 16.0f;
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
    e.x = static_cast<float>(tx) * 16.0f + 1.0f;
    e.y = static_cast<float>(ty) * 16.0f - static_cast<float>(e.h);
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

void SuperPixelrootScene::syncPlatformActors() {
    const int count = world.platformCount < platformActorCount
        ? world.platformCount : platformActorCount;
    for (int i = 0; i < count; ++i) {
        const rules::Platform& p = world.platforms[i];
        auto* actor = platformActors[i];
        if (actor == nullptr) continue;
        actor->setPosition(Vector2(pr32::math::toScalar(p.x), pr32::math::toScalar(p.y)));
        // The engine carries a rider by the floor body's velocity; a wrap tick
        // must not carry (the platform teleports to the other end).
        const float vx = p.moveX * rules::kTicksPerSecond;
        const float vy = p.moveY * rules::kTicksPerSecond;
        actor->setVelocity(Vector2(pr32::math::toScalar(vx), pr32::math::toScalar(vy)));
    }
}

// ---------------------------------------------------------------------------
// Update: fixed 60 Hz rules tick + engine physics movement
// ---------------------------------------------------------------------------

void SuperPixelrootScene::update(unsigned long deltaTime) {
    if (viewerMode_) {
        updateViewer();
        return;
    }
#if defined(PLATFORM_NATIVE) && !defined(PLATFORM_BENCH)
    // Native simulator: drive the 60 Hz rules clock from a high-resolution
    // wall clock instead of the engine's integer-millisecond delta, and round
    // to the nearest tick. A 60 Hz frame pacer delivers frames within +-2 ms
    // of 16.67 ms; integer ms + floor accumulation flips such frames between
    // 0 and 2 ticks (visible accelerate/brake judder). The rounded microsecond
    // accumulator keeps 1 tick per frame while still catching up on real
    // dropped frames.
    using FrameClock = std::chrono::steady_clock;
    static FrameClock::time_point lastFrameStart = FrameClock::now();
    static bool haveLastFrame = false;
    const FrameClock::time_point frameStart = FrameClock::now();
    uint64_t elapsedMicros = 0;
    const bool firstFrame = !haveLastFrame;
    if (!firstFrame) {
        elapsedMicros = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                frameStart - lastFrameStart).count());
    }
    haveLastFrame = true;
    lastFrameStart = frameStart;
#endif
    sfxScheduler.update(deltaTime);
#if defined(PLATFORM_NATIVE) && !defined(PLATFORM_BENCH)
    const int ticks = fixedStep.advanceRoundedMicros(elapsedMicros);
#else
    const int ticks = fixedStep.advance(static_cast<uint32_t>(deltaTime));
#endif
    for (int i = 0; i < ticks; ++i) {
        runOneTick();
    }
#ifdef SUPER_PIXELROOT_PROFILE
    profile.ticks += ticks;
#endif
#if defined(PLATFORM_NATIVE) && !defined(PLATFORM_BENCH) && defined(PIXELROOT32_DEBUG_MODE)
    // Native FPS / pacing log (pixelroot32::core::logging): once per second
    // prints the real frame rate, interval spread, update cost and how many
    // 60 Hz rules ticks each frame actually ran (ticks[0..5]). A healthy
    // 60 Hz loop shows ~60 fps, every frame in ticks[1] and no long frames.
    static FrameClock::time_point windowStart = FrameClock::now();
    static uint32_t frames = 0;
    static double sumIntervalMs = 0.0;
    static double minIntervalMs = 1e9;
    static double maxIntervalMs = 0.0;
    static double sumUpdateMs = 0.0;
    static double maxUpdateMs = 0.0;
    static uint32_t longFrames = 0;
    static uint32_t tickHist[6] = {0, 0, 0, 0, 0, 0};
    const FrameClock::time_point frameEnd = FrameClock::now();
    const double updateMs = std::chrono::duration<double, std::milli>(
                                frameEnd - frameStart).count();
    const double intervalMs = static_cast<double>(elapsedMicros) / 1000.0;
    if (!firstFrame) {
        ++frames;
        sumIntervalMs += intervalMs;
        if (intervalMs < minIntervalMs) minIntervalMs = intervalMs;
        if (intervalMs > maxIntervalMs) maxIntervalMs = intervalMs;
        sumUpdateMs += updateMs;
        if (updateMs > maxUpdateMs) maxUpdateMs = updateMs;
        if (intervalMs > 20.0) ++longFrames;
        const int ti = ticks < 0 ? 0 : (ticks > 5 ? 5 : ticks);
        ++tickHist[ti];
    }
    const double windowMs = std::chrono::duration<double, std::milli>(
                                frameEnd - windowStart).count();
    if (windowMs >= 1000.0 && frames > 0) {
        const double fps = static_cast<double>(frames) * 1000.0 / windowMs;
        pixelroot32::core::logging::log(
            pixelroot32::core::logging::LogLevel::Profiling,
            "[FPS] fps=%.1f frames=%u interval_ms avg=%.2f min=%.2f max=%.2f "
            "long>20ms=%u update_ms avg=%.3f max=%.3f delta=%lums "
            "ticks[0..5]=%u/%u/%u/%u/%u/%u",
            fps, frames, sumIntervalMs / static_cast<double>(frames),
            minIntervalMs, maxIntervalMs, longFrames,
            sumUpdateMs / static_cast<double>(frames), maxUpdateMs, deltaTime,
            tickHist[0], tickHist[1], tickHist[2], tickHist[3], tickHist[4],
            tickHist[5]);
        windowStart = frameEnd;
        frames = 0;
        sumIntervalMs = 0.0;
        minIntervalMs = 1e9;
        maxIntervalMs = 0.0;
        sumUpdateMs = 0.0;
        maxUpdateMs = 0.0;
        longFrames = 0;
        for (int i = 0; i < 6; ++i) tickHist[i] = 0;
    }
#endif
}

void SuperPixelrootScene::viewerLoad(rules::LevelId id, uint8_t roomIndex) {
    const uint8_t roomCount = rules::levelDef(id).roomCount;
    if (roomIndex >= roomCount) roomIndex = 0;
    world.debugStartInRoom(id, roomIndex);
    world.debugRevealEnemies();
    world.cameraX = 0.0f;
}

void SuperPixelrootScene::updateViewer() {
    rules::InputState in;
    if (inputOverride_ != nullptr) {
        in = *inputOverride_;
    } else {
        auto& im = engine.getInputManager();
        in.left = im.isButtonDown(BTN_LEFT);
        in.right = im.isButtonDown(BTN_RIGHT);
        in.up = im.isButtonDown(BTN_UP);
        in.down = im.isButtonDown(BTN_DOWN);
        in.jump = im.isButtonDown(BTN_A);
        in.run = im.isButtonDown(BTN_B);
        in.start = im.isButtonDown(BTN_START);
        in.select = im.isButtonDown(BTN_SELECT);
    }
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
        const rules::LevelId next =
            (world.level == rules::LevelId::World11) ? rules::LevelId::World12
            : (world.level == rules::LevelId::World12) ? rules::LevelId::World13
            : (world.level == rules::LevelId::World13) ? rules::LevelId::World14
            : (world.level == rules::LevelId::World14) ? rules::LevelId::World21
            : (world.level == rules::LevelId::World21) ? rules::LevelId::World22
            : (world.level == rules::LevelId::World22) ? rules::LevelId::World23
            : (world.level == rules::LevelId::World23) ? rules::LevelId::World24
            : (world.level == rules::LevelId::World24) ? rules::LevelId::World31
            : (world.level == rules::LevelId::World31) ? rules::LevelId::World32
            : (world.level == rules::LevelId::World32) ? rules::LevelId::World33
            : (world.level == rules::LevelId::World33) ? rules::LevelId::World34
            : (world.level == rules::LevelId::World34) ? rules::LevelId::World41
            : (world.level == rules::LevelId::World41) ? rules::LevelId::World42
            : (world.level == rules::LevelId::World42) ? rules::LevelId::World43
            : (world.level == rules::LevelId::World43) ? rules::LevelId::World44
            : (world.level == rules::LevelId::World44) ? rules::LevelId::World51
            : (world.level == rules::LevelId::World51) ? rules::LevelId::World52
            : (world.level == rules::LevelId::World52) ? rules::LevelId::World53
            : (world.level == rules::LevelId::World53) ? rules::LevelId::World54
            : (world.level == rules::LevelId::World54) ? rules::LevelId::World61
            : (world.level == rules::LevelId::World61) ? rules::LevelId::World62
            : (world.level == rules::LevelId::World62) ? rules::LevelId::World63
            : (world.level == rules::LevelId::World63) ? rules::LevelId::World64
            : (world.level == rules::LevelId::World64) ? rules::LevelId::World71
            : (world.level == rules::LevelId::World71) ? rules::LevelId::World72
            : (world.level == rules::LevelId::World72) ? rules::LevelId::World73
            : (world.level == rules::LevelId::World73) ? rules::LevelId::World74
            : (world.level == rules::LevelId::World74) ? rules::LevelId::World81
            : (world.level == rules::LevelId::World81) ? rules::LevelId::World82
            : (world.level == rules::LevelId::World82) ? rules::LevelId::World83
            : (world.level == rules::LevelId::World83) ? rules::LevelId::World84
                                                       : rules::LevelId::World11;
        viewerLoad(next, 0);
    }
    viewerPrev_ = in;

    // Left/Right: pan the camera (hold B to pan fast), clamped to the room.
    const float pan = in.run ? 8.0f : 2.0f;
    if (in.left) world.cameraX -= pan;
    if (in.right) world.cameraX += pan;
    float maxCam = static_cast<float>(world.mapWidth() * 16 - 240);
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

void SuperPixelrootScene::runOneTick() {
#ifdef SUPER_PIXELROOT_PROFILE
    const uint32_t profTick0 = profileMicros();
#endif
    rules::InputState in;
    if (inputOverride_ != nullptr) {
        in = *inputOverride_;
    } else {
        auto& im = engine.getInputManager();
        in.left = im.isButtonDown(BTN_LEFT);
        in.right = im.isButtonDown(BTN_RIGHT);
        in.up = im.isButtonDown(BTN_UP);
        in.down = im.isButtonDown(BTN_DOWN);
        in.jump = im.isButtonDown(BTN_A);
        in.run = im.isButtonDown(BTN_B);
        in.start = im.isButtonDown(BTN_START);
        in.select = im.isButtonDown(BTN_SELECT);
    }

    world.beginTick(in);

    if (world.isEngineDriven()) {
        syncActorFromRules();
        // Platform actors get this tick's position and velocity before the
        // player moves, so the engine's KINEMATIC-floor carry uses them.
        syncPlatformActors();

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
#ifdef SUPER_PIXELROOT_PROFILE
        const uint32_t profPhys0 = profileMicros();
#endif
        playerActor.moveAndSlide(
            vel, pr32::math::toScalar(kDt),
            Vector2(pr32::math::toScalar(0.0f), pr32::math::toScalar(-1.0f)),
            pr32::physics::SnapPolicy::Step, snap);
#ifdef SUPER_PIXELROOT_PROFILE
        profile.physicsUs += profileMicros() - profPhys0;
#endif

        world.afterPlayerMove(sc(playerActor.position.x), sc(playerActor.position.y),
                              playerActor.is_on_floor(), playerActor.is_on_ceiling(),
                              playerActor.is_on_wall());
    }

    world.endTick();
    if (!world.paused) ++animCounter;

    if (world.levelRevision != builtRevision) {
        rebuildForLevel();
    } else if (world.blockRevision != builtBlockRevision) {
        rebuildTileBodiesOnly();
    }
    syncActorFromRules();

    for (uint8_t i = 0; i < world.sfxCount; ++i) {
        playSfx(world.sfxEvents[i]);
    }
    applyMusicCue(world.consumeMusicCue());
    syncMusicPause();
    syncHurryTempo();
#ifdef SUPER_PIXELROOT_PROFILE
    profile.tickUs += profileMicros() - profTick0;
#endif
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
    currentMusicCue_ = cue;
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
        case rules::MusicCue::Star:
            mp.stop();
            mp.setBPM(pr32::generated::music_SMB_Star::kBpm);
            mp.play(pr32::generated::music_SMB_Star::kTrack);
            break;
        case rules::MusicCue::Castle:
            mp.stop();
            mp.setBPM(pr32::generated::music_SMB_Castle::kBpm);
            mp.play(pr32::generated::music_SMB_Castle::kTrack);
            break;
        case rules::MusicCue::Underwater:
            mp.stop();
            mp.setBPM(pr32::generated::music_SMB_Underwater::kBpm);
            mp.play(pr32::generated::music_SMB_Underwater::kTrack);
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

void SuperPixelrootScene::syncMusicPause() {
    auto& mp = engine.getMusicPlayer();
    if (world.paused) {
        if (!musicPaused_) {
            musicPaused_ = true;
            mp.pause();
        }
    } else if (musicPaused_) {
        musicPaused_ = false;
        mp.resume();
    }
}

void SuperPixelrootScene::syncHurryTempo() {
    // S10: only the in-level background music (area cues) speeds up once the
    // timer is below 100 units; clear/death/game-over/stopped music stays at
    // normal tempo.
    bool areaMusic = false;
    switch (currentMusicCue_) {
        case rules::MusicCue::Overworld:
        case rules::MusicCue::Underground:
        case rules::MusicCue::Star:
        case rules::MusicCue::Castle:
        case rules::MusicCue::Underwater:
            areaMusic = true;
            break;
        default:
            break;
    }
    const float factor = (areaMusic && world.hurryUp())
        ? rules::World::kHurryTempoFactor : 1.0f;
    if (factor != appliedTempoFactor_) {
        appliedTempoFactor_ = factor;
        engine.getMusicPlayer().setTempoFactor(factor);
    }
}

// ---------------------------------------------------------------------------
// Draw
// ---------------------------------------------------------------------------

void SuperPixelrootScene::draw(pr32::graphics::Renderer& renderer) {
#ifdef SUPER_PIXELROOT_PROFILE
    const uint32_t profDraw0 = profileMicros();
    uint32_t profMark = profDraw0;
#endif
    if (world.phase == rules::Phase::CastleMessage) {
        renderer.setDisplayOffset(0, 0);
        renderer.drawFilledRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, kColBlack);
        drawCastleMessage(renderer);
        return;
    }

    if (world.phase == rules::Phase::Title ||
        world.phase == rules::Phase::WorldCard) {
        renderer.setDisplayOffset(0, 0);
        renderer.drawFilledRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, kColBlack);
        const Font* font = &generated::kFont;
        if (world.phase == rules::Phase::Title) {
            if (world.hardModeUnlocked()) {
                // SMB1 new quest: the world selection is shown with the B
                // prompt once the world-8 ending has unlocked it.
                renderer.drawTextCentered("SUPER PIXELROOT", 68, kColWhite, 1, font);
                renderer.drawTextCentered("1 PLAYER GAME", 92, kColWhite, 1, font);
                char wbuf[16];
                std::snprintf(wbuf, sizeof(wbuf), "WORLD %u",
                              static_cast<unsigned>(world.worldSelect()));
                renderer.drawTextCentered(wbuf, 118, kColWhite, 1, font);
                renderer.drawTextCentered("PUSH BUTTON B", 140, kColGray, 1, font);
                renderer.drawTextCentered("TO SELECT A WORLD", 152, kColGray, 1, font);
                if (world.continueAvailable()) {
                    renderer.drawTextCentered("A + START TO CONTINUE", 172, kColYellow, 1, font);
                }
                renderer.drawTextCentered("PRESS START", 196, kColGray, 1, font);
            } else {
                renderer.drawTextCentered("SUPER PIXELROOT", 76, kColWhite, 1, font);
                renderer.drawTextCentered("1 PLAYER GAME", 124, kColWhite, 1, font);
                if (world.continueAvailable()) {
                    renderer.drawTextCentered("A + START TO CONTINUE", 148, kColYellow, 1, font);
                }
                renderer.drawTextCentered("PRESS START", 180, kColGray, 1, font);
            }
        } else {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "WORLD %s",
                          rules::levelDef(world.cardLevel()).label);
            renderer.drawTextCentered(buf, 100, kColWhite, 1, font);
            std::snprintf(buf, sizeof(buf), "MARIO  x%u",
                          static_cast<unsigned>(world.lives));
            renderer.drawTextCentered(buf, 128, kColWhite, 1, font);
        }
        return;
    }

    // 240x240 canvas note: castle rooms use the black backdrop like the
    // underground; only overworld/athletic rooms fill the sky behind the map.
    const int camX = rnd(world.cameraX);
    const bool overworldTheme = isSkyTheme(world.roomTheme()) || world.underwater();

    renderer.setDisplayOffset(0, 0);
    if (overworldTheme) {
        renderer.drawFilledRectangleW(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, kColSkyBlue);
    } else {
        renderer.drawFilledRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, kColBlack);
    }
    renderer.setDisplayOffset(-camX, 0);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.skyUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif

    {
        const LevelVisuals& vis = visualsFor(world.level);
        const uint8_t roomIdx = world.room;
        if (roomIdx < vis.roomLayer->roomCount) {
            const auto& room = vis.roomLayer->rooms[roomIdx];
            // The rules layer keeps room-local coordinates; the exported map
            // holds every room at its sheet position, so shift by the origin.
            renderer.drawTileMap(*vis.tilemap,
                                 -static_cast<int>(room.originCol) * 16,
                                 -static_cast<int>(room.originRow) * 16,
                                 pr32::graphics::LayerType::Static);
        }
    }
    drawProceduralRoom(renderer);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.tilemapUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif
    drawCurrents(renderer);
    drawLava(renderer);
    drawCoral(renderer);
    drawCannons(renderer);
    drawLevelTexts(renderer);
    drawPlatforms(renderer);
    drawBlocksOverlay(renderer);
    drawVines(renderer);
    drawTrampolines(renderer);
    drawFireBars(renderer);
    drawPodoboos(renderer);
    drawFlames(renderer);
    drawBridge(renderer);
    drawAxe(renderer);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.blocksUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif
    drawEnemies(renderer);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.enemiesUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif
    drawItems(renderer);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.itemsUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif
    drawFireworks(renderer);
    drawPopups(renderer);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.popupsUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif
    drawBoss(renderer);
    drawHammers(renderer);
    drawPlayer(renderer);
    {
        // Foreground pipe layer: redraw the interactive pipes (warp mouths /
        // Piranha pipes) after every actor so the hero entering a pipe and a
        // Piranha Plant rising from one are clipped behind the pipe art.
        const LevelVisuals& vis = visualsFor(world.level);
        const uint8_t roomIdx = world.room;
        if (vis.foreground != nullptr && roomIdx < vis.roomLayer->roomCount) {
            const auto& room = vis.roomLayer->rooms[roomIdx];
            renderer.drawTileMap(*vis.foreground,
                                 -static_cast<int>(room.originCol) * 16,
                                 -static_cast<int>(room.originRow) * 16,
                                 pr32::graphics::LayerType::Static);
        }
    }
#ifdef SUPER_PIXELROOT_PROFILE
    profile.playerUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif

    renderer.setDisplayOffset(0, 0);
    drawHud(renderer);
    drawOverlayMessages(renderer);
    if (viewerMode_) {
        char vbuf[40];
        std::snprintf(vbuf, sizeof(vbuf), "VIEW %s R%u/%u COL %d/%d",
                      world.def().label,
                      static_cast<unsigned>(world.room) + 1u,
                      static_cast<unsigned>(world.def().roomCount),
                      rnd(world.cameraX) / 16, world.mapWidth());
        renderer.drawTextCentered(vbuf, 216, kColYellow, 1,
                                  &generated::kFont);
    }
#ifdef SUPER_PIXELROOT_PROFILE
    profile.hudUs += profileMicros() - profMark;
    profile.drawUs += profileMicros() - profDraw0;
#endif
}

void SuperPixelrootScene::drawLevelTexts(pr32::graphics::Renderer& renderer) {
    // Decorative level texts (e.g. the warp zone sign); drawn in room-local
    // coordinates while the world camera offset is active.
    const rules::LevelDef& d = world.def();
    const Font* font = &generated::kFont;
    for (int i = 0; i < d.textCount; ++i) {
        const level_data::TextDef& t = d.texts[i];
        if (t.room != world.room || t.text == nullptr) continue;
        int x = static_cast<int>(t.x) * 16;
        const int y = static_cast<int>(t.y) * 16 + 4;
        if (t.text[0] != '\0' && t.text[1] == '\0') x += 4;  // single glyph centred
        renderer.drawText(t.text, x, y, kColWhite, 1, font);
    }
}

void SuperPixelrootScene::drawPlatforms(pr32::graphics::Renderer& renderer) {
    for (int i = 0; i < world.platformCount; ++i) {
        const rules::Platform& p = world.platforms[i];
        const int x = rnd(p.x);
        const int y = rnd(p.y);
        const int w = p.w;
        if (p.kind == rules::PlatformKind::Balance && y > 2 * 16 + 8) {
            // Balance lift: the vertical rope hangs from the pulley bar on
            // row 2 down to the platform top and follows it as it moves.
            renderer.drawFilledRectangle(x + w / 2 - 1, 2 * 16 + 7, 2,
                                         y - (2 * 16 + 7), kColWhite);
        }
        // Flat platform: yellow top band, orange body with charcoal notches,
        // charcoal underside (mirrors the reference's orange strip).
        renderer.drawFilledRectangle(x, y, w, 4, kColYellow);
        renderer.drawFilledRectangle(x, y + 4, w, 8, kColOrange);
        renderer.drawFilledRectangle(x, y + 12, w, 4, kColCharcoal);
        for (int nx = 6; nx < w - 4; nx += 14) {
            renderer.drawFilledRectangle(x + nx, y + 4, 4, 4, kColCharcoal);
        }
    }
}

void SuperPixelrootScene::drawBlocksOverlay(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    const bool overworldTheme = isSkyTheme(world.roomTheme()) || world.underwater();
    auto eraseTile = [&](int x, int y) {
        if (overworldTheme) {
            renderer.drawFilledRectangleW(x, y, 16, 16, kColSkyBlue);
        } else {
            renderer.drawFilledRectangle(x, y, 16, 16, kColBlack);
        }
    };

    // Collected coins of the current room are erased to the room background.
    for (int i = 0; i < world.coinCount; ++i) {
        const rules::Coin& c = world.coins[i];
        if (c.room == world.room && c.collected) {
            eraseTile(c.tx * 16, c.ty * 16);
        }
    }

    // Broken bricks are erased to the room background.
    for (int i = 0; i < world.blockCount; ++i) {
        const rules::Block& b = world.blocks[i];
        if (b.state == rules::BlockState::Broken) {
            eraseTile(b.tx * 16, b.ty * 16);
        }
    }
    // Vine blocks (no exported tilemap art yet; bench/tool blocks): flat
    // maroon brick with a crimson top edge and black mortar.
    for (int i = 0; i < world.blockCount; ++i) {
        const rules::Block& b = world.blocks[i];
        if (b.state != rules::BlockState::Active ||
            b.kind != rules::BlockKind::VineBrick) {
            continue;
        }
        const int x = b.tx * 16;
        const int y = b.ty * 16;
        renderer.drawFilledRectangle(x, y, 16, 16, kColMaroon);
        renderer.drawFilledRectangle(x, y, 16, 2, kColCrimson);
        renderer.drawFilledRectangle(x, y + 7, 16, 1, kColBlack);
        renderer.drawFilledRectangle(x + 7, y, 1, 7, kColBlack);
        renderer.drawFilledRectangle(x + 3, y + 8, 1, 8, kColBlack);
        renderer.drawFilledRectangle(x + 12, y + 8, 1, 8, kColBlack);
    }
    // Used blocks (question blocks after being hit, hidden block revealed).
    for (int i = 0; i < world.blockCount; ++i) {
        const rules::Block& b = world.blocks[i];
        if (b.state == rules::BlockState::Used) {
            renderer.drawSprite(kExtraTiles[kTileUsedBlock], b.tx * 16, b.ty * 16, 0, false);
        }
    }
}

void SuperPixelrootScene::drawProceduralRoom(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    const LevelVisuals& vis = visualsFor(world.level);
    if (world.room < vis.roomLayer->roomCount) return;
    const int w = world.mapWidth();
    const int h = world.mapHeight();
    // Flat cloud platforms: white blocks with a gray underside and a small
    // gray puff highlight (Coin Heaven sky room).
    for (int ty = 0; ty < h; ++ty) {
        for (int tx = 0; tx < w; ++tx) {
            if (!world.isCellSolid(tx, ty)) continue;
            const int x = tx * 16;
            const int y = ty * 16;
            renderer.drawFilledRectangle(x, y, 16, 16, kColWhite);
            renderer.drawFilledRectangle(x, y + 12, 16, 4, kColGray);
            renderer.drawFilledRectangle(x + 2, y + 2, 5, 2, kColGray);
        }
    }
    // Coin Heaven coins come from the extra coin table, not a tilemap.
    for (int i = 0; i < world.coinCount; ++i) {
        const rules::Coin& c = world.coins[i];
        if (c.room != world.room || c.collected) continue;
        const uint8_t frame = static_cast<uint8_t>((animCounter / 8) % 4);
        renderer.drawSprite(kItems[kItemCoin0 + frame],
                            c.tx * 16, c.ty * 16, 0, false);
    }
}

void SuperPixelrootScene::drawVines(pr32::graphics::Renderer& renderer) {
    // SMB1 beanstalk: a dark green stem with a bright green core and
    // alternating leaf blocks along the grown height.
    for (int i = 0; i < world.vineCount; ++i) {
        const rules::Vine& v = world.vines[i];
        if (!v.active || v.height <= 0.0f) continue;
        const int cx = static_cast<int>(v.tx) * 16 + 8;
        const int top = rnd(v.topY());
        const int base = rnd(v.baseY);
        if (base <= top) continue;
        renderer.drawFilledRectangle(cx - 2, top, 4, base - top, kColGreenDark);
        renderer.drawFilledRectangle(cx - 1, top, 2, base - top, kColGreen);
        int n = 0;
        for (int y = top + 2; y + 4 <= base; y += 8, ++n) {
            if ((n & 1) == 0) {
                renderer.drawFilledRectangle(cx + 1, y, 5, 4, kColGreen);
            } else {
                renderer.drawFilledRectangle(cx - 6, y, 5, 4, kColGreenDark);
            }
        }
        renderer.drawFilledRectangle(cx - 3, top, 6, 3, kColGreen);
    }
}

void SuperPixelrootScene::drawTrampolines(pr32::graphics::Renderer& renderer) {
    const bool overworldTheme = isSkyTheme(world.roomTheme());
    for (int i = 0; i < world.trampolineCount; ++i) {
        const rules::Trampoline& t = world.trampolines[i];
        const int x = static_cast<int>(t.tx) * 16;
        const int cellTop = static_cast<int>(t.ty) * 16;
        const int bottom = cellTop + 32;
        // The board is drawn by the scene (not painted in the tilemap):
        // erase its two cells to the room background first.
        if (overworldTheme) {
            renderer.drawFilledRectangleW(x, cellTop, 16, 32, kColSkyBlue);
        } else {
            renderer.drawFilledRectangle(x, cellTop, 16, 32, kColBlack);
        }
        // Flat springboard: white plate with a charcoal rim, orange coil with
        // charcoal gaps and a charcoal base. The plate follows the SMB1
        // compression offsets (+8, +16, +8, 0 px); the base stays grounded.
        const int top = cellTop + static_cast<int>(rules::trampolineTopOffset(t.anim));
        renderer.drawFilledRectangle(x, top, 16, 4, kColWhite);
        renderer.drawFilledRectangle(x, top + 4, 16, 2, kColCharcoal);
        const int coilTop = top + 6;
        const int coilBottom = bottom - 4;
        if (coilBottom > coilTop) {
            renderer.drawFilledRectangle(x + 4, coilTop, 8, coilBottom - coilTop, kColOrange);
            for (int y = coilTop + 2; y + 2 <= coilBottom; y += 6) {
                renderer.drawFilledRectangle(x + 4, y, 8, 2, kColCharcoal);
            }
        }
        renderer.drawFilledRectangle(x, bottom - 4, 16, 4, kColCharcoal);
    }
}

void SuperPixelrootScene::drawCastleMessage(pr32::graphics::Renderer& renderer) {
    const bool ending = world.castleEnding();
    const Font* font = &generated::kFont;
    // Flat figure at the top: the Mushroom Retainer for worlds 1-7, the
    // Princess for the world-8 ending.
    const int fx = 112;
    const int fy = 38;
    if (!ending) {
        // Mushroom Retainer: white spotted cap, skin face, white/red body.
        renderer.drawFilledRectangle(fx + 4, fy, 8, 2, kColWhite);
        renderer.drawFilledRectangle(fx, fy + 2, 16, 8, kColWhite);
        renderer.drawFilledRectangle(fx + 3, fy + 3, 3, 3, kColRed);
        renderer.drawFilledRectangle(fx + 10, fy + 4, 3, 3, kColRed);
        renderer.drawFilledRectangle(fx + 3, fy + 10, 10, 6, kColSkin);
        renderer.drawFilledRectangle(fx + 5, fy + 12, 2, 2, kColBlack);
        renderer.drawFilledRectangle(fx + 9, fy + 12, 2, 2, kColBlack);
        renderer.drawFilledRectangle(fx + 3, fy + 16, 10, 8, kColWhite);
        renderer.drawFilledRectangle(fx + 5, fy + 18, 6, 2, kColRed);
        renderer.drawFilledRectangle(fx + 3, fy + 24, 4, 2, kColRed);
        renderer.drawFilledRectangle(fx + 9, fy + 24, 4, 2, kColRed);
    } else {
        // Princess: yellow crown and hair, skin face, white dress with a red
        // brooch.
        renderer.drawFilledRectangle(fx + 4, fy, 8, 2, kColYellow);
        renderer.drawFilledRectangle(fx + 2, fy + 2, 12, 3, kColYellow);
        renderer.drawFilledRectangle(fx + 3, fy + 5, 10, 5, kColSkin);
        renderer.drawFilledRectangle(fx + 5, fy + 7, 2, 2, kColBlack);
        renderer.drawFilledRectangle(fx + 9, fy + 7, 2, 2, kColBlack);
        renderer.drawFilledRectangle(fx + 2, fy + 10, 12, 10, kColWhite);
        renderer.drawFilledRectangle(fx, fy + 20, 16, 6, kColWhite);
        renderer.drawFilledRectangle(fx + 4, fy + 12, 8, 2, kColRed);
    }
    const uint8_t count = rules::World::castleMessageCount(ending);
    const uint8_t shown = static_cast<uint8_t>(world.castleMessageStage() + 1);
    const int y0 = ending ? 104 : 118;
    for (uint8_t i = 0; i < shown && i < count; ++i) {
        const bool prompt = ending && i >= 3;  // "PUSH BUTTON B" lines
        renderer.drawTextCentered(rules::World::castleMessageLine(ending, i),
                                  y0 + static_cast<int>(i) * 16,
                                  prompt ? kColGray : kColWhite, 1, font);
    }
}

void SuperPixelrootScene::drawLava(pr32::graphics::Renderer& renderer) {
    const bool sky = isSkyTheme(world.roomTheme());
    const int wobble = static_cast<int>((animCounter / 8) % 16);
    for (int i = 0; i < world.lavaCount; ++i) {
        const rules::Lava& l = world.lava[i];
        const int x = static_cast<int>(l.tx) * 16;
        const int y = static_cast<int>(l.ty) * 16;
        const int w = static_cast<int>(l.w) * 16;
        const int h = static_cast<int>(l.h) * 16;
        // The pool cells are not painted in the tilemap: clear to the room
        // backdrop first, then draw the flat lava (red body, orange surface
        // band, yellow crests drifting along the top).
        if (sky) {
            renderer.drawFilledRectangleW(x, y, w, h, kColSkyBlue);
        } else {
            renderer.drawFilledRectangle(x, y, w, h, kColBlack);
        }
        renderer.drawFilledRectangle(x, y + 4, w, h - 4, kColRed);
        renderer.drawFilledRectangle(x, y, w, 4, kColOrange);
        for (int bx = 0; bx < w; bx += 16) {
            const int dx = (wobble + (bx / 16) * 5) % 16;
            if (bx + dx + 6 > w) continue;
            renderer.drawFilledRectangle(x + bx + dx, y, 6, 2, kColYellow);
        }
    }
}

void SuperPixelrootScene::drawFireBars(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    const uint8_t frame = static_cast<uint8_t>((animCounter / 4) % 4);
    const Sprite4bpp* spr = &kItems[kItemFireball0 + frame];
    for (int i = 0; i < world.fireBarCount; ++i) {
        const rules::FireBar& bar = world.fireBars[i];
        const int balls = rules::World::fireBarBallCount(bar.length);
        for (int part = 0; part < balls; ++part) {
            float bx = 0.0f, by = 0.0f;
            world.fireBarBall(bar, part, bx, by);
            // The fireball art is an 8x8 blob at cell +4..+11; drawing the
            // cell at (centre - 8) puts the blob on the ball centre.
            renderer.drawSprite(*spr, rnd(bx - 8.0f), rnd(by - 8.0f), 0, false);
        }
    }
}

void SuperPixelrootScene::drawPodoboos(pr32::graphics::Renderer& renderer) {
    for (int i = 0; i < world.podobooCount; ++i) {
        const rules::Podoboo& p = world.podoboos[i];
        if (!p.active) continue;
        const int x = static_cast<int>(p.tx) * 16 + 4;  // 8 px centred on the column
        const int y = rnd(p.y) - 4;
        renderer.drawFilledRectangle(x, y, 8, 8, kColOrange);
        renderer.drawFilledRectangle(x + 2, y + 2, 4, 4, kColYellow);
        renderer.drawFilledRectangle(x + 2, y + 2, 2, 2, kColWhite);
    }
}

void SuperPixelrootScene::drawFlames(pr32::graphics::Renderer& renderer) {
    const bool flip = ((animCounter / 4) % 2) != 0;
    for (const rules::Flame& f : world.flames) {
        if (!f.active) continue;
        const int x = rnd(f.x);
        const int y = rnd(f.y);
        // Three 8x8 blocks: hot head on the leading (left) edge, cooler tail.
        for (int i = 0; i < 3; ++i) {
            const bool hot = ((i + (flip ? 1 : 0)) % 2) == 0;
            const Color col = (i == 0) ? (hot ? kColWhite : kColYellow)
                            : (i == 1) ? (hot ? kColYellow : kColOrange)
                                       : (hot ? kColOrange : kColRed);
            renderer.drawFilledRectangle(x + i * 8, y, 8, 8, col);
        }
    }
}

void SuperPixelrootScene::drawCoral(pr32::graphics::Renderer& renderer) {
    // Flat coral reef blocks: dark green body, bright green top band and two
    // highlight spots (SMB1 water-level green rock).
    for (int i = 0; i < world.coralCount; ++i) {
        const rules::Coral& c = world.corals[i];
        for (int ty = 0; ty < c.h; ++ty) {
            for (int tx = 0; tx < c.w; ++tx) {
                const int x = (c.tx + tx) * 16;
                const int y = (c.ty + ty) * 16;
                renderer.drawFilledRectangle(x, y, 16, 16, kColGreenDark);
                renderer.drawFilledRectangle(x, y, 16, 4, kColGreen);
                renderer.drawFilledRectangle(x + 3, y + 9, 4, 3, kColGreen);
                renderer.drawFilledRectangle(x + 10, y + 6, 3, 3, kColGreen);
            }
        }
    }
}

void SuperPixelrootScene::drawCannons(pr32::graphics::Renderer& renderer) {
    // SMB1 Turtle Cannon stacks drawn flat: charcoal barrel / support, gray
    // rim highlights and a black muzzle slot. The top tile is the barrel;
    // the remaining tiles are the narrower base.
    const bool overworldTheme = isSkyTheme(world.roomTheme());
    for (int i = 0; i < world.cannonCount; ++i) {
        const rules::Cannon& c = world.cannons[i];
        const int x = static_cast<int>(c.tx) * 16;
        for (int r = 0; r < static_cast<int>(c.heightTiles); ++r) {
            const int y = (static_cast<int>(c.ty) + r) * 16;
            if (overworldTheme) {
                renderer.drawFilledRectangleW(x, y, 16, 16, kColSkyBlue);
            } else {
                renderer.drawFilledRectangle(x, y, 16, 16, kColBlack);
            }
            if (r == 0) {
                // Barrel: charcoal block with gray rims and a black muzzle
                // band through the middle (where the Bullet Bill emerges).
                renderer.drawFilledRectangle(x + 1, y + 2, 14, 12, kColCharcoal);
                renderer.drawFilledRectangle(x + 3, y + 2, 10, 2, kColGray);
                renderer.drawFilledRectangle(x + 1, y + 5, 14, 6, kColBlack);
                renderer.drawFilledRectangle(x + 1, y + 5, 2, 6, kColGray);
                renderer.drawFilledRectangle(x + 13, y + 5, 2, 6, kColGray);
                renderer.drawFilledRectangle(x + 3, y + 12, 10, 2, kColBlack);
            } else {
                // Base tile: narrower charcoal column with a gray band.
                renderer.drawFilledRectangle(x + 3, y, 10, 16, kColCharcoal);
                renderer.drawFilledRectangle(x + 3, y + 2, 10, 2, kColGray);
                renderer.drawFilledRectangle(x + 3, y + 12, 10, 2, kColBlack);
            }
        }
    }
}

void SuperPixelrootScene::drawCurrents(pr32::graphics::Renderer& renderer) {
    // SMB1 whirlpools have no tile art: mark the current extent with inward
    // arrows near the top and a dashed centre line.
    for (int i = 0; i < world.currentCount; ++i) {
        const rules::Current& c = world.currents[i];
        const int l = static_cast<int>(c.left());
        const int r = static_cast<int>(c.right());
        const int cx = static_cast<int>(c.center());
        for (int y = 48; y < CANVAS_HEIGHT - 24; y += 24) {
            renderer.drawFilledRectangle(cx - 1, y, 2, 10, kColWhite);
        }
        const int ay = 36;
        renderer.drawFilledRectangle(l + 6, ay, 12, 2, kColWhite);
        renderer.drawFilledRectangle(l + 16, ay - 3, 2, 8, kColWhite);
        renderer.drawFilledRectangle(r - 18, ay, 12, 2, kColWhite);
        renderer.drawFilledRectangle(r - 18, ay - 3, 2, 8, kColWhite);
    }
}

void SuperPixelrootScene::drawBridge(pr32::graphics::Renderer& renderer) {
    const rules::Bridge& br = world.bridge;
    if (!br.present) return;
    const int remain = static_cast<int>(br.width) - static_cast<int>(br.removed);
    for (int i = 0; i < remain; ++i) {
        const int x = static_cast<int>(br.x + i) * 16;
        const int y = static_cast<int>(br.y) * 16;
        // Flat bridge plank: orange top rail, brown deck, charcoal underside.
        renderer.drawFilledRectangle(x, y, 16, 4, kColOrange);
        renderer.drawFilledRectangle(x, y + 4, 16, 8, kColBrown);
        renderer.drawFilledRectangle(x + 7, y + 4, 2, 8, kColCharcoal);
        renderer.drawFilledRectangle(x, y + 12, 16, 4, kColCharcoal);
    }
}

void SuperPixelrootScene::drawAxe(pr32::graphics::Renderer& renderer) {
    const rules::Axe& a = world.axe;
    if (!a.present || a.collected) return;
    const int x = static_cast<int>(a.tx) * 16;
    const int y = static_cast<int>(a.ty) * 16;
    // Flat axe: brown handle with a gray head and a white edge.
    renderer.drawFilledRectangle(x + 2, y + 8, 8, 3, kColBrown);
    renderer.drawFilledRectangle(x + 9, y + 3, 5, 8, kColGray);
    renderer.drawFilledRectangle(x + 9, y + 3, 5, 3, kColWhite);
}

void SuperPixelrootScene::drawBoss(pr32::graphics::Renderer& renderer) {
    const rules::Boss& boss = world.boss;
    if (!boss.active) return;
    // 32x32 flat Bowser drawn at (hitbox.x - 2, hitbox.y): green head/shell,
    // dark green shell back, white horns and spikes, red hair, yellow belly,
    // white eye with a black pupil and an open orange//red mouth on breath.
    // Mirrors horizontally when facing right and vertically once defeated.
    const int left = rnd(boss.x) - 2;
    const int top = rnd(boss.y);
    const bool flipX = boss.dir > 0;
    const bool flipY = boss.defeated;
    auto part = [&](int px, int py, int w, int h, Color c) {
        const int rx = flipX ? 32 - (px + w) : px;
        const int ry = flipY ? 32 - (py + h) : py;
        renderer.drawFilledRectangle(left + rx, top + ry, w, h, c);
    };
    part(14, 10, 16, 18, kColGreenDark);  // shell back
    part(18, 6, 4, 4, kColWhite);         // shell spikes
    part(24, 9, 4, 4, kColWhite);
    part(26, 16, 4, 4, kColWhite);
    part(24, 23, 4, 4, kColWhite);
    part(2, 8, 16, 14, kColGreen);        // head
    part(0, 12, 6, 8, kColGreen);         // snout
    part(6, 4, 8, 5, kColRed);            // hair
    part(3, 1, 4, 7, kColWhite);          // horns
    part(13, 1, 4, 7, kColWhite);
    part(4, 10, 5, 5, kColWhite);         // eye
    part(4, 11, 2, 3, kColBlack);
    if (boss.mouthOpen) {
        part(0, 17, 8, 4, kColRed);       // open mouth
        part(0, 17, 8, 1, kColWhite);     // teeth
    } else {
        part(0, 19, 8, 1, kColCharcoal);  // closed mouth line
    }
    part(8, 18, 10, 12, kColYellow);      // belly
    part(8, 18, 10, 2, kColOrange);
    part(2, 22, 6, 8, kColGreen);         // arm
    part(14, 26, 8, 6, kColGreen);        // leg
    part(6, 27, 6, 5, kColGreenDark);     // feet
    part(24, 27, 6, 5, kColGreenDark);
    part(2, 28, 2, 2, kColWhite);         // claws
    part(18, 29, 2, 2, kColWhite);
    part(8, 29, 2, 2, kColWhite);
    part(26, 29, 2, 2, kColWhite);
}

void SuperPixelrootScene::drawHammers(pr32::graphics::Renderer& renderer) {
    for (const rules::Hammer& h : world.hammers) {
        if (!h.active) continue;
        const int x = rnd(h.x) - 4;
        const int y = rnd(h.y) - 4;
        // Flat hammer: gray head with a white edge, brown handle.
        renderer.drawFilledRectangle(x, y, 6, 4, kColGray);
        renderer.drawFilledRectangle(x, y, 6, 2, kColWhite);
        renderer.drawFilledRectangle(x + 3, y + 4, 2, 4, kColBrown);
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
        if (e.type == rules::EnemyType::PiranhaPlant) {
            if (e.state != rules::EnemyState::Piranha || e.emerge == 0) continue;
            const uint8_t frame = static_cast<uint8_t>((e.animTicks / 12) % 2);
            const Sprite4bpp* spr = &kEnemies[kPiranhaClosed + frame];
            // 16x24 art bottom-aligned in the 16x32 cell.
            renderer.drawSprite(*spr, rnd(e.x),
                                rnd(e.y + static_cast<float>(e.h) - 32.0f), 0, false);
            continue;
        }
        const bool flip = e.dir > 0;  // art faces left
        if (e.type == rules::EnemyType::Goomba) {
            const Sprite4bpp* spr = (e.state == rules::EnemyState::Squashed)
                ? &kEnemies[kGoombaFlat]
                : &kEnemies[kGoombaWalk0 + (e.animTicks / 8) % kGoombaWalkFrames];
            renderer.drawSprite(*spr, rnd(e.x - 1.0f), rnd(e.y + static_cast<float>(e.h) - 16.0f),
                                0, flip);
        } else if (e.type == rules::EnemyType::CheepRed ||
                   e.type == rules::EnemyType::CheepGray ||
                   e.type == rules::EnemyType::Blooper) {
            uint8_t base = kCheepRed0;
            if (e.type == rules::EnemyType::CheepGray) base = kCheepGray0;
            else if (e.type == rules::EnemyType::Blooper) base = kBlooper0;
            const uint8_t frame = static_cast<uint8_t>((e.animTicks / 8) % 2);
            renderer.drawSprite(kEnemies[base + frame], rnd(e.x - 1.0f),
                                rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
        } else if (e.type == rules::EnemyType::Buzzy) {
            if (e.state == rules::EnemyState::Walk) {
                const Sprite4bpp* spr =
                    &kEnemies[kBuzzyWalk0 + (e.animTicks / 8) % 2];
                renderer.drawSprite(*spr, rnd(e.x - 1.0f),
                                    rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
            } else {
                const uint8_t frame = (e.state == rules::EnemyState::ShellMoving)
                    ? static_cast<uint8_t>((e.animTicks / 2) % 2)
                    : 0;
                renderer.drawSprite(kEnemies[kBuzzyShell0 + frame],
                                    rnd(e.x - 1.0f),
                                    rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
            }
        } else if (e.type == rules::EnemyType::HammerBro) {
            // SMB1 state d3 (hammer throw pose) while the held hammer waits
            // above the head; otherwise the walk cycle. Art is 16x24 in a
            // 16x32 cell, bottom-aligned.
            bool pose = false;
            for (const rules::Hammer& hm : world.hammers) {
                if (hm.active && hm.holdTicks > 0 && hm.owner == i) {
                    pose = true;
                    break;
                }
            }
            const uint8_t base = pose ? kHammerBroThrow0 : kHammerBroWalk0;
            const uint8_t frame = static_cast<uint8_t>((e.animTicks / 8) % 2);
            renderer.drawSprite(kEnemies[base + frame], rnd(e.x - 1.0f),
                                rnd(e.y + static_cast<float>(e.h) - 32.0f), 0, flip);
        } else if (e.type == rules::EnemyType::Spiny) {
            // Egg frames while falling (spinyEgg), then the Spiny walk frames.
            const uint8_t base = e.spinyEgg ? kSpinyEgg0 : kSpinyWalk0;
            const uint8_t frame = static_cast<uint8_t>((e.animTicks / 8) % 2);
            renderer.drawSprite(kEnemies[base + frame], rnd(e.x - 1.0f),
                                rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
        } else if (e.type == rules::EnemyType::Lakitu) {
            // SMB1 EnemyGfxHandler: alternate raised-arm frame during the last
            // $10 ticks of the FrenzyEnemyTimer. Art is 16x24 in a 16x32 cell.
            const bool pose = e.lakituEggTimer > 0 &&
                e.lakituEggTimer <= rules::World::kLakituThrowPoseTicks;
            renderer.drawSprite(kEnemies[pose ? kLakitu1 : kLakitu0],
                                rnd(e.x - 1.0f),
                                rnd(e.y + static_cast<float>(e.h) - 32.0f), 0, flip);
        } else if (e.type == rules::EnemyType::BulletBill) {
            renderer.drawSprite(kEnemies[kBulletBill], rnd(e.x - 1.0f),
                                rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
        } else {
            const bool red = (e.type == rules::EnemyType::RedKoopa);
            if (e.state == rules::EnemyState::Walk) {
                // Koopa art is 16x24 (NES size) bottom-aligned in its 16x32
                // cell, so the 24 px hitbox lines up with the feet and cap.
                uint8_t base = red ? kKoopaRedWalk0 : kKoopaWalk0;
                if (e.type == rules::EnemyType::ParatroopaGreen ||
                    e.type == rules::EnemyType::ParatroopaGreenFly) {
                    base = kKoopaParaWalk0;
                }
                if (e.type == rules::EnemyType::ParatroopaRed) base = kKoopaRedParaWalk0;
                const Sprite4bpp* spr =
                    &kEnemies[base + (e.animTicks / 8) % kKoopaWalkFrames];
                renderer.drawSprite(*spr, rnd(e.x - 1.0f),
                                    rnd(e.y + static_cast<float>(e.h) - 32.0f), 0, flip);
            } else {
                const uint8_t frame = (e.state == rules::EnemyState::ShellMoving)
                    ? static_cast<uint8_t>((e.animTicks / 2) % kShellSpinFrames)
                    : 0;
                const uint8_t base = red ? kShellRed0 : kShellSpin0;
                const Sprite4bpp* spr = &kEnemies[base + frame];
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
            case rules::ItemType::Star:
                spr = &kItems[kItemStar];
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

void SuperPixelrootScene::drawFireworks(pr32::graphics::Renderer& renderer) {
    static constexpr int8_t kDx[8] = {1, 1, 0, -1, -1, -1, 0, 1};
    static constexpr int8_t kDy[8] = {0, -1, -1, -1, 0, 1, 1, 1};
    for (const rules::Firework& fw : world.fireworks) {
        if (!fw.active) continue;
        const int cx = rnd(fw.x);
        const int cy = rnd(fw.y);
        const int t = fw.timer;
        const Color col = t < 10 ? kColYellow : (t < 20 ? kColOrange : kColWhite);
        const int r = 2 + t / 2;
        for (int i = 0; i < 8; ++i) {
            renderer.drawFilledRectangle(cx + kDx[i] * r - 2, cy + kDy[i] * r - 2,
                                         4, 4, col);
            if (t < 8) {
                renderer.drawFilledRectangle(cx + kDx[i] * (r / 2) - 1,
                                             cy + kDy[i] * (r / 2) - 1,
                                             2, 2, kColWhite);
            }
        }
        renderer.drawFilledRectangle(cx - 2, cy - 2, 4, 4, col);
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
    using namespace assets::player_sprites;
    const rules::PlayerState& p = world.player;
    if (!p.visible) return;
    if (p.invulnerable && ((p.invulnTimer / 4) % 2 == 0)) return;

    bool useBig = p.big;
    if (world.phase == rules::Phase::Growing) {
        useBig = ((p.animTicks / 4) % 2) == 0;
    } else if (world.phase == rules::Phase::Shrinking) {
        useBig = ((p.animTicks / 4) % 2) != 0;
    }

    uint8_t slot = p.fire ? 1 : 0;
    // Starman: flash the hero by alternating the normal and fire palettes.
    if (p.starTicks > 0) slot = ((animCounter / 3) % 2) ? 1 : 0;

    // Resolve the SMB1 state to a logical pose; PlayerSprites owns the frame
    // bank lookup, mirroring and foot anchor. Walk/run frames are indexed by
    // ground distance (animDistance) instead of animTicks, so the cycle is
    // locked to the ground covered at crawl, walk and run speed alike.
    PlayerFrame frame;
    if (world.phase == rules::Phase::Dying) {
        frame = frameFor(PlayerPose::Dead, false, p.facingRight, 0);
    } else if (world.phase == rules::Phase::FlagSlide) {
        frame = frameFor(PlayerPose::Climb, useBig, p.facingRight,
                         static_cast<uint8_t>((p.animTicks / 4) % kClimbFrames));
    } else if (world.phase == rules::Phase::FlagWalk) {
        // Walk to the castle door along the ground.
        frame = frameFor(PlayerPose::Walk, useBig, p.facingRight,
                         static_cast<uint8_t>((p.animTicks / 6) % kWalkFrames));
    } else if (p.climbing) {
        frame = frameFor(PlayerPose::Climb, useBig, p.facingRight,
                         static_cast<uint8_t>((p.animTicks / 4) % kClimbFrames));
    } else if (useBig && p.crouching) {
        frame = frameFor(PlayerPose::Crouch, true, p.facingRight, 0);
    } else if (world.phase == rules::Phase::Playing && !p.onGround) {
        frame = frameFor(PlayerPose::Jump, useBig, p.facingRight,
                         jumpFrameFor(p.vy));
    } else if (world.phase == rules::Phase::Playing && p.skidding) {
        frame = frameFor(PlayerPose::Skid, useBig, p.facingRight, 0);
    } else if (world.phase == rules::Phase::PipeWarp) {
        frame = frameFor(PlayerPose::Walk, useBig, p.facingRight,
                         static_cast<uint8_t>((p.animTicks / 6) % kWalkFrames));
    } else if (world.phase == rules::Phase::Playing &&
               std::fabs(p.vx) > 0.1f) {
        const uint8_t index = distanceFrameIndex(p.animDistance);
        const PlayerPose pose = std::fabs(p.vx) > 1.6f ? PlayerPose::Run
                                                        : PlayerPose::Walk;
        frame = frameFor(pose, useBig, p.facingRight, index);
    } else {
        frame = frameFor(PlayerPose::Idle, useBig, p.facingRight,
                         static_cast<uint8_t>((p.animTicks / 32) % kIdleFrames));
    }

    if (frame.sprite == nullptr) return;
    // The frame's feet baseline (footY from its top edge) lands on the hitbox
    // feet; the small hero is 16 px wide (art centred on the 12 px hitbox).
    const float feetY = p.y + static_cast<float>(p.height);
    renderer.drawSprite(*frame.sprite, rnd(p.x - 2.0f),
                        rnd(feetY - static_cast<float>(frame.footY)),
                        slot, frame.flipX);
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
    renderer.drawText(world.def().label, 152, 22, kColWhite, 1, font);

    renderer.drawText("TIME", 200, 12, kColWhite, 1, font);
    std::snprintf(buf, sizeof(buf), "%03u", static_cast<unsigned>(world.timeLeft));
    renderer.drawText(buf, 208, 22, kColWhite, 1, font);

    // Lives are shown at the bottom-left while playing.
    std::snprintf(buf, sizeof(buf), "LIVES x%u", static_cast<unsigned>(world.lives));
    renderer.drawText(buf, 8, 228, kColGray, 1, font);

    // Debug invincibility indicator (bottom-right, toggled by Select).
    if (world.debugInvincible()) {
        renderer.drawText("DEBUG", 192, 228, kColYellow, 1, font);
    }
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
