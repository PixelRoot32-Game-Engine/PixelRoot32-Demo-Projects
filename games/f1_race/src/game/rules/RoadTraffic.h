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
