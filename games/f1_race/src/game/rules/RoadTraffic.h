/**
 * @file RoadTraffic.h
 * @brief Where the rivals are on the road, and how big they are there.
 *
 * A rival is a distance ahead of the camera, and the projection already knows
 * which row that distance lands on -- so placing traffic is not a search or a
 * table of sizes. One walk of the same curvature table finds the row a rival
 * stands on, with that row's centre and half width in hand, and the half width
 * picks the tier of sprite it gets: a rival follows the bend for free and
 * shrinks with distance from the road's own geometry.
 *
 * This is planning, not painting. It used to be four rectangles drawn into the
 * road's bytes; now it hands back placements and the two surfaces that have
 * sprites -- the panel's renderer and the preview's blitter -- each draw the
 * same frame, so what the tool shows is what the panel shows.
 */
#pragma once

#include <cstdint>

#include "game/rules/Circuit.h"
#include "game/rules/RivalTiers.h"
#include "game/rules/RoadMath.h"
#include "game/rules/Traffic.h"

namespace f1::road {

/// A rival on the road: which car, how small, and where its top-left lands.
struct PlacedRival {
    const Rival* rival;
    std::uint8_t tier;
    std::int16_t x;
    std::int16_t y;
};

struct RivalPlan {
    PlacedRival items[Traffic::kMax];
    int count;
};

/// A car ahead of the camera that is not a rival: the finished car driving away.
struct AheadPlacement {
    bool visible;      ///< False when the road cannot show it any more.
    std::uint8_t tier; ///< Which of the five rival sizes it is worth here.
    std::int16_t x;    ///< Left column of its sprite.
    std::int16_t y;    ///< Top row of its sprite.
};

/**
 * @brief Places a car `aheadQ8` in front of the camera on `xQ8`.
 *
 * The same row search and the same size tiers the rivals use, because the car
 * that drives away at the end of a circuit is not a new kind of object: it is
 * the player's own picture on a road that keeps narrowing it. Reusing this is
 * what makes the car vanish without a fade -- as it recedes its top row climbs
 * past the horizon, and above the horizon there is only sky.
 *
 * `visible` is false in two cases, and both are the end of the sequence: no row
 * is at least that far away (the car is past the drawn road), or the row is so
 * near the horizon that the sprite would stand above it (the car has gone over
 * the hill of the projection).
 *
 * @param projection The frame's row tables, built once per resolution.
 * @param circuit The road being walked: the bend decides the row's centre.
 * @param camera Where the eye is. Frozen while the car drives away.
 * @param aheadQ8 Distance ahead of the camera, Q8 segments.
 * @param xQ8 Lateral position across the road, -256..256 like the car's.
 * @return The placement, with `visible` false when it must not be drawn.
 */
inline AheadPlacement placeAhead(const Projection& projection, const Circuit& circuit,
                                 const Camera& camera, std::uint32_t aheadQ8,
                                 std::int32_t xQ8) {
    AheadPlacement placement{false, 0, 0, 0};
    if (projection.rows <= 0) {
        return placement;
    }

    struct Found {
        bool hit = false;
        int centre = 0;
        int halfWidth = 0;
        int y = 0;
    };

    Found found;
    // Rows come near-first, so the first row at least as far away as the car is
    // the row the car stands on: the same walk `planRivals` uses.
    walk(projection, circuit, camera, [&](const Row& row) {
        if (found.hit) {
            return;
        }
        const std::int32_t rowDistanceQ8 =
            static_cast<std::int32_t>(projection.distanceQ6[row.y - projection.horizon]) * 4;
        if (rowDistanceQ8 < static_cast<std::int32_t>(aheadQ8)) {
            return;
        }
        found.hit = true;
        found.centre = row.centre;
        found.halfWidth = row.halfWidth;
        found.y = row.y;
    });

    if (!found.hit) {
        return placement;
    }

    const int halfBottom = projection.halfWidth(projection.rows - 1);
    const int percent = halfBottom > 0 ? found.halfWidth * 100 / halfBottom : 0;
    const int tier = rival::tierFor(percent);
    const rival::Size size = rival::kSizes[tier];
    const int x = laneColumn(found.centre, found.halfWidth, size.width / 2, xQ8);
    const int y = found.y - size.height;

    placement.tier = static_cast<std::uint8_t>(tier);
    placement.x = static_cast<std::int16_t>(x);
    placement.y = static_cast<std::int16_t>(y);
    // Above the horizon is sky: the car has driven over the top of the road and
    // the sequence has nothing left to draw.
    placement.visible = y >= projection.horizon;
    return placement;
}

/**
 * @brief Places every rival the projection can see, far first.
 *
 * Far first because the list is also the drawing order: a near rival has to
 * cover a far one, and six entries do not need a depth buffer.
 */
inline void planRivals(RivalPlan& plan, const Projection& projection, const Circuit& circuit,
                       const Camera& camera, const Traffic& field) {
    plan.count = 0;

    const int rivals = field.count();
    if (rivals <= 0 || projection.rows <= 0) {
        return;
    }

    struct Found {
        const Rival* rival;
        int centre;
        int halfWidth;
        int y;
    };

    Found found[Traffic::kMax];
    bool done[Traffic::kMax] = {};

    // Rows come near-first, so the first row at least as far away as a rival is
    // the row the rival stands on: no search, no table of distances.
    walk(projection, circuit, camera, [&](const Row& row) {
        if (plan.count >= Traffic::kMax) {
            return;
        }
        const std::int32_t rowDistanceQ8 =
            static_cast<std::int32_t>(projection.distanceQ6[row.y - projection.horizon]) * 4;

        for (int i = 0; i < rivals && plan.count < Traffic::kMax; ++i) {
            if (done[i]) {
                continue;
            }
            const Rival& rival = field.rival(i);
            if (rival.aheadQ8 <= 0) {
                // Level with the camera or already behind it: it is under the
                // car, and the car covers that part of the road.
                done[i] = true;
                continue;
            }
            if (rowDistanceQ8 < rival.aheadQ8) {
                continue;
            }
            done[i] = true;
            found[plan.count++] = {&rival, row.centre, row.halfWidth, row.y};
        }
    });

    // Far to near, so a near rival covers a far one.
    for (int i = 1; i < plan.count; ++i) {
        const Found key = found[i];
        int j = i - 1;
        while (j >= 0 && found[j].rival->aheadQ8 < key.rival->aheadQ8) {
            found[j + 1] = found[j];
            --j;
        }
        found[j + 1] = key;
    }

    const int halfBottom = projection.halfWidth(projection.rows - 1);
    for (int i = 0; i < plan.count; ++i) {
        const Found& spot = found[i];
        const int percent = halfBottom > 0 ? spot.halfWidth * 100 / halfBottom : 0;
        const int tier = rival::tierFor(percent);
        const rival::Size size = rival::kSizes[tier];
        const int x = laneColumn(spot.centre, spot.halfWidth, size.width / 2, spot.rival->xQ8);

        plan.items[i] = {spot.rival, static_cast<std::uint8_t>(tier),
                         static_cast<std::int16_t>(x),
                         static_cast<std::int16_t>(spot.y - size.height)};
    }
}

} // namespace f1::road
