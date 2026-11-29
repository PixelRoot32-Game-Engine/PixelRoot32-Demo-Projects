#include "game/scenes/RaceScene.h"

#include <cstdio>
#include <cstring>

#include <core/Engine.h>
#include <core/Log.h>
#include <graphics/Color.h>

#include "game/assets/Car.h"
#include "game/assets/Rival.h"
#include "game/audio/AudioDirector.h"
#include "game/rules/Controls.h"
#include "game/rules/Levels.h"
#include "game/rules/Palette.h"
#include "game/rules/RoadTraffic.h"
#include "game/rules/Session.h"
#include "game/scenes/TitleScene.h"
#include "generated/circuits.h"
#include "generated/car.h"

namespace pr32 = pixelroot32;

extern pr32::core::Engine engine;

namespace f1 {

namespace gfx = pr32::graphics;
using gfx::Color;
namespace logging = pr32::core::logging;

namespace {

/// The car sits this far above the bottom edge, so its tyres read as resting on
/// the nearest road row rather than on the frame's border.
constexpr int kCarFootingPx = 2;

#if defined(PLATFORM_NATIVE)
/// Frames per profiling window: two seconds at 60 Hz, long enough to be an
/// average and short enough to see a change while tuning.
constexpr int kProfileFrames = 120;
#endif

/// How long GO stays on screen after the lights go out, in ms.
constexpr std::int32_t kGoMs = 600;

constexpr int kSwatchSize = 20;
constexpr int kSwatchGap = 4;
constexpr int kSwatchColumns = 4;

constexpr const char* kRoleNames[palette::kRoleCount] = {
    "SKY",   "GRASS",  "ASPHALT", "KERB",     "CENTRE", "INK",
    "CAR",   "AMBER",  "BLUE",    "GREEN",    "HILLFAR", "HILLNEAR",
};

} // namespace

void RaceScene::beginLevel(int level) {
    if (level < 0) {
        level = 0;
    }
    if (level >= levels::kLevelCount) {
        level = levels::kLevelCount - 1;
    }
    level_ = level;
}

void RaceScene::init() {
    auto& renderer = engine.getRenderer();
    road_.bind(renderer.getDrawSurface(), renderer.getLogicalWidth(),
               renderer.getLogicalHeight());

    // The level decides where the race starts: level 1 opens on circuit 1,
    // level 2 on circuit 3 and level 3 on circuit 6, and the ranges overlap by
    // two circuits because that is what the manual describes.
    circuitIndex_ = levels::kLevels[level_].first;
    circuit_ = &circuits::kCircuits[circuitIndex_];
    buildMap();
    drive_.start(*circuit_, isLastOfLevel(circuitIndex_));
    drive_.race.armCountdown();
    outro_.clear();
    lastBeepSecond_ = -1;
    goMs_ = 0;

    // The race has the screen now, so the menu's music stops here rather than in
    // the title scene: whichever route brought us to this scene, this is the
    // frame that knows the title is gone.
    AudioDirector::instance().stopTitle();
    AudioDirector::instance().reset();
}

void RaceScene::update(unsigned long deltaTime) {
    Scene::update(deltaTime);
    drive(static_cast<std::int32_t>(deltaTime));
}

void RaceScene::drive(std::int32_t dt) {
    auto& input = engine.getInputManager();

    // One line decides how a button is read, and it reads a *held* state. This
    // is the seam that bit once: with `isButtonPressed` here, held A produced a
    // single frame of thrust, the car sat at 0 km/h and the road never moved,
    // while every rule test stayed green. `controls::readPad` owns the mapping;
    // `test_drive` owns the mapping's tests and guards this file's source.
    const PadState pad = controls::readPad([&input](std::uint8_t button) {
        return input.isButtonDown(button);
    });

    // The audio layer needs two edges the rules do not report: `Crash::start()`
    // returns nothing, and crossing the line is a change of lap counter. Both
    // are captured before the step and compared after it -- the only way a scene
    // with no event bus can see them without making the rules grow one.
    const bool wasCrashing = drive_.crash.active();
    const std::uint8_t lapBefore = drive_.race.lap;
    const RaceState stateBefore = drive_.race.state;

    if (outro_.active()) {
        // The circuit is over: nothing drives any more. The frame's time goes to
        // the sequence instead, which is what freezes the camera on the line
        // while the car recedes -- the drive's step also owns the clock, the
        // traffic and the crash timer, and none of those belong to a car that is
        // no longer racing.
        outro_.step(dt);
    } else {
        drive_.step(pad, dt, *circuit_);
        if (stateBefore == RaceState::Running && drive_.race.state == RaceState::Finished) {
            outro_.start();
        }
    }

    auto& audio = AudioDirector::instance();
    audio.update(dt > 0 ? static_cast<unsigned long>(dt) : 0UL);
    if (!wasCrashing && drive_.crash.active()) {
        audio.playCue(audio_cues::Cue::Crash);
    }
    if (drive_.race.lap != lapBefore) {
        audio.playCue(audio_cues::Cue::Lap);
    }
    if (stateBefore == RaceState::Running && drive_.race.state == RaceState::Finished) {
        audio.playCue(audio_cues::Cue::Finish);
    }
    // The engine note follows the number the tachometer already shows, and stops
    // the moment the car is not the driver's: a stall, a dead clock and a pause
    // all take it away, because all three take the car away.
    audio.driveEngine(drive_.race.state == RaceState::Running && !drive_.crash.active() &&
                          !drive_.paused && drive_.race.countdownMs == 0,
                      drive_.gears.percentOfTop());

    // The start lights are heard, not just seen: one beep per second, and the
    // same beep on GO, which also starts the flash. The edge is the second the
    // clock would print, so the sound and the digits cannot drift.
    const int beepSecond = drive_.race.countdownSeconds();
    if (beepSecond != lastBeepSecond_) {
        if (beepSecond > 0) {
            audio.playCue(audio_cues::Cue::Beep);
        } else if (lastBeepSecond_ > 0) {
            audio.playCue(audio_cues::Cue::Beep);
            goMs_ = kGoMs;
        }
        lastBeepSecond_ = beepSecond;
    }
    if (goMs_ > 0 && !drive_.paused && dt > 0) {
        goMs_ -= dt;
        if (goMs_ < 0) {
            goMs_ = 0;
        }
    }

    // The score that survives the race is the one the title shows back: a TOP
    // held in memory, because the demo still persists nothing.
    if (stateBefore == RaceState::Running && drive_.race.state != RaceState::Running) {
        session::recordScore(drive_.race.score());
    }

    // Start and Select are toggles, so they are edges on purpose. Both are read
    // here, and nowhere else: the source guard in `test_drive` allows an edge
    // query for these two buttons only, because every other control is a level.
    const bool select = input.isButtonPressed(controls::kSelect);
    if (select && !selectHeld_) {
        // While paused, Select is the colour probe: it is the one moment a
        // player or a reviewer would want to check the panel's colours without
        // the road moving. While driving, it is the mute.
        if (drive_.paused) {
            probe_ = !probe_;
        } else {
            audio.setEnabled(!audio.isEnabled());
        }
    }
    selectHeld_ = select;

    const bool start = input.isButtonPressed(controls::kStart);
    if (start && !startHeld_) {
        // One button, three meanings, split by what the race is doing: a dead
        // clock leaves the level, the end-of-circuit sequence skips ahead, and a
        // race that is still being run is paused.
        if (drive_.race.state == RaceState::TimedOut) {
            // Time up is the end of the level, not a step to the next circuit:
            // the original sends you back to the menu, and the fifth circuit's
            // endless clock only ever ends here.
            drive_.paused = false;
            returnToTitle();
        } else if (outro_.active()) {
            // One press moves the sequence on, never past it: skipping the drive
            // still leaves the plaque its reading time.
            outro_.skip();
        } else {
            drive_.paused = !drive_.paused;
        }
    }
    startHeld_ = start;

    // The plaque has had its time: clear the sequence before the next race, or
    // the new circuit would open on a phase nobody started. A level with no
    // circuit after this one leaves as soon as the car has gone: there is
    // nothing to name, and an empty plaque would be two seconds of nothing.
    if (outro_.done() ||
        (outro_.phase == Outro::Phase::Plaque && nextCircuitNumber() <= 0)) {
        outro_.clear();
        nextCircuit();
    }
}

void RaceScene::nextCircuit() {
    if (circuits::kCount <= 0) {
        return;
    }

    const levels::Level& window = levels::kLevels[level_];
    const int slot = levels::slotOf(window, static_cast<std::uint8_t>(circuitIndex_));
    if (slot < 0 || slot + 1 >= window.count) {
        // The level is over -- or the car is on a circuit the level does not
        // run, which the level table should have made impossible. Either way the
        // way out is the same: back to the title, where another level is one
        // press away. There is no results screen yet (F5's remainder).
        returnToTitle();
        return;
    }

    circuitIndex_ = levels::circuitIndex(window, static_cast<std::uint8_t>(slot + 1));
    circuit_ = &circuits::kCircuits[circuitIndex_];
    buildMap();
    drive_.start(*circuit_, isLastOfLevel(circuitIndex_));
    drive_.race.armCountdown();
    outro_.clear();
    lastBeepSecond_ = -1;
    goMs_ = 0;
    // A cooldown earned on the last circuit must not silence this one.
    AudioDirector::instance().reset();
}

int RaceScene::nextCircuitNumber() const {
    if (circuit_ == nullptr || circuits::kCount <= 0) {
        return 0;
    }
    // The same walk `nextCircuit` makes, asked before it happens: the plaque has
    // to name the circuit the scene is about to start, and the last circuit of a
    // level has no name to show.
    const levels::Level& window = levels::kLevels[level_];
    const int slot = levels::slotOf(window, static_cast<std::uint8_t>(circuitIndex_));
    if (slot < 0 || slot + 1 >= window.count) {
        return 0;
    }
    return static_cast<int>(levels::circuitIndex(window, static_cast<std::uint8_t>(slot + 1))) + 1;
}

bool RaceScene::isLastOfLevel(int circuitIndex) const {
    const levels::Level& window = levels::kLevels[level_];
    const int slot = levels::slotOf(window, static_cast<std::uint8_t>(circuitIndex));
    return slot >= 0 && slot + 1 == window.count;
}

void RaceScene::returnToTitle() {
    if (title_ == nullptr) {
        return;
    }
    engine.setScene(title_);
    // The menu's music starts on the frame the menu arrives: the title scene is
    // a painter and a selector, and giving it the transport would be a second
    // place that knows what a MusicPlayer is.
    AudioDirector::instance().playTitle();
}

void RaceScene::buildMap() {
#if defined(PLATFORM_NATIVE)
    // Once per circuit, not per frame: the walk is 512 segments sampled into 96
    // points, and it lands on the frame where the circuit changes, so its cost
    // is a hitch rather than a rate. Billed here so the hitch is a number.
    const ProfileClock::time_point start = ProfileClock::now();
#endif
    minimap::build(*circuit_, map_);
#if defined(PLATFORM_NATIVE)
    const double us = std::chrono::duration<double, std::micro>(ProfileClock::now() - start)
                          .count();
    // Through the engine's logger, not printf: native defines
    // PIXELROOT32_DEBUG_MODE, and with it off the demo says nothing rather than
    // writing outside the engine's one output path.
    logging::log(logging::LogLevel::Profiling,
                 "minimap built for circuit %d in %.1f us", circuitIndex_ + 1, us);
#endif
}

void RaceScene::draw(gfx::Renderer& renderer) {
    if (circuit_ == nullptr) {
        return;
    }

#if defined(PLATFORM_NATIVE)
    const ProfileClock::time_point frameStart = ProfileClock::now();
    if (profileFrames_ > 0) {
        frameMsAccum_ +=
            std::chrono::duration<double, std::milli>(frameStart - lastFrame_).count();
    }
    lastFrame_ = frameStart;
#endif

    // The camera is where the car is on the lap, and most of where it is across
    // the road: the eye takes the lateral travel with it and the road slides
    // under the car, which is what makes a corner sweep past instead of sitting
    // at the horizon.
    const road::Camera camera{drive_.zQ8, road::eyeXQ8(drive_.carXQ8)};
    road_.draw(*circuit_, camera);

    // Traffic goes on the road it belongs to -- same walk, same rows, same bend
    // -- and under the car, which is drawn afterwards. The plan is far to near,
    // so drawing it in order is the depth buffer.
    road::RivalPlan plan;
    road::planRivals(plan, road_.projection(), *circuit_, camera, drive_.traffic);
    for (int i = 0; i < plan.count; ++i) {
        const road::PlacedRival& placed = plan.items[i];
        renderer.drawSprite(assets::rivalSprite(placed.rival->palette, placed.tier), placed.x,
                            placed.y);
    }

    const int dot = minimap::indexAt(*circuit_, drive_.zQ8);

#if defined(PLATFORM_NATIVE)
    const ProfileClock::time_point hudStart = ProfileClock::now();
    drawMsAccum_ +=
        std::chrono::duration<double, std::milli>(hudStart - frameStart).count();
#endif
    hud_.drawBand(renderer, renderer.getLogicalWidth(), drive_.race, drive_.gears);
#if defined(PLATFORM_NATIVE)
    const ProfileClock::time_point mapStart = ProfileClock::now();
#endif
    hud_.drawMinimap(renderer, renderer.getLogicalWidth(), map_, dot, drive_.paused);
#if defined(PLATFORM_NATIVE)
    const ProfileClock::time_point hudEnd = ProfileClock::now();
    mapUsAccum_ += std::chrono::duration<double, std::micro>(hudEnd - mapStart).count();
    hudUsAccum_ += std::chrono::duration<double, std::micro>(hudEnd - hudStart).count();
    if (++profileFrames_ >= kProfileFrames) {
        const double roadMs = drawMsAccum_ / kProfileFrames;
        const double hudMs = hudUsAccum_ / kProfileFrames / 1000.0;
        const double mapUs = mapUsAccum_ / kProfileFrames;
        const double frameMs =
            profileFrames_ > 1 ? frameMsAccum_ / (profileFrames_ - 1) : 0.0;
        logging::log(logging::LogLevel::Profiling,
                     "f1 profile: road draw %.2f ms, hud %.3f ms, of which the map "
                     "is %.2f us (%.3f%% of the frame), frame %.2f ms (%.1f fps), "
                     "road+hud is %.1f%% of the frame",
                     roadMs, hudMs, mapUs,
                     frameMs > 0.0 ? 0.1 * mapUs / frameMs : 0.0, frameMs,
                     frameMs > 0.0 ? 1000.0 / frameMs : 0.0,
                     frameMs > 0.0 ? 100.0 * (roadMs + hudMs) / frameMs : 0.0);
        drawMsAccum_ = 0.0;
        hudUsAccum_ = 0.0;
        mapUsAccum_ = 0.0;
        frameMsAccum_ = 0.0;
        profileFrames_ = 0;
    }
#endif

    if (outro_.active()) {
        // The car that just crossed the line is not the driver's car any more:
        // it is a picture on a road that is narrowing under it, so it is placed
        // with the rivals' own tiers -- palette 0 is the player's red livery --
        // and simply not drawn once its top row is above the horizon.
        const road::AheadPlacement receding =
            road::placeAhead(road_.projection(), *circuit_, camera, outro_.carAheadQ8(),
                             drive_.carXQ8);
        if (receding.visible) {
            renderer.drawSprite(assets::rivalSprite(0, receding.tier), receding.x, receding.y);
        }
    } else {
        drawCar(renderer);
    }

    Scene::draw(renderer);

    if (drive_.race.countdownMs > 0) {
        drawStartLights(renderer);
    } else if (goMs_ > 0) {
        drawGo(renderer);
    } else if (drive_.race.state == RaceState::TimedOut) {
        drawBanner(renderer, "GAME OVER", "PRESS START");
    }

    // The plaque comes after the HUD and after the scene's own entities, because
    // it is the last thing the frame says: the circuit behind the car is over.
    if (outro_.phase == Outro::Phase::Plaque) {
        drawPlaque(renderer);
    }

    if (probe_) {
        drawProbe(renderer);
    }
}

void RaceScene::drawStartLights(gfx::Renderer& renderer) {
    const int width = renderer.getLogicalWidth();
    const int cx = width / 2;
    const int top = 92;

    renderer.drawFilledRectangle(cx - 42, top, 84, 44, Color::Black);
    renderer.drawRectangle(cx - 42, top, 84, 44, Color::White);

    // Three lamps fill as the seconds pass; the digits are the same number the
    // beep is cut on.
    const int lit = 3 - drive_.race.countdownSeconds();
    for (int lamp = 0; lamp < 3; ++lamp) {
        const int x = cx - 30 + lamp * 22;
        renderer.drawRectangle(x, top + 6, 12, 12, Color::White);
        if (lamp < lit) {
            renderer.drawFilledRectangle(x + 2, top + 8, 8, 8, Color::Red);
        }
    }

    // One digit by construction, so the buffer is one digit: a snprintf here
    // would make the panel's narrowing checker argue about a number this rule
    // cannot produce.
    const int seconds = drive_.race.countdownSeconds();
    const char digit[2] = {static_cast<char>('0' + (seconds < 0 ? 0 : (seconds > 9 ? 9 : seconds))),
                           '\0'};
    renderer.drawText(digit, cx - 8, top + 24, Color::White, 2);
}

void RaceScene::drawGo(gfx::Renderer& renderer) {
    const int width = renderer.getLogicalWidth();
    const int cx = width / 2;
    renderer.drawFilledRectangle(cx - 26, 96, 52, 30, Color::Black);
    renderer.drawRectangle(cx - 26, 96, 52, 30, Color::White);
    renderer.drawText("GO", cx - 17, 104, Color::Green, 2);
}

void RaceScene::drawBanner(gfx::Renderer& renderer, const char* text, const char* hint) {
    const int width = renderer.getLogicalWidth();
    const int cells = static_cast<int>(std::strlen(text));
    const int boxWidth = cells * 6 + 16;
    const int x = (width - boxWidth) / 2;

    renderer.drawFilledRectangle(x, 100, boxWidth, 30, Color::Black);
    renderer.drawRectangle(x, 100, boxWidth, 30, Color::White);
    renderer.drawText(text, x + 8, 106, Color::White, 1);
    renderer.drawText(hint, x + 8, 116, Color::Yellow, 1);
}

void RaceScene::drawPlaque(gfx::Renderer& renderer) {
    hud_.drawPlaque(renderer, renderer.getLogicalWidth(), renderer.getLogicalHeight(),
                    nextCircuitNumber());
}

void RaceScene::drawCar(gfx::Renderer& renderer) {
    const road::Projection& projection = road_.projection();
    // The car is placed against the nearest road row: that is the widest point
    // of the road, so its edges are the ones the car has to stay between. The
    // row's centre already carries the eye's shear, so the car is drawn against
    // the tarmac it is actually on rather than against the frame's middle.
    const int halfBottom = projection.halfWidth(projection.rows - 1);
    const road::Camera camera{drive_.zQ8, road::eyeXQ8(drive_.carXQ8)};
    const int x = road::carColumn(road::bottomCentre(projection, camera), halfBottom,
                                  generated::kCarWidth / 2, drive_.carXQ8);
    const int y = renderer.getLogicalHeight() - generated::kCarHeight - kCarFootingPx;

    // A car that has just hit something is not a car: it is a burst of squares
    // at the same place, which is all the original showed for three frames.
    if (drive_.crash.state() == CrashState::Blast) {
        drawBlast(renderer, x, y);
        return;
    }

    const assets::Sprite4bpp* frame = &assets::kCarCentre;
    if (drive_.steer < 0) {
        frame = &assets::kCarLeft;
    } else if (drive_.steer > 0) {
        frame = &assets::kCarRight;
    }
    renderer.drawSprite(*frame, x, y);
}

void RaceScene::drawBlast(gfx::Renderer& renderer, int carX, int carY) {
    // Three frames that grow and resolve: outer burst, the car's colour, and on
    // the last frame a white core. No asset, and nothing to keep in step with
    // the art tool.
    const int frame = drive_.crash.frame();
    const int size = 14 + frame * 6;
    const int x = carX + generated::kCarWidth / 2 - size / 2;
    const int y = carY + generated::kCarHeight / 2 - size / 2;

    renderer.drawFilledRectangle(x, y, size, size, Color::Yellow);
    renderer.drawFilledRectangle(x + size / 4, y + size / 4, size / 2, size / 2, Color::Red);
    if (frame == Crash::kBlastFrames - 1) {
        renderer.drawFilledRectangle(x + size / 3, y + size / 3, size / 3, size / 3, Color::White);
    }
}

void RaceScene::drawProbe(gfx::Renderer& renderer) {
    auto& surface = road_.surface();
    const int width = renderer.getLogicalWidth();
    const int height = renderer.getLogicalHeight();

    surface.fill(0, 0, width, height, palette::rgb(palette::Role::Ink));

    const int originX = 8;
    const int originY = 22;
    for (int slot = 0; slot < palette::kRoleCount; ++slot) {
        const int column = slot % kSwatchColumns;
        const int row = slot / kSwatchColumns;
        const int x = originX + column * (kSwatchSize + kSwatchGap);
        const int y = originY + row * (kSwatchSize + kSwatchGap);
        surface.fill(x, y, kSwatchSize, kSwatchSize,
                     palette::rgb(static_cast<palette::Role>(slot)));
        renderer.drawRectangle(x - 1, y - 1, kSwatchSize + 2, kSwatchSize + 2, Color::White);
    }

    const int legendX = originX + kSwatchColumns * (kSwatchSize + kSwatchGap) + 8;
    int legendY = originY;
    for (int slot = 0; slot < palette::kRoleCount; ++slot) {
        renderer.drawText(kRoleNames[slot], legendX, legendY, Color::White, 1);
        legendY += 10;
    }

    int passed = 0;
    for (int slot = 0; slot < palette::kRoleCount; ++slot) {
        const int column = slot % kSwatchColumns;
        const int row = slot / kSwatchColumns;
        const int x = originX + column * (kSwatchSize + kSwatchGap);
        const int y = originY + row * (kSwatchSize + kSwatchGap);
        if (surface.read(x + kSwatchSize / 2, y + kSwatchSize / 2) ==
            surface.encode(palette::rgb(static_cast<palette::Role>(slot)))) {
            ++passed;
        }
    }

    char status[40];
    std::snprintf(status, sizeof(status), "PROBE %s %d/%d", passed == palette::kRoleCount ? "PASS" : "FAIL",
                  passed, palette::kRoleCount);
    renderer.drawText(status, 8, 6, Color::White, 1);
}

} // namespace f1
