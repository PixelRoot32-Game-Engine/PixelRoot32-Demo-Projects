#include "game/scenes/RaceScene.h"

#include <cstdio>

#include <core/Engine.h>
#include <graphics/Color.h>

#include "game/rules/Palette.h"
#include "generated/circuits.h"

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

// Camera speeds in Q8 segments per second. F3 replaces all of this with gears;
// here it only has to be fast enough to show the road moving and slow enough to
// see a corner coming.
constexpr std::int32_t kCruiseQ8 = 20 << 8;
constexpr std::int32_t kCoastQ8 = 7 << 8;
constexpr std::int32_t kAccelQ8 = 26 << 8;   // segments per second, per second
constexpr std::int32_t kSteerQ8 = 340;       // lateral units per second
constexpr std::int32_t kMaxLateralQ8 = 256;

/// Readout only: the original tops out at 300 km/h, so the cruise maps there.
constexpr std::int32_t kKmhPerQ8 = 15;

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
    camera_ = road::Camera{};
    speedQ8_ = 0;
}

void RaceScene::update(unsigned long deltaTime) {
    Scene::update(deltaTime);
    drive(static_cast<std::int32_t>(deltaTime));
}

void RaceScene::drive(std::int32_t dt) {
    auto& input = engine.getInputManager();

    const bool gas = input.isButtonPressed(kA) || input.isButtonPressed(kUp);
    const bool brake = input.isButtonPressed(kB) || input.isButtonPressed(kDown);
    const std::int32_t target = brake ? 0 : (gas ? kCruiseQ8 : kCoastQ8);
    const std::int32_t step = kAccelQ8 * dt / 1000;
    if (speedQ8_ < target) {
        speedQ8_ = (speedQ8_ + step < target) ? speedQ8_ + step : target;
    } else {
        speedQ8_ = (speedQ8_ - step > target) ? speedQ8_ - step : target;
    }

    int steer = 0;
    if (input.isButtonPressed(kLeft)) {
        --steer;
    }
    if (input.isButtonPressed(kRight)) {
        ++steer;
    }
    camera_.xQ8 += steer * kSteerQ8 * dt / 1000;
    if (camera_.xQ8 > kMaxLateralQ8) {
        camera_.xQ8 = kMaxLateralQ8;
    }
    if (camera_.xQ8 < -kMaxLateralQ8) {
        camera_.xQ8 = -kMaxLateralQ8;
    }

    if (speedQ8_ > 0 && circuit_ != nullptr) {
        camera_.zQ8 += static_cast<std::uint32_t>(speedQ8_ * dt / 1000);
        const std::uint32_t lapQ8 = static_cast<std::uint32_t>(circuit_->count) << 8;
        while (camera_.zQ8 >= lapQ8) {
            camera_.zQ8 -= lapQ8;
        }
    }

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
    camera_.zQ8 = 0;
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

    road_.draw(*circuit_, camera_);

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

    Scene::draw(renderer);

    if (probe_) {
        drawProbe(renderer);
        return;
    }

    // Temporary readout for F2: without a car or a HUD there is otherwise no
    // way to tell whether the camera is moving. F3 replaces it with the real
    // HUD, band and all.
    char status[32];
    std::snprintf(status, sizeof(status), "C%d %dKMH", circuitIndex_ + 1,
                  static_cast<int>(speedQ8_ * kKmhPerQ8 / 256));
    renderer.drawText(status, 4, 4, Color::White, 1);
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
