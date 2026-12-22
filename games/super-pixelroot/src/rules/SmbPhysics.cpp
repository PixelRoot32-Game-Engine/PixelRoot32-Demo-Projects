#include "rules/SmbPhysics.h"

#include <cmath>

namespace superpixelroot::rules {

float approach(float value, float target, float maxDelta) {
    if (value < target) {
        value += maxDelta;
        return value > target ? target : value;
    }
    if (value > target) {
        value -= maxDelta;
        return value < target ? target : value;
    }
    return value;
}

void stepMotion(MotionState& s, const MotionInput& in) {
    s.justJumped = false;

    // Crouch: big form only, grounded while Down is held.
    bool wasCrouching = s.crouching;
    (void)wasCrouching;
    s.crouching = in.big && in.down && s.onGround;

    if (in.moveDir != 0) {
        s.facingRight = in.moveDir > 0;
    }

    const float dir = static_cast<float>(in.moveDir);
    const float maxSpeed = in.run ? kMaxRunSpeed : kMaxWalkSpeed;

    if (s.crouching) {
        // Crouch-slide: keep momentum (a run coasts under a low gap) and let
        // a held direction crawl slowly toward kMaxCrawlSpeed, so the hero
        // can always enter or leave a one-tile-high passage.
        s.skidding = false;
        if (s.onGround) {
            if (in.moveDir != 0) {
                if (s.vx * dir > kMaxCrawlSpeed) {
                    s.vx = approach(s.vx, dir * kMaxCrawlSpeed, kCrouchSlideDecel);
                } else {
                    s.vx = approach(s.vx, dir * kMaxCrawlSpeed, kWalkAccel);
                }
            } else {
                s.vx = approach(s.vx, 0.0f, kCrouchSlideDecel);
            }
        }
    } else if (in.moveDir != 0) {
        if (s.onGround && s.vx * dir < 0.0f) {
            // Skid: decelerate toward the requested direction faster than
            // normal acceleration, then let the next tick accelerate.
            s.skidding = true;
            s.vx += dir * kSkidDecel;
            if (s.vx * dir > 0.0f) {
                s.vx = 0.0f;
            }
        } else {
            s.skidding = false;
            if (std::fabs(s.vx) > maxSpeed && s.vx * dir > 0.0f) {
                // Above the current limit (run released): decay at the
                // release rate instead of snapping down. In the air the
                // momentum is kept, as in SMB.
                if (s.onGround) {
                    s.vx = approach(s.vx, dir * maxSpeed, kReleaseDecel);
                }
            } else {
                const float accel = in.run ? kRunAccel : kWalkAccel;
                s.vx += dir * accel;
                if (s.vx * dir > maxSpeed) {
                    s.vx = dir * maxSpeed;
                }
            }
        }
    } else {
        s.skidding = false;
        if (s.onGround) {
            s.vx = approach(s.vx, 0.0f, kReleaseDecel);
        }
    }

    // Jump: only from the ground, with a small bonus from horizontal speed.
    if (in.jumpPressed && s.onGround) {
        const float speed = std::fabs(s.vx);
        const float bonus = kJumpRunBonus * (speed > kMaxRunSpeed ? kMaxRunSpeed : speed);
        s.vy = -(kJumpSpeed + bonus);
        s.onGround = false;
        s.crouching = false;
        s.skidding = false;
        s.justJumped = true;
        return;
    }

    if (s.onGround) {
        s.vy = 0.0f;
        return;
    }

    // Variable jump height: low gravity only while A is held and rising.
    const float gravity = (in.jumpHeld && s.vy < 0.0f) ? kGravityHold : kGravityRelease;
    s.vy += gravity;
    if (s.vy > kMaxFallSpeed) {
        s.vy = kMaxFallSpeed;
    }
}

}  // namespace superpixelroot::rules
