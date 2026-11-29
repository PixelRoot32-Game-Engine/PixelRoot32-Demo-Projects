/**
 * @file RoadMath.h
 * @brief Projection of a curvature table onto screen rows, in integers.
 *
 * The classic pseudo-3D road, reduced to what this demo needs. Two observations
 * make it cheap enough for an ESP32:
 *
 *   - **Scale is linear in the row.** A pinhole projection puts a point at
 *     distance `d` on the row `horizon + cameraDepth * cameraHeight / d`, so
 *     the road's half width at a row is `halfBottom * (y - horizon) / rows`.
 *     No division is needed per frame, only a multiply of a table entry.
 *   - **Distance per row is not.** `d(y) = nearest * rows / (y - horizon)`, and
 *     that one division happens once, at build time, into a table.
 *
 * The bend is the lateral deviation of the centreline, integrated outward from
 * the camera: every row's distance from the road centre is `(lateral / d)`
 * pixels, where `lateral` is the double integral of curvature over distance.
 * Integrating from near to far is what makes the road leave the frame at the
 * horizon and stay centred at the bottom -- the signature of the genre -- and
 * it costs two adds and a multiply per row.
 *
 * Everything here is engine-free integer arithmetic, so the host suite can
 * check the geometry without a display: monotonicity, the sign of a bend, and
 * that no row escapes its band.
 */
#pragma once

#include <cstdint>

#include "game/rules/Circuit.h"

namespace f1::road {

/// Rows a projection can hold. A 320x240 canvas needs fewer than 240.
constexpr int kMaxRows = 240;

/// The horizon sits at this share of the frame's height.
constexpr int kHorizonPercent = 35;

/// Road half width at the bottom row, as a share of the frame's width.
///
/// Below half, so the nearest rows leave a verge of grass and a kerb either side
/// of the car. The cabinet's tarmac is wide, but it stops short of the frame:
/// with the road running off both edges there is no edge to line the car up
/// against, and steering reads as the car sliding over nothing. 42 % leaves
/// 20 px of grass per side on a 240-px canvas with the tarmac still filling the
/// middle 83 %, and it keeps the car's outer edge visible when it reaches the
/// kerb.
constexpr int kRoadHalfPercent = 42;

/// Distance of the bottom row from the camera, in world units.
constexpr int kNearestDistance = 400;

/**
 * @brief Screen pixels of bend per (turn unit x segment) per segment.
 *
 * The physical value is `turnRadians x cameraDepth / segmentLength`; this is
 * that number, rounded, and it is the one knob to turn if the road reads as
 * too flat or too wild. The host suite pins the sign and the growth, not this
 * magnitude, because the magnitude is taste.
 */
constexpr std::int32_t kBendGain = 2;

/// Clamp, without <algorithm>, for code that runs on a microcontroller.
constexpr int clampInt(int value, int low, int high) {
    return value < low ? low : (value > high ? high : value);
}

/**
 * @brief Per-row geometry that does not change while the car drives.
 *
 * Built once per resolution. The tables are the whole cost: 4 bytes per row,
 * about 1 KB on a 240-row canvas.
 */
struct Projection {
    int horizon = 0;                  ///< First row of the road band.
    int rows = 0;                     ///< Rows in the band, `height - horizon`.
    int centreX = 0;                  ///< Screen column of the camera axis.
    std::uint16_t distanceQ6[kMaxRows] = {};    ///< Row distance, segments x 64.
    std::uint16_t halfWidthQ4[kMaxRows] = {};   ///< Road half width, pixels x 16.

    /**
     * @brief Fill the tables for a frame of `width` x `height`.
     *
     * Cheap enough to call on every resolution change and never per frame.
     */
    void build(int width, int height) {
        horizon = height * kHorizonPercent / 100;
        rows = height - horizon;
        if (rows > kMaxRows) {
            rows = kMaxRows;
        }
        centreX = width / 2;

        const int halfBottom = width * kRoadHalfPercent / 100;
        const std::uint32_t nearestQ6 =
            static_cast<std::uint32_t>(kNearestDistance) * 64u /
            static_cast<std::uint32_t>(kSegmentLength);

        for (int i = 0; i < rows; ++i) {
            // Row i is `i + 1` steps below the horizon: the first row is one
            // step away so that nothing here divides by zero.
            const std::uint32_t below = static_cast<std::uint32_t>(i + 1);
            distanceQ6[i] = static_cast<std::uint16_t>(nearestQ6 * static_cast<std::uint32_t>(rows) / below);
            halfWidthQ4[i] = static_cast<std::uint16_t>(static_cast<std::uint32_t>(halfBottom) * 16u *
                                                       below / static_cast<std::uint32_t>(rows));
        }
    }

