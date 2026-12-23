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
    s.justSwam = false;

    // Crouch: big form only, grounded while Down is held.
    s.crouching = in.big && in.down && s.onGround;

    if (in.moveDir != 0) {
        s.facingRight = in.moveDir > 0;
    }

    // Horizontal limits: underwater swim caps at SMB1 MaxLeft/RightXSpdData
    // index 1 (1.5 px/tick in the water, 1.0 standing on solid ground) with
    // the walk acceleration regardless of B.
    const float dir = static_cast<float>(in.moveDir);
    const float maxSpeed = in.underwater
        ? (s.onGround ? kSwimGroundSpeed : kSwimMaxSpeed)
        : (in.run ? kMaxRunSpeed : kMaxWalkSpeed);
    const float accel = (in.underwater || !in.run) ? kWalkAccel : kRunAccel;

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
                // Above the current limit. Underwater SMB1 clamps the speed
                // to the swim maximum at once; on the ground above a walk
                // (run released) it decays at the release rate. In the air
                // the momentum is kept, as in SMB.
                if (in.underwater) {
                    s.vx = dir * maxSpeed;
                } else if (s.onGround) {
                    s.vx = approach(s.vx, dir * maxSpeed, kReleaseDecel);
                }
            } else {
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

    if (in.underwater) {
        // SMB1 swimming (SwimmingFlag): a fresh A press starts a paddle stroke
        // unless the stroke timer ran out while the hero is still rising.
        if (s.swimTimer > 0) --s.swimTimer;
        const bool rising = s.vy < 0.0f;
        if (in.jumpPressed && (s.swimTimer > 0 || !rising)) {
            s.swimTimer = kSwimTimerTicks;
            s.vy = in.inCurrent ? -kSwimStrokeSpeedCurrent : -kSwimStrokeSpeed;
            if (in.y < kSwimSurfaceY) s.vy = 0.0f;  // never swim above the surface
            s.onGround = false;
            s.crouching = false;
            s.skidding = false;
            s.justSwam = true;
            return;
        }
        if (s.onGround) {
            s.vy = 0.0f;
            return;
        }
        // Rising with A held uses JumpMForce; releasing A (or sinking) dumps
        // the fall force. A current swaps both and adds the whirlpool pull
        // (ImposeGravity $10, vertical speed clamped to +-1).
        const bool holdRise = s.vy < 0.0f && in.jumpHeld;
        s.vy += holdRise
            ? (in.inCurrent ? kCurrentGravityRise : kSwimGravityRise)
            : (in.inCurrent ? kCurrentGravityFall : kSwimGravityFall);
        if (in.inCurrent) {
            s.vy += kCurrentGravity;
            if (s.vy > kCurrentMaxSpeed) {
                s.vy = kCurrentMaxSpeed;
            } else if (s.vy < -kCurrentMaxSpeed) {
                s.vy = -kCurrentMaxSpeed;
            }
        } else if (s.vy > kMaxFallSpeed) {
            s.vy = kMaxFallSpeed;
        }
        return;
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
