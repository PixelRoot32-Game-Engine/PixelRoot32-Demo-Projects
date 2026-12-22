#pragma once

#include <cstdint>

namespace superpixelroot::rules {

/**
 * @file SmbPhysics.h
 * @brief Super Mario Bros. player movement numbers and the grounded motion
 *        step that turns one 60 Hz input sample into velocities.
 *
 * The rules layer owns the SMB numbers and decisions. The scene adapter feeds
 * the resulting velocity to the engine's `KinematicActor::moveAndSlide` and
 * writes the resolved position / contact state back, so world collisions come
 * from the engine physics module (`PIXELROOT32_ENABLE_PHYSICS`).
 *
 * Units: pixels and frames at 60 Hz. Multiply by kTicksPerSecond for the
 * engine's units-per-second velocities.
 */

constexpr float kTicksPerSecond = 60.0f;
constexpr int kTileSize = 16;

/// Player hitbox (sprite is 16 px wide and centred on it).
constexpr int kPlayerWidth = 12;
constexpr int kPlayerSmallHeight = 15;
constexpr int kPlayerBigHeight = 31;
constexpr int kPlayerCrouchHeight = 15;  // same as small: 1 px clearance in a 16 px gap

// --- Horizontal movement (px / frame) --------------------------------------
constexpr float kMaxWalkSpeed = 1.5f;
constexpr float kMaxRunSpeed = 2.5f;
constexpr float kWalkAccel = 0x98 / 4096.0f;      // 0.037109
constexpr float kRunAccel = 0xE4 / 4096.0f;       // 0.055664
constexpr float kReleaseDecel = 0xD0 / 4096.0f;   // 0.050781
constexpr float kSkidDecel = 0x1A0 / 4096.0f;     // 0.101563
// Crouch-slide: a grounded big hero keeps his horizontal speed when he
// crouches and coasts to a stop at the release rate (a full run slides about
// four tiles, enough to pass under a two-tile brick overhang). Holding a
// direction while crouched crawls at kMaxCrawlSpeed so a low gap can never
// trap him.
constexpr float kCrouchSlideDecel = kReleaseDecel;
constexpr float kMaxCrawlSpeed = 0.75f;

// --- Jump / gravity (px / frame) -------------------------------------------
constexpr float kJumpSpeed = 4.0f;
constexpr float kJumpRunBonus = 0.16f;            // extra px/f per px/f of run
constexpr float kGravityHold = 0x20 / 256.0f;     // 0.125   (A held, rising)
constexpr float kGravityRelease = 0x70 / 256.0f;  // 0.4375  (A released)
constexpr float kMaxFallSpeed = 4.5f;
constexpr float kStompBounceSpeed = 3.0f;

struct MotionInput {
    int moveDir = 0;         ///< -1 left, 0 none, +1 right
    bool run = false;        ///< B held
    bool jumpHeld = false;   ///< A held
    bool jumpPressed = false;///< A pressed this tick
    bool down = false;       ///< Down held
    bool big = false;        ///< Big form (can crouch)
};

struct MotionState {
    float vx = 0.0f;
    float vy = 0.0f;
    bool onGround = false;
    bool crouching = false;
    bool skidding = false;
    bool justJumped = false;
    bool facingRight = true;
};

/// Moves `value` toward `target` by at most `maxDelta`.
float approach(float value, float target, float maxDelta);

/**
 * @brief Advances horizontal acceleration, skid, jump and gravity by one tick.
 *
 * Returns the velocity the adapter should hand to the engine for this tick.
 */
void stepMotion(MotionState& state, const MotionInput& input);

}  // namespace superpixelroot::rules
