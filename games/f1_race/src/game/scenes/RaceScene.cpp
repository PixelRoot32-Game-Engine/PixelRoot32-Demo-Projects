#include "game/scenes/RaceScene.h"

#include <cstdio>

#include <core/Engine.h>
#include <graphics/Color.h>

#include "game/assets/Car.h"
#include "game/rules/Palette.h"
#include "generated/circuits.h"
#include "generated/car.h"

namespace pr32 = pixelroot32;

extern pr32::core::Engine engine;

namespace f1 {

namespace gfx = pr32::graphics;
using gfx::Color;

namespace {

// Pad indices, in the engine's order: 0 up, 1 down, 2 left, 3 right, 4 A,
// 5 B, 6 Start, 7 Select.
constexpr int kUp = 0;
constexpr int kDown = 1;
constexpr int kLeft = 2;
constexpr int kRight = 3;
constexpr int kA = 4;
constexpr int kB = 5;
constexpr int kStart = 6;
constexpr int kSelect = 7;

/// The car sits this far above the bottom edge, so its tyres read as resting on
/// the nearest road row rather than on the frame's border.
constexpr int kCarFootingPx = 2;

#if defined(PLATFORM_NATIVE)
/// Frames per profiling window: two seconds at 60 Hz, long enough to be an
/// average and short enough to see a change while tuning.
constexpr int kProfileFrames = 120;
#endif

constexpr int kSwatchSize = 20;
constexpr int kSwatchGap = 4;
constexpr int kSwatchColumns = 4;

constexpr const char* kRoleNames[palette::kRoleCount] = {
    "SKY",  "GRASS", "ASPHALT", "KERB",   "CENTRE", "INK",
    "CAR",  "AMBER", "BLUE",    "HILLFAR", "HILLNEAR",
};

} // namespace

void RaceScene::init() {
    auto& renderer = engine.getRenderer();
    road_.bind(renderer.getDrawSurface(), renderer.getLogicalWidth(),
               renderer.getLogicalHeight());
    circuitIndex_ = 0;
    circuit_ = &circuits::kCircuits[circuitIndex_];
    drive_.start(*circuit_);
}

void RaceScene::update(unsigned long deltaTime) {
    Scene::update(deltaTime);
    drive(static_cast<std::int32_t>(deltaTime));
}

void RaceScene::drive(std::int32_t dt) {
    auto& input = engine.getInputManager();

    // Six *levels*, not edges. `isButtonPressed` reports the single frame a
    // button goes down, so a pedal wired to it gives one frame of thrust and the
    // drag rule takes the car straight back to a standstill: the readout goes
    // 0, 1 km/h, 0, and the road never moves. `Drive::step` derives the shift
    // edges itself, and it is the whole loop the host suite runs.
    PadState pad;
    pad.up = input.isButtonDown(kUp);
    pad.down = input.isButtonDown(kDown);
    pad.left = input.isButtonDown(kLeft);
    pad.right = input.isButtonDown(kRight);
    pad.a = input.isButtonDown(kA);
    pad.b = input.isButtonDown(kB);

    drive_.step(pad, dt, *circuit_);

    // Start and Select are toggles, so they are edges on purpose.
    const bool select = input.isButtonPressed(kSelect);
    if (select && !selectHeld_) {
        probe_ = !probe_;
    }
    selectHeld_ = select;

    const bool start = input.isButtonPressed(kStart);
    if (start && !startHeld_) {
        nextCircuit();
    }
    startHeld_ = start;
}

void RaceScene::nextCircuit() {
    if (circuits::kCount <= 0) {
        return;
    }
    circuitIndex_ = (circuitIndex_ + 1) % circuits::kCount;
    circuit_ = &circuits::kCircuits[circuitIndex_];
    drive_.start(*circuit_);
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

    // The camera is just where the car is on the lap: the road itself never
    // slides, the car moves across it.
    road_.draw(*circuit_, road::Camera{drive_.zQ8});

#if defined(PLATFORM_NATIVE)
    drawMsAccum_ +=
        std::chrono::duration<double, std::milli>(ProfileClock::now() - frameStart).count();
    if (++profileFrames_ >= kProfileFrames) {
        const double drawMs = drawMsAccum_ / kProfileFrames;
        const double frameMs =
            profileFrames_ > 1 ? frameMsAccum_ / (profileFrames_ - 1) : 0.0;
        std::printf("f1 profile: road draw %.2f ms, frame %.2f ms (%.1f fps), "
                    "road is %.1f%% of the frame\n",
                    drawMs, frameMs, frameMs > 0.0 ? 1000.0 / frameMs : 0.0,
                    frameMs > 0.0 ? 100.0 * drawMs / frameMs : 0.0);
        std::fflush(stdout);
        drawMsAccum_ = 0.0;
        frameMsAccum_ = 0.0;
        profileFrames_ = 0;
    }
#endif

    drawCar(renderer);
    hud_.draw(renderer, renderer.getLogicalWidth(), drive_.race, drive_.gears);

    Scene::draw(renderer);

    if (probe_) {
        drawProbe(renderer);
    }
}

void RaceScene::drawCar(gfx::Renderer& renderer) {
    const road::Projection& projection = road_.projection();
    // The car is placed against the nearest road row: that is the widest point
    // of the road, so its edges are the ones the car has to stay between.
    const int halfBottom = projection.halfWidth(projection.rows - 1);
    const int x = road::carColumn(projection.centreX, halfBottom,
                                  generated::kCarWidth / 2, drive_.carXQ8);
    const int y = renderer.getLogicalHeight() - generated::kCarHeight - kCarFootingPx;

    const assets::Sprite4bpp* frame = &assets::kCarCentre;
    if (drive_.steer < 0) {
        frame = &assets::kCarLeft;
    } else if (drive_.steer > 0) {
        frame = &assets::kCarRight;
    }
    renderer.drawSprite(*frame, x, y);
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
