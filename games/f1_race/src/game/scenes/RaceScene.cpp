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

/// Lateral travel per second, in the same -256..256 units as `carXQ8_`: the
/// full width of the road takes about 0.8 s, which is the weave the cabinet has
/// -- quick enough to dodge a kerb, slow enough to aim. It is a rate, not a
/// step per press: holding the direction is what moves the car.
constexpr std::int32_t kSteerQ8 = 640;
constexpr std::int32_t kMaxLateralQ8 = 256;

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
    camera_ = road::Camera{};
    carXQ8_ = 0;
    steer_ = 0;
    gears_.reset();
    race_.start(*circuit_);
}

void RaceScene::update(unsigned long deltaTime) {
    Scene::update(deltaTime);
    drive(static_cast<std::int32_t>(deltaTime));
}

void RaceScene::drive(std::int32_t dt) {
    auto& input = engine.getInputManager();

    // Up and Down are the gear lever, not the throttle: the whole point of the
    // phase is that speed comes from two pedals and two gears.
    //
    // Every control here is a *level*, not an edge. `isButtonPressed` reports
    // the single frame a button goes down, which for a pedal means one frame of
    // thrust and then the drag rule pulling the car back to a standstill -- the
    // car reads 0, tickles 1 km/h and drops to 0 again. The gearbox derives its
    // own edges from these levels, so holding a shift still shifts once.
    Driving request;
    request.throttle = input.isButtonDown(kA);
    request.brake = input.isButtonDown(kB);
    request.shiftUp = input.isButtonDown(kUp);
    request.shiftDown = input.isButtonDown(kDown);

    int steer = 0;
    if (input.isButtonDown(kLeft)) {
        --steer;
    }
    if (input.isButtonDown(kRight)) {
        ++steer;
    }
    steer_ = steer;
    carXQ8_ += steer * kSteerQ8 * dt / 1000;
    if (carXQ8_ > kMaxLateralQ8) {
        carXQ8_ = kMaxLateralQ8;
    }
    if (carXQ8_ < -kMaxLateralQ8) {
        carXQ8_ = -kMaxLateralQ8;
    }

    // A stopped clock stops the car where it is: the pedals do nothing, the
    // speed is zeroed and the gear is kept, so the next circuit still starts in
    // LOW. Stepping the gearbox here as well would let a held throttle pull the
    // car along a frozen lap.
    if (race_.state != RaceState::Running) {
        gears_.halt();
    } else {
        gears_.step(request, dt);
    }

    const std::int32_t travelledQ8 = gears_.speedQ8() * dt / 1000;
    race_.advance(dt, travelledQ8);

    if (travelledQ8 > 0 && circuit_ != nullptr) {
        camera_.zQ8 += static_cast<std::uint32_t>(travelledQ8);
        const std::uint32_t lapQ8 = static_cast<std::uint32_t>(circuit_->count) << 8;
        while (camera_.zQ8 >= lapQ8) {
            camera_.zQ8 -= lapQ8;
            // Nothing else happens on the line: the car keeps its speed and the
            // second lap starts from the same place.
            race_.crossLine(*circuit_);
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
    carXQ8_ = 0;
    steer_ = 0;
    gears_.reset();
    race_.start(*circuit_);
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

    drawCar(renderer);
    hud_.draw(renderer, renderer.getLogicalWidth(), race_, gears_);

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
                                  generated::kCarWidth / 2, carXQ8_);
    const int y = renderer.getLogicalHeight() - generated::kCarHeight - kCarFootingPx;

    const assets::Sprite4bpp* frame = &assets::kCarCentre;
    if (steer_ < 0) {
        frame = &assets::kCarLeft;
    } else if (steer_ > 0) {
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