    /// @brief Road half width at a table row, rounded to whole pixels.
    [[nodiscard]] int halfWidth(int index) const {
        return (halfWidthQ4[index] + 8) >> 4;
    }
};

/**
 * @brief Where the eye is: how far along the lap, and how far across it.
 *
 * The lateral field is not decoration. The cabinet keeps its car within about
 * eleven pixels of the screen centre and slides the road underneath instead: a
 * frame of the ROM with the car off the line scrolls its band's bottom 160 px
 * sideways while the horizon does not move, and a frame with the car on the line
 * bends only 22 px at a mid row. That shear is what makes a corner pass close to
 * the driver instead of being drawn at the horizon, so the eye's lateral
 * position belongs to the projection, not to the car's sprite.
 */
struct Camera {
    std::uint32_t zQ8 = 0;    ///< Lap position in Q8 segments.
    std::int32_t xQ8 = 0;     ///< Lateral position, -256..256 like `carXQ8`.
};

/**
 * @brief Share of the car's lateral travel the eye takes with it.
 *
 * The rest stays on screen as the car's own movement. Twelve percent of a
 * 240-px frame's lane travel is about eleven pixels, which is how far the ROM's
 * car sprite strays from the centre -- so the car still reads as being at the
 * kerb, but the road is what moves.
 */
inline constexpr int kEyeFollowPercent = 88;

/// @brief The eye's lateral position for a car at `carXQ8`.
[[nodiscard]] constexpr std::int32_t eyeXQ8(std::int32_t carXQ8) {
    return carXQ8 * kEyeFollowPercent / 100;
}

/// @brief Screen centre of the road at the nearest row, with the eye applied.
///
/// The road's bottom centre is what the car is placed against, so this is the one
/// place the shear and the car's sprite have to agree.
inline int bottomCentre(const Projection& projection, const Camera& camera) {
    if (projection.rows <= 0) {
        return projection.centreX;
    }
    const int halfBottom = projection.halfWidth(projection.rows - 1);
    return projection.centreX - ((camera.xQ8 * halfBottom) >> 8);
}

/**
 * @brief Left column of an object for a lateral position across the road.
 *
 * `xQ8` is -256 at the left edge, 0 in the centre and 256 at the right edge,
 * spread over the road's half width at that row minus the object's own half
 * width: the object's outer edge stops at the road's edge instead of hanging
 * over the grass, which is what makes the offset readable as "on the tarmac" or
 * "off it". Used for the player's car at the nearest row and for every rival at
 * its own, so both follow the same mapping.
 */
inline int laneColumn(int centre, int halfWidth, int halfObject, std::int32_t xQ8) {
    const int travel = halfWidth > halfObject ? halfWidth - halfObject : 0;
    return centre - halfObject + ((xQ8 * travel) >> 8);
}

/**
 * @brief Left column of the player's car, which sits on the nearest road row.
 */
inline int carColumn(int centreX, int halfBottom, int carHalfWidth, std::int32_t xQ8) {
    return laneColumn(centreX, halfBottom, carHalfWidth, xQ8);
}

/// Everything one screen row of road needs, already in pixels.
struct Row {
    int y = 0;
    int centre = 0;
    int halfWidth = 0;
    int kerb = 0;         ///< Width of the striped edge, at least 1 px.
    int dash = 0;         ///< Width of the centre line, 0 between dashes.
    std::uint16_t segment = 0;   ///< Index in the circuit table.
    bool stripe = false;  ///< Odd segment: the kerb is painted white instead of blue.

