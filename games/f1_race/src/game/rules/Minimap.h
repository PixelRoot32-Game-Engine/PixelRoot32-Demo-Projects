/**
 * @file Minimap.h
 * @brief The circuit's own shape, folded into a box the band can hold.
 *
 * The minimap is not a second description of the circuit: it is the curvature
 * table walked once more. Every segment adds one step of the direction the car
 * would be heading in, heading advances by that segment's curvature as a share
 * of the lap's whole turning, and what comes out is the loop the road draws in
 * perspective -- the same 512 rows, seen from above.
 *
 * The walk is integer and the step table is thirty-two entries, because this
 * runs on the panel: an eighth of a turn of resolution at twenty-odd pixels is
 * not something an eye can find. The result is normalised into a -100..100 box
 * with the loop's own aspect kept, so the band can scale it to any rectangle
 * without stretching the circuit.
 *
 * The box is never rotated, only turned a quarter when the loop comes out
 * taller than it is wide, so the outline's orientation is a function of the
 * table alone: the same circuit lands in the same place on every frame, in
 * every session. The lap starts at index 0 and the walk samples before it
 * steps, so outline point 0 *is* the start/finish line -- `startMarker` hands
 * the band that point and the direction the lap leaves it in, and the band
 * paints the marker the reference has without holding a copy of the circuit.
 *
 * Nothing here needs a renderer, so the host suite can check that the outline
 * closes, stays inside its box and that a lap position maps to the same point
 * twice.
 */
#pragma once

#include <cstdint>

#include "game/rules/Circuit.h"

