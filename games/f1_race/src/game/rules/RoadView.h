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
#include "game/rules/RoadSigns.h"
#include "game/rules/Roadside.h"

namespace f1::road {

/// How far ahead, in segments, a board is worth drawing.
///
/// The walk reaches hundreds of segments into the distance, and a board is a
/// fixed 40-pixel sprite, so without a budget it would appear as a speck at the
/// horizon half a lap early. The original keeps its banner in view for about
/// half a second at racing speed; this is the same idea measured in road, not in
/// frames, so it also works for a car that is crawling.
constexpr std::uint32_t kBoardMaxDistance = 32;

/// @brief True when a board `distance` segments ahead is worth drawing.
[[nodiscard]] constexpr bool boardVisible(std::uint32_t distance) {
    return distance <= kBoardMaxDistance;
}

/// @brief The whole division a board at `distance` is drawn at: 1, 2 or 4.
///
/// Three bands, not a continuous scale: the art must stay on whole pixels, so
/// the board halves and quarters instead of resampling.
[[nodiscard]] constexpr int boardDivideFor(std::uint32_t distance) {
    return distance <= 8 ? 1 : (distance <= 22 ? 2 : 4);
}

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
               int frameWidth, int boardDivide = 1) {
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
            // The original's START banner: 16x40 of sprite, white with red
            // lettering. It stands on its own row and is drawn a whole division
            // smaller for each band of distance, so a board forty segments away
            // is a tick at the horizon and the one beside the car is the board
            // the reference shows.
            const int width = roadside::kSignWidth / (boardDivide < 1 ? 1 : boardDivide);
            const int height = roadside::kSignHeight / (boardDivide < 1 ? 1 : boardDivide);
            const int x = side < 0 ? row.left() - width - 1 : row.right() + 1;
            roadside::paintStartSign(target, x, row.y + 1 - height, frameWidth,
                                     boardDivide);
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

    // A mark is painted once per segment, on the segment's NEAREST row: the walk
    // runs from the horizon towards the camera, so the row a segment had before
    // the next one appears is the one closest to the driver. Painting it on the
    // far row instead would put every board at the horizon, where a fixed-size
    // sign has no room and the perspective has already flattened it.
    std::uint16_t lastLeft = 0xFFFFu;
    std::uint16_t lastRight = 0xFFFFu;
    Row nearestLeft{};
    Row nearestRight{};
    bool leftPending = false;
    bool rightPending = false;

    // The arrow is the one mark that needs the road's own data: it goes on the
    // outside of the bend, and the sign of the curvature says which side that is.
    // Everything else is a rule over the segment index.
    auto paintSegment = [&](int side, std::uint16_t segment, const Row& row) {
        const roadside::Kind kind = roadside::markAt(segment, circuit.count, side);
        if (kind == roadside::Kind::None) {
            return;
        }
        const std::int8_t curve = segmentAt(circuit, segment).curve;
        if (kind == roadside::Kind::Arrow && (curve == 0 || side != (curve > 0 ? -1 : 1))) {
            return;
        }
        paintMark(target, row, kind, side, width);
    };

    // A board is placed by its DISTANCE from the camera, not by "is its segment
    // in the walk". The walk reaches hundreds of segments ahead near the
    // horizon, so testing the segment made the sign appear half a lap early and
    // come and go as the row/segment quantisation shifted; a distance is
    // monotonic, so the board slides in from the horizon, down the verge, and
    // out of the frame after the line, which is what the original's sprites do
    // (their OAM y grows from $99 to $B3).
    const std::uint32_t mask = maskOf(circuit);
    const std::uint32_t cameraSegment = (camera.zQ8 >> 8) & mask;
    const std::uint32_t startDistance =
        (static_cast<std::uint32_t>(0) - cameraSegment) & mask;
    const std::uint32_t goalDistance =
        ((static_cast<std::uint32_t>(circuit.count) / 2u) - cameraSegment) & mask;

    struct BoardSlot {
        Row row{};
        std::uint32_t wanted = 0;
        bool found = false;   ///< A row at or beyond the distance was seen.
        Row nearest{};
        bool hasNearest = false;
    };
    BoardSlot start;
    BoardSlot goal;
    start.wanted = startDistance;
    goal.wanted = goalDistance;

    const bool startWanted = boardVisible(start.wanted);
    const bool goalWanted = boardVisible(goal.wanted);

    auto place = [&](BoardSlot& slot, bool wanted, const Row& row) {
        if (!wanted) {
            return;
        }
        const std::uint32_t distance =
            (static_cast<std::uint32_t>(row.segment) - cameraSegment) & mask;
        slot.nearest = row;
        slot.hasNearest = true;
        if (!slot.found && distance >= slot.wanted) {
            slot.row = row;
            slot.found = true;
        }
    };

    const WalkResult result = walk(projection, circuit, camera, [&](const Row& row) {
        paintRow(target, row);

        place(start, startWanted, row);
        place(goal, goalWanted, row);

        auto track = [&](std::uint16_t& last, Row& nearest, bool& pending, int side) {
            if (row.segment != last) {
                if (pending && last != 0xFFFFu) {
                    paintSegment(side, last, nearest);
                }
                last = row.segment;
                pending = false;
            }
            // A fixed-size board needs room outside the verge; the rows that have
            // it are the middle distance, so those are the ones it may use. Other
            // marks scale with their row and take the nearest one.
            const roadside::Kind kind = roadside::markAt(row.segment, circuit.count, side);
            if (kind == roadside::Kind::Start || kind == roadside::Kind::Goal) {
                return;  // The boards are placed after the walk, at a fixed distance.
            }
            nearest = row;
            pending = true;
        };
        track(lastLeft, nearestLeft, leftPending, -1);
        track(lastRight, nearestRight, rightPending, 1);
    });

    // The segment the camera is standing on has no successor to flush it.
    if (leftPending && lastLeft != 0xFFFFu) {
        paintSegment(-1, lastLeft, nearestLeft);
    }
    if (rightPending && lastRight != 0xFFFFu) {
        paintSegment(1, lastRight, nearestRight);
    }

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
    const palette::Rgb cloud = palette::rgb(circuit.tone, Role::Cloud);
    for (int i = 0; i < 2; ++i) {
        const int cloudX = (width * (i + 1)) / 3 - 18 + parallax / 3 +
                           ((i == 0) ? -12 : 10);
        const int cloudY = projection.horizon - (i == 0 ? 30 : 20);
        const int w = i == 0 ? 18 : 14;
        target.fill(cloudX, cloudY, w, 2, cloud);
        target.fill(cloudX + 3, cloudY - 2, w - 8, 2, cloud);
        target.fill(cloudX + 2, cloudY + 2, w - 4, 1, cloud);
    }
    // One mountain colour, two silhouettes: the ROM's mountain band is a single
    // colour, and the two ridges only differ in depth and parallax.
    const palette::Rgb hill = palette::rgb(circuit.tone, Role::Hill);
    paintRidge(target, projection.horizon, width, parallax / 2, kRidgeFarPeriod,
               kRidgeFarAmplitude, hill);
    paintRidge(target, projection.horizon, width, parallax, kRidgeNearPeriod,
               kRidgeNearAmplitude, hill);

    // The boards stand in front of everything: they are sprites in the original
    // and their tops reach into the sky the ridges just painted. A board whose
    // distance is past every row falls back to the nearest one, so it leaves the
    // frame with the road instead of blinking out one segment early.
    auto drawBoard = [&](BoardSlot& slot, roadside::Kind kind) {
        if (!slot.found && !slot.hasNearest) {
            return;
        }
        const Row& row = slot.found ? slot.row : slot.nearest;
        // Whole divisions only: full size inside eight segments, half to
        // twenty-two, a quarter beyond, which is where the band is too narrow
        // for anything bigger.
        const int divide = boardDivideFor(slot.wanted);
        paintMark(target, row, kind, -1, width, divide);
        paintMark(target, row, kind, 1, width, divide);
    };
    drawBoard(start, roadside::Kind::Start);
    drawBoard(goal, roadside::Kind::Goal);

    return result;
}

} // namespace f1::road
