/**
 * @file RoadView.h
 * @brief The road and the landscape, painted through a tiny span sink.
 *
 * The layout lives here, not in the renderer, and it is written against a
 * `Target` with two methods -- `span(x, y, w, colour)` and `fill(x, y, w, h,
 * colour)` -- instead of against a driver. That buys three things for one
 * indirection:
 *
 *   - the demo paints with `DirectSurface`, which clips and writes RGB332 or
 *     RGB565 depending on the backend;
 *   - the host suite paints into a recording target and can assert that no
 *     span escapes the frame, with no engine and no display linked;
 *   - `tools/preview_road.cpp` paints into a byte buffer and dumps a BMP, so
 *     the projection can be reviewed without flashing a board.
 *
 * Only four spans per row: tarmac, two kerbs, and the dash. The grass is one
 * fill behind them.
 */
#pragma once

#include <cstdint>

#include "game/rules/Circuit.h"
#include "game/rules/Palette.h"
#include "game/rules/RoadMath.h"
#include "game/rules/Roadside.h"

namespace f1::road {

/// The far ridge: taller, bluer, and it moves half as much as the near one.
constexpr int kRidgeFarAmplitude = 30;
constexpr int kRidgeFarPeriod = 67;

/// The near ridge: shorter and greener, drawn over the foot of the far one.
constexpr int kRidgeNearAmplitude = 16;
constexpr int kRidgeNearPeriod = 43;

/**
 * @brief Height of a ridge above the horizon at a column.
 *
 * A triangle wave, so the silhouette is a chain of hills with no table of
 * hand-picked numbers and no asset. Quantised to even pixels by the painter so
 * that neighbouring columns of the same height merge into one span.
 */
constexpr int ridgeHeight(int x, int period, int amplitude) {
    int u = x % period;
    if (u < 0) {
        u += period;
    }
    const int half = period / 2;
    const int ramp = u < half ? u : period - u;
    return amplitude * ramp / half;
}

/// @brief One row of tarmac, its two kerbs and a dash.
template <typename Target>
void paintRow(Target& target, const Row& row) {
    using palette::Role;

    const int left = row.left();
    const int right = row.right();
    const int innerLeft = left + row.kerb;
    const int innerRight = right - row.kerb;

    // One tarmac colour: two would stripe the road like a ladder, and the
    // cabinet's road was solid grey. The kerbs carry the distance instead.
    target.span(innerLeft, row.y, innerRight - innerLeft, palette::rgb(Role::Asphalt));

    const palette::Rgb edge = palette::rgb(row.stripe ? Role::CentreLine : Role::Kerb);
    target.span(left, row.y, row.kerb, edge);
    target.span(innerRight, row.y, row.kerb, edge);

    if (row.dash > 0) {
        target.span(row.centre - row.dash / 2, row.y, row.dash, palette::rgb(Role::CentreLine));
    }
}

/**
 * @brief Paint a ridge that sits on `baseY`, shifted sideways by `offset`.
 *
 * Columns of equal height are merged into one span before they are written, so
 * a 240-pixel silhouette costs tens of fills rather than 240 single pixels.
 */
template <typename Target>
void paintRidge(Target& target, int baseY, int width, int offset, int period, int amplitude,
                palette::Rgb colour) {
    int runStart = 0;
    int runHeight = -1;

    for (int x = 0; x <= width; ++x) {
        const int height =
            x < width ? ((ridgeHeight(x + offset, period, amplitude) >> 1) << 1) : -1;
        if (height == runHeight) {
            continue;
        }
        if (runHeight > 0) {
            target.fill(runStart, baseY - runHeight, x - runStart, runHeight, colour);
        }
        runStart = x;
        runHeight = height;
    }
}

/**
 * @brief Paint one roadside mark, standing on its row's verge.
 *
 * The board and the barrier are built from the row's own half width, so they
 * shrink with distance the way the road does; nothing here is a sprite and
 * nothing is stored. Only the palette roles the demo already owns are used.
 */
template <typename Target>
void paintMark(Target& target, const Row& row, roadside::Kind kind, int side) {
    using palette::Role;

    switch (kind) {
        case roadside::Kind::Post: {
            const int w = row.halfWidth >= 40 ? 2 : 1;
            const int h = row.halfWidth / 10 + 1;
            const int x = clampInt(side < 0 ? row.left() - w : row.right(), 0, 1024);
            target.fill(x, row.y - h, w, h, palette::rgb(Role::CentreLine));
            target.fill(x, row.y - h, w, h / 3 > 0 ? h / 3 : 1, palette::rgb(Role::PlayerCar));
            return;
        }
        case roadside::Kind::Barrier: {
            const int w = row.halfWidth / 6 + 2;
            const int x = clampInt(side < 0 ? row.left() - w : row.right(), 0, 1024);
            target.fill(x, row.y - 2, w, 2, palette::rgb(Role::PlayerCar));
            return;
        }
        case roadside::Kind::Start:
        case roadside::Kind::Goal: {
            const int w = row.halfWidth / 6 + 3;
            const int h = row.halfWidth / 12 + 2;
            const int x = clampInt(side < 0 ? row.left() - w - 1 : row.right() + 1, 0, 1024);
            const int y = row.y - h;
            target.fill(x, y, w, h, palette::rgb(Role::CentreLine));
            if (kind == roadside::Kind::Start) {
                // One ink band: a board, not a flag.
                target.fill(x + 1, y + h / 2, w > 2 ? w - 2 : 1, 1, palette::rgb(Role::Ink));
            } else {
                // Two squares per row: the checkered line.
                const int half = w / 2;
                target.fill(x, y, half, h / 2 > 0 ? h / 2 : 1, palette::rgb(Role::Ink));
                target.fill(x + half, y + h / 2, half, h - h / 2, palette::rgb(Role::Ink));
            }
            return;
        }
        default:
            return;
    }
}

/**
 * @brief Paint one whole frame of road.
 *
 * Returns what the walk learned, so a caller can log the bend or reuse it.
 */
template <typename Target>
WalkResult paint(Target& target, const Projection& projection, const Circuit& circuit,
                 const Camera& camera, int width, int height) {
    using palette::Role;

    // Grass across the band first: a row then paints three or four spans
    // instead of five, and the band is one `memset` for the driver. The fill
    // covers the whole band rather than `projection.rows`, because a canvas
    // taller than `kMaxRows` leaves rows the projection could not hold -- and
    // those must be grass, not whatever the last frame left there.
    target.fill(0, projection.horizon, width, height - projection.horizon,
                palette::rgb(circuit.tone, Role::Grass));

    // The last segment each verge has already shown, so a mark is painted when
    // the walk reaches its segment and not on every row that shares it.
    std::uint16_t lastLeft = 0xFFFFu;
    std::uint16_t lastRight = 0xFFFFu;

    const WalkResult result = walk(projection, circuit, camera, [&](const Row& row) {
        paintRow(target, row);

        // The marks are painted per segment, once, on the row that first shows
        // it: rows near the horizon cover dozens of segments, and a post per row
        // would be a post per hundred metres.
        if (row.segment != lastLeft) {
            lastLeft = row.segment;
            const roadside::Kind kind = roadside::markAt(row.segment, circuit.count, -1);
            if (kind != roadside::Kind::None) {
                paintMark(target, row, kind, -1);
            }
        }
        if (row.segment != lastRight) {
            lastRight = row.segment;
            const roadside::Kind kind = roadside::markAt(row.segment, circuit.count, 1);
            if (kind != roadside::Kind::None) {
                paintMark(target, row, kind, 1);
            }
        }
    });

    // The sky and the ridges share a band with nothing else, so painting them
    // after the rows produces the same image as painting them first -- and it
    // saves a second walk just to learn how far the bend reaches.
    target.fill(0, 0, width, projection.horizon, palette::rgb(circuit.tone, Role::Sky));

    // The landscape lags the road: a sixth of the far bend, clamped, so a
    // hairpin swings the hills a little instead of flinging them off-screen.
    const int parallax = clampInt(result.farBend / 6, -40, 40);
    paintRidge(target, projection.horizon, width, parallax / 2, kRidgeFarPeriod,
               kRidgeFarAmplitude, palette::rgb(circuit.tone, Role::HillFar));
    paintRidge(target, projection.horizon, width, parallax, kRidgeNearPeriod,
               kRidgeNearAmplitude, palette::rgb(circuit.tone, Role::HillNear));

    return result;
}

} // namespace f1::road