namespace f1::minimap {

/// Points per outline: five or six segments of a 512-segment lap each. Fewer
/// and the corners of a tight circuit arrive as chamfers at map size; more and
/// the band draws a hundred lines a frame to make a twenty-six pixel loop.
inline constexpr int kPoints = 96;

/// Steps in the direction table: a thirty-second of a turn each.
inline constexpr int kSteps = 32;

/// Extent of a normalised outline on each axis.
inline constexpr int kScale = 100;

/// Index of the start/finish line in every outline: point 0, because the walk
/// samples lap index 0 before it takes its first step.
inline constexpr int kStartIndex = 0;

/// Cosine of each step, scaled to 127. The sine is a quarter turn along it.
inline constexpr std::int8_t kTurn[kSteps] = {
    127,  125,  117,  106,  90,   71,   49,   25,   0,    -25,  -49,  -71,  -90,  -106, -117, -125,
    -127, -125, -117, -106, -90,  -71,  -49,  -25,  0,    25,   49,   71,   90,   106,  117,  125,
};

[[nodiscard]] constexpr std::int8_t cosOf(int step) {
    return kTurn[step & (kSteps - 1)];
}

/// @brief Sine of a step: the cosine a quarter turn back.
[[nodiscard]] constexpr std::int8_t sinOf(int step) {
    return kTurn[(step - kSteps / 4) & (kSteps - 1)];
}

/// The loop as points in -100..100, aspect kept.
struct Shape {
    std::int8_t x[kPoints];
    std::int8_t y[kPoints];
};

/**
 * @brief Where the start/finish line is on the map, and which way the lap runs.
 *
 * `x`/`y` are the line's own point of the outline, so a marker painted there
 * cannot drift off the loop. `dx`/`dy` are one sampling step of the walk, which
 * is the lap's direction at the line: a band that wants a line *across* the
 * road, the way the reference draws it, crosses this vector instead of guessing
 * an angle from two points of a 26-pixel loop.
 */
struct StartMarker {
    int x;   ///< Column of the start/finish line in the -100..100 box.
    int y;   ///< Row of the start/finish line in the -100..100 box.
    int dx;  ///< Column change over the first sampling step.
    int dy;  ///< Row change over the first sampling step.
};

/**
 * @brief The start/finish line of a built outline.
 * @param shape An outline from `build`.
 * @return The line's point and the lap's direction there.
 */
[[nodiscard]] inline StartMarker startMarker(const Shape& shape) {
    const int next = (kStartIndex + 1) % kPoints;
    return StartMarker{shape.x[kStartIndex], shape.y[kStartIndex],
                       shape.x[next] - shape.x[kStartIndex],
                       shape.y[next] - shape.y[kStartIndex]};
}

/**
 * @brief Walks `circuit` into a `Shape`, once per circuit.
 *
 * The shape is the road's own profile: a circuit whose table closes does not
 * need its own picture here, and a table that did not close would show as an
 * outline that does not meet, which is the most useful thing a minimap can say
 * about a broken track.
 */
inline void build(const Circuit& circuit, Shape& shape) {
    for (int k = 0; k < kPoints; ++k) {
        shape.x[k] = 0;
        shape.y[k] = 0;
    }
    if (circuit.count <= 0) {
        return;
    }

    // The heading is measured against the lap's own full circle, which
    // `validate()` in the generator proves every table closes on. Summing the
    // *unsigned* curvature would be the same number for a convex lap and a
    // bigger one for a lap that reverses -- and a divisor that grows with the
    // reversals bends the drawing away from the road it is supposed to be, to
    // the point where the outline no longer meets itself.
    std::int32_t signedTurn = 0;
    for (int i = 0; i < circuit.count; ++i) {
        signedTurn += circuit.segments[i].curve;
    }
    if (signedTurn == 0) {
        // A table that turns neither way is not a loop; the band keeps its dot.
        return;
    }

    /// Raw positions are steps of the walk, so a lap fits them in sixteen bits.
    std::int16_t rawX[kPoints] = {};
    std::int16_t rawY[kPoints] = {};

    std::int32_t heading = 0;
    std::int32_t x = 0;
    std::int32_t y = 0;
    int next = 0;
    for (int i = 0; i < circuit.count && next < kPoints; ++i) {
        // Sample before stepping, so point 0 is the start line and the last
        // point is one sample short of coming back to it.
        while (next < kPoints && next * circuit.count / kPoints <= i) {
            rawX[next] = static_cast<std::int16_t>(x);
            rawY[next] = static_cast<std::int16_t>(y);
            ++next;
        }
        heading += circuit.segments[i].curve;
        const int step = static_cast<int>(heading * kSteps / kLapTurnUnits);
        x += cosOf(step);
        y += sinOf(step);
    }

    std::int32_t minX = rawX[0];
    std::int32_t maxX = rawX[0];
    std::int32_t minY = rawY[0];
    std::int32_t maxY = rawY[0];
    for (int k = 1; k < kPoints; ++k) {
        minX = rawX[k] < minX ? rawX[k] : minX;
        maxX = rawX[k] > maxX ? rawX[k] : maxX;
        minY = rawY[k] < minY ? rawY[k] : minY;
        maxY = rawY[k] > maxY ? rawY[k] : maxY;
    }

    const std::int32_t spanX = maxX - minX;
    const std::int32_t spanY = maxY - minY;
    const std::int32_t span = spanX > spanY ? spanX : spanY;
    if (span <= 0) {
        return;
    }

    const std::int32_t midX = (minX + maxX) / 2;
    const std::int32_t midY = (minY + maxY) / 2;

    // The band's map is wider than it is tall in the reading, and the circuits
    // are three times longer than they are broad: a loop taller than it is wide
    // is turned a quarter so it lies down like a map, not like a bar.
    const bool landscape = spanY > spanX;

    for (int k = 0; k < kPoints; ++k) {
        // One divisor for both axes: a circuit drawn to fill a square is the
        // circuit, where one drawn to fill a rectangle is a different track.
        std::int32_t px = (rawX[k] - midX) * 2 * kScale / span;
        std::int32_t py = (rawY[k] - midY) * 2 * kScale / span;
        if (landscape) {
            const std::int32_t turn = px;
            px = py;
            py = turn;
        }
        px = px > 127 ? 127 : (px < -127 ? -127 : px);
        py = py > 127 ? 127 : (py < -127 ? -127 : py);
        shape.x[k] = static_cast<std::int8_t>(px);
        shape.y[k] = static_cast<std::int8_t>(py);
    }
}

/// @brief Which outline point a lap position is at.
[[nodiscard]] inline int indexAt(const Circuit& circuit, std::uint32_t lapQ8) {
    if (circuit.count <= 0) {
        return 0;
    }
    const std::uint32_t lap = static_cast<std::uint32_t>(circuit.count) << 8;
    std::uint32_t index = lapQ8 * static_cast<std::uint32_t>(kPoints) / lap;
    if (index >= static_cast<std::uint32_t>(kPoints)) {
        index = kPoints - 1;
    }
    return static_cast<int>(index);
}

} // namespace f1::minimap
