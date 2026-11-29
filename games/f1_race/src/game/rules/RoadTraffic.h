/**
 * @file RoadTraffic.h
 * @brief Rivals as billboards on the road's own rows.
 *
 * A rival is a distance ahead of the camera, and the projection already knows
 * which row that distance lands on -- so painting traffic is not a sprite
 * problem at all. One walk of the same curvature table places every rival on the
 * row it belongs to, with that row's centre and half width in hand, which means
 * a rival follows the bend for free and shrinks with distance without a table of
 * sizes.
 *
 * `Sprite4bpp` cannot scale (the engine has no scaled blit outside 1bpp), so a
 * rival is four rectangles: body, rear wing and two tyres. That is also why this
 * lives with the road and not with the sprites: it is geometry, and the same
 * code paints the panel, the preview and a recording target in the suite.
 */
#pragma once

#include <cstdint>

#include "game/rules/Circuit.h"
#include "game/rules/Palette.h"
#include "game/rules/RoadMath.h"
#include "game/rules/Traffic.h"

namespace f1::road {

/// The player's car width in pixels. A rival at the nearest row is the same size
/// as the car being driven, and shrinks from there -- one constant, not five
/// tiers of art to keep in step.
constexpr int kRivalWidthPx = 24;

/// Rival colours, in the order `Rival::palette` numbers them.
inline constexpr palette::Role kRivalRoles[Traffic::kPalettes] = {
    palette::Role::RivalAmber,
    palette::Role::RivalBlue,
    palette::Role::RivalGreen,
};

/**
 * @brief Paints every rival the projection can see, far first.
 *
 * `Target` needs `span(x, y, w, colour)` and `fill(x, y, w, h, colour)` -- the
 * same two methods the road itself is painted through, with `palette::Rgb`
 * colours.
 */
template <class Target>
void paintRivals(Target& target, const Projection& projection, const Circuit& circuit,
                 const Camera& camera, const Traffic& field) {
    using palette::Role;

    const int rivals = field.count();
    if (rivals <= 0 || projection.rows <= 0) {
        return;
    }

    struct Placed {
        const Rival* rival;
        int centre;
        int halfWidth;
        int y;
    };

    Placed placed[Traffic::kMax];
    int placedCount = 0;
    bool done[Traffic::kMax] = {};

    // Rows come near-first, so the first row at least as far away as a rival is
    // the row the rival stands on: no search, no table of distances.
    walk(projection, circuit, camera, [&](const Row& row) {
        if (placedCount >= Traffic::kMax) {
            return;
        }
        const std::int32_t rowDistanceQ8 =
            static_cast<std::int32_t>(projection.distanceQ6[row.y - projection.horizon]) * 4;

        for (int i = 0; i < rivals && placedCount < Traffic::kMax; ++i) {
            if (done[i]) {
                continue;
            }
            const Rival& rival = field.rival(i);
            if (rival.aheadQ8 <= 0) {
                // Level with the camera or already behind it: it is under the
                // car, and the car is painted over the road afterwards.
                done[i] = true;
                continue;
            }
            if (rowDistanceQ8 < rival.aheadQ8) {
                continue;
            }
            done[i] = true;
            placed[placedCount++] = {&rival, row.centre, row.halfWidth, row.y};
        }
    });

    // Far to near, so a near rival covers a far one. Insertion sort over at most
    // six entries: the ordering is the depth buffer.
    for (int i = 1; i < placedCount; ++i) {
        const Placed key = placed[i];
        int j = i - 1;
        while (j >= 0 && placed[j].rival->aheadQ8 < key.rival->aheadQ8) {
            placed[j + 1] = placed[j];
            --j;
        }
        placed[j + 1] = key;
    }

    const int halfBottom = projection.halfWidth(projection.rows - 1);

    for (int i = 0; i < placedCount; ++i) {
        const Placed& spot = placed[i];

        int width = halfBottom > 0 ? kRivalWidthPx * spot.halfWidth / halfBottom : 0;
        if (width < 3) {
            width = 3;
        }
        int height = width * 2 / 3;
        if (height < 2) {
            height = 2;
        }

        const palette::Rgb body =
            palette::rgb(kRivalRoles[spot.rival->palette % Traffic::kPalettes]);
        const int x = laneColumn(spot.centre, spot.halfWidth, width / 2, spot.rival->xQ8);
        const int top = spot.y - height;

        // Body first: at eight pixels wide it is already the whole car.
        target.fill(x, top, width, height, body);

        if (width >= 8) {
            // Rear wing across the top and the tyres under it, the two shapes
            // that read as a car from behind at this size.
            target.span(x, top, width, palette::rgb(Role::CentreLine));
            const int tyre = width / 4 > 0 ? width / 4 : 1;
            const int tyreY = spot.y - height / 3;
            target.fill(x, tyreY, tyre, height / 3, palette::rgb(Role::Ink));
            target.fill(x + width - tyre, tyreY, tyre, height / 3, palette::rgb(Role::Ink));
        }
    }
}

} // namespace f1::road
