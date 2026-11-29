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
void paintMark(Target& target, const Row& row, roadside::Kind kind, int side,
               int frameWidth) {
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
            // A checkered banner: the line, readable at any distance without a
            // font. START and GOAL share the pattern and differ by which square
            // is dark at the top, which is all the size allows and more than the
            // eye needs.
            // The banner may not be wider than the verge it stands on: near the
            // camera the grass is only a fifth of the frame, and a board that
            // does not fit would be clipped by the frame edge and read as part
            // of the road.
            const int room = side < 0 ? row.left() : frameWidth - row.right();
            if (room < 4) {
                return;
            }
            const int w = clampInt(row.halfWidth / 5 + 4, 3, room - 1);
            const int h = row.halfWidth / 8 + 4;
            const int x = side < 0 ? row.left() - w - 1 : row.right() + 1;
            const int y = row.y - h;
            const palette::Rgb white = palette::rgb(Role::CentreLine);
            const palette::Rgb ink = palette::rgb(Role::Ink);
            const bool goal = kind == roadside::Kind::Goal;
            target.fill(x, y, w, h, white);
            const int cell = h >= 8 ? 2 : 1;
            for (int cy = 0; cy < h; cy += cell) {
                for (int cx = 0; cx < w; cx += cell) {
                    const bool dark = (((cx / cell) + (cy / cell) + (goal ? 1 : 0)) & 1) != 0;
                    // The board may be an odd number of pixels wide or tall: a
                    // cell that does not fit is dropped, never clipped by the
                    // frame edge one pixel over.
                    if (dark && cx + cell <= w && cy + cell <= h) {
                        target.fill(x + cx, y + cy, cell, cell, ink);
                    }
                }
            }
            return;
        }
        case roadside::Kind::Arrow: {
            // A blue board with a white arrow. Two rects read as an arrow at
            // this size; the bend's own side is chosen by the caller.
            const int room = side < 0 ? row.left() : frameWidth - row.right();
            if (room < 4) {
                return;
            }
            const int w = clampInt(row.halfWidth / 7 + 4, 3, room - 1);
            const int h = w;
            const int x = side < 0 ? row.left() - w - 1 : row.right() + 1;
            const int y = row.y - h;
            target.fill(x, y, w, h, palette::rgb(Role::Kerb));
            const palette::Rgb white = palette::rgb(Role::CentreLine);
            const int centre = h / 2;
            const int head = w / 3 > 0 ? w / 3 : 1;
            target.fill(x + 1, y + centre, head, 1, white);
            target.fill(x + head, y + centre - 1, 1, 3, white);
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
        //
        // The arrow is the one mark that needs the road's own data: it goes on
        // the outside of the bend, and the sign of the curvature says which side
        // that is. Everything else is a rule over the index.
        const std::int8_t curve = segmentAt(circuit, row.segment).curve;
        const int outsideOfBend = curve > 0 ? -1 : 1;
        auto paintSide = [&](std::uint16_t& lastSegment, int side) {
            if (row.segment == lastSegment) {
                return;
            }
            lastSegment = row.segment;
            const roadside::Kind kind = roadside::markAt(row.segment, circuit.count, side);
            if (kind == roadside::Kind::None) {
                return;
            }
            if (kind == roadside::Kind::Arrow && (curve == 0 || side != outsideOfBend)) {
                return;
            }
            paintMark(target, row, kind, side, width);
        };
        paintSide(lastLeft, -1);
        paintSide(lastRight, 1);
    });

    // The sky and the ridges share a band with nothing else, so painting them
    // after the rows produces the same image as painting them first -- and it
    // saves a second walk just to learn how far the bend reaches.
    target.fill(0, 0, width, projection.horizon, palette::rgb(circuit.tone, Role::Sky));

    // The landscape lags the road: a sixth of the far bend, clamped, so a
    // hairpin swings the hills a little instead of flinging them off-screen.
    const int parallax = clampInt(result.farBend / 6, -40, 40);

    // Two cloud banks, drawn with three fills each and no asset. They move with
    // the far ridge, so the sky has depth without a third table.
    // The clouds live between the band and the horizon, not in the middle of the
    // sky: the top of the frame is HUD, and a cloud behind it is a cloud nobody
    // ever sees.
    const palette::Rgb cloud = palette::rgb(Role::CentreLine);
    for (int i = 0; i < 2; ++i) {
        const int cloudX = (width * (i + 1)) / 3 - 18 + parallax / 3 +
                           ((i == 0) ? -12 : 10);
        const int cloudY = projection.horizon - (i == 0 ? 30 : 20);
        const int w = i == 0 ? 18 : 14;
        target.fill(cloudX, cloudY, w, 2, cloud);
        target.fill(cloudX + 3, cloudY - 2, w - 8, 2, cloud);
        target.fill(cloudX + 2, cloudY + 2, w - 4, 1, cloud);
    }
    paintRidge(target, projection.horizon, width, parallax / 2, kRidgeFarPeriod,
               kRidgeFarAmplitude, palette::rgb(circuit.tone, Role::HillFar));
    paintRidge(target, projection.horizon, width, parallax, kRidgeNearPeriod,
               kRidgeNearAmplitude, palette::rgb(circuit.tone, Role::HillNear));

    return result;
}

} // namespace f1::road
