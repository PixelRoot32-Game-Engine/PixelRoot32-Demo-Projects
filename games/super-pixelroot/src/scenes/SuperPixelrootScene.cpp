#include "scenes/SuperPixelrootScene.h"

#include <cmath>
#if defined(PLATFORM_NATIVE)
#include <chrono>
#endif
#if defined(PIXELROOT32_DEBUG_MODE) && !defined(PLATFORM_BENCH)
#include <core/Log.h>
#endif

#include <core/Engine.h>
#include <audio/AudioTypes.h>
#include <input/InputManager.h>

#include "GameConstants.h"
#include "assets/SpritePalette.h"
#include "scenes/SuperPixelrootPalette.h"
#include "generated/audio/smb_overworld.h"

namespace pr32 = pixelroot32;

// Provided by the platform file (platforms/*.h). Never create a second Engine.
extern pr32::core::Engine engine;

namespace superpixelroot {

namespace {

using pr32::math::Vector2;

using namespace palette;  // kCol*, sc(), rnd(), mask bits, isSkyTheme

#if defined(PLATFORM_NATIVE) && !defined(PLATFORM_BENCH)
using FrameClock = std::chrono::steady_clock;
#endif

#if defined(PLATFORM_NATIVE) && !defined(PLATFORM_BENCH) && defined(PIXELROOT32_DEBUG_MODE)
// Native FPS / pacing log (pixelroot32::core::logging): once per second
// prints the real frame rate, interval spread, update cost and how many
// 60 Hz rules ticks each frame actually ran (ticks[0..5]). A healthy
// 60 Hz loop shows ~60 fps, every frame in ticks[1] and no long frames.
void logFrameStats(bool firstFrame, uint64_t elapsedMicros, int ticks,
                   unsigned long deltaTime, FrameClock::time_point frameStart) {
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
}
#endif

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

}  // namespace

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
    logFrameStats(firstFrame, elapsedMicros, ticks, deltaTime, frameStart);
#endif
}

rules::InputState SuperPixelrootScene::readInput() const {
    rules::InputState in;
    if (inputOverride_ != nullptr) {
        return *inputOverride_;
    }
    auto& im = engine.getInputManager();
    in.left = im.isButtonDown(BTN_LEFT);
    in.right = im.isButtonDown(BTN_RIGHT);
    in.up = im.isButtonDown(BTN_UP);
    in.down = im.isButtonDown(BTN_DOWN);
    in.jump = im.isButtonDown(BTN_A);
    in.run = im.isButtonDown(BTN_B);
    in.start = im.isButtonDown(BTN_START);
    in.select = im.isButtonDown(BTN_SELECT);
    return in;
}

void SuperPixelrootScene::runOneTick() {
#ifdef SUPER_PIXELROOT_PROFILE
    const uint32_t profTick0 = profileMicros();
#endif
    const rules::InputState in = readInput();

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

}  // namespace superpixelroot