    [[nodiscard]] int left() const { return centre - halfWidth; }
    [[nodiscard]] int right() const { return centre + halfWidth; }
};

/// What a walk reports back about the whole frame.
struct WalkResult {
    int farBend = 0;   ///< Bend of the farthest row, in pixels; drives the parallax.
};

/**
 * @brief Walk the road band from the nearest row to the farthest, calling `fn`.
 *
 * Rows are visited near-first, which is the order the accumulation needs: the
 * road under the camera is centred and the bend builds up with distance.
 * Painting order is irrelevant because rows never overlap.
 */
template <typename Fn>
WalkResult walk(const Projection& projection, const Circuit& circuit, const Camera& camera, Fn&& fn) {
    WalkResult result;
    if (projection.rows <= 0) {
        return result;
    }

    const std::uint32_t mask = maskOf(circuit);

    // The centreline's deviation is the double integral of the curvature from
    // the camera, kept in Q8 both ways so it moves continuously: with whole
    // segments the centre of a row jumped two pixels and came back every time
    // the camera crossed a boundary, which made the dashes and the rivals in a
    // corner shimmer instead of slide. `slopeQ8` is the accumulated heading in
    // Q8 turn units and `lateralQ8` the accumulated deviation in Q8 turn units
    // times segments; the step is split at every segment boundary so a fractional
    // segment integrates as `slope * d + curve * d^2 / 2`.
    std::int32_t slopeQ8 = 0;
    std::int32_t lateralQ8 = 0;
    std::uint32_t previousQ8 = camera.zQ8;

    for (int i = projection.rows - 1; i >= 0; --i) {
        // Q6 segments in, Q8 out: one shift, no division, no wrap maths.
        const std::uint32_t positionQ8 =
            camera.zQ8 + static_cast<std::uint32_t>(projection.distanceQ6[i]) * 4u;
        // Integrate every fraction of a segment the row spans, not just the
        // segment it lands on. Near the horizon a single row covers a hundred
        // segments, and a corner that fell between two rows would be erased from
        // the bend entirely -- the road would look straight through half the lap.
        std::uint32_t at = previousQ8;
        while (at < positionQ8) {
            const std::uint32_t nextSegment = (at & ~0xFFu) + 256u;
            const std::uint32_t take = (positionQ8 < nextSegment ? positionQ8 : nextSegment) - at;
            const std::int32_t curve =
                circuit.segments[(at >> 8) & mask].curve;
            // lateral += slope * d + curve * d^2 / 2, with d = take / 256.
            lateralQ8 += (slopeQ8 * static_cast<std::int32_t>(take)) >> 8;
            lateralQ8 += curve * static_cast<std::int32_t>(take) *
                         static_cast<std::int32_t>(take) / 131072;
            slopeQ8 += curve * static_cast<std::int32_t>(take);
            at += take;
        }
        previousQ8 = positionQ8;

        Row row;
        row.y = projection.horizon + i;
        row.halfWidth = projection.halfWidth(i);
        row.segment = static_cast<std::uint16_t>((positionQ8 >> 8) & mask);
        row.stripe = (row.segment & 1) != 0;
        row.kerb = row.halfWidth / 16 > 0 ? row.halfWidth / 16 : 1;

        // Four segments of paint, four of tarmac: the dashes the original had,
        // and the only cue that the road is moving when it is dead straight.
        const int dashWidth = row.halfWidth / 40;
        row.dash = ((row.segment >> 2) & 1) == 0 ? (dashWidth > 0 ? dashWidth : 1) : 0;

        // The bend is that deviation divided by the distance that produced it --
        // the distance AHEAD of the eye, not the lap position. Dividing by the lap
        // position was a real defect: the same corner bent less the further the
        // car had travelled, so a circuit's feel changed from lap to lap and the
        // near rows lost their bend entirely. The division is in Q8 and in 64
        // bits because the numerator is already Q8: the result is whole pixels.
        const std::uint32_t aheadQ8 = positionQ8 - camera.zQ8;
        const int bend =
            aheadQ8 > 0
                ? static_cast<int>(static_cast<std::int64_t>(lateralQ8) * kBendGain /
                                   (static_cast<std::int64_t>(aheadQ8) * 16))
                : 0;
        const int eyeShift = (camera.xQ8 * row.halfWidth) >> 8;
        row.centre = projection.centreX + bend - eyeShift;

        if (i == 0) {
            result.farBend = bend;
        }
        fn(row);
    }

    return result;
}

} // namespace f1::road
