#!/usr/bin/env python3
"""Emit src/generated/circuits.h -- circuits as curvature profiles.

A circuit in this demo is a vector of signed curvatures, one per segment of
`SEGMENT_LENGTH` world units. There is no map, no tile and no coordinate: the
same vector draws the asphalt in perspective (F2), places the traffic (F4) and
plots the minimap (F6).

The generator only emits profiles that provably close, so the "does the lap
return to where it started" test in the host suite is a property of the data
rather than a hope. Each circuit is written as **half a lap plus that half
again**: the second half of the lap is a copy of the first, which is the same
road seen from the other side of the lap. Two things follow, exactly:

  * every half turns half a circle, so the heading after 512 segments returns to
    zero (or to a whole circle the other way round, which is the same loop);
  * the second half's displacement is the first half's rotated by 180 degrees,
    so the two cancel and the loop closes on its origin.

That leaves the whole shape of a half free -- corners, reversals, hooks,
double apexes -- which is how the ten circuits below stop being ten rounded
rectangles. The four-corner family the demo used to ship was the only one the
old "identical corners and cancelling straights" rule could prove closed; the
family it scored against itself is in `test_circuits.cpp` (closest pair 1.0 on
the map).

What the ten are, in the order the demo numbers them, is the `family` column:
an oval, a parallelogram, an hourglass, a bowtie, a folded square, a staircase,
a hook, a notched diamond, a ripple and a needle. They are the same ten shapes
the reference selector draws (an oval, figure-eight-like crossings, hooks,
esses and lobed shapes, all different at a glance), built from this demo's own
numbers.

The script walks the profile with doubles and refuses to write the header if
closure, the half-copy construction, or the sliver/tone/clock/traffic checks
fail -- a check on the *profile*, not on the renderer. It also samples each
circuit's minimap outline and refuses to write two circuits that the band would
draw as the same shape.

Usage:
    python3 tools/generate_circuits.py            # write src/generated/circuits.h
    python3 tools/generate_circuits.py --check    # validate only, write nothing
"""

from __future__ import annotations

import math
import pathlib
import sys

# The demo's angular unit: a full circle is 4096 units, so a quarter is 1024.
# `curve` is a signed int8 in the segment table, which caps a single segment at
# 127 units -- about 11 degrees -- and that is why a corner is a run of
# segments rather than one big number.
QUARTER = 1024
LAP_TURN = 4 * QUARTER
HALF_TURN = LAP_TURN // 2
MAX_CURVE = 127
SEGMENT_LENGTH = 200

# Every lap is 512 segments, and so is every half: the mask that wraps the table
# and the 96-point sampling of the minimap both assume a power of two.
LAP_SEGMENTS = 512
HALF_SEGMENTS = LAP_SEGMENTS // 2

# A clock equal to a perfect lap would be a clock nobody can beat: one corner
# taken wide and the circuit is over before the second lap. The floor below is
# the fastest lap anyone could run (512 segments at HI's 20 segments a second,
# 25.6 s) times this margin, and the table's numbers are all above it. The host
# suite re-checks the same bound (test_every_generated_circuit_has_a_startable_clock).
MIN_LAP_TIME_MARGIN = 1.25

# The fastest lap the car can physically run, in milliseconds: every segment at
# the top gear's ceiling.
FASTEST_LAP_MS_PER_SEGMENT = 1000 / 20

# The start/finish line sits on segment 0, and the band paints a marker there.
# A line drawn in the middle of a corner is a line the eye reads as a kink, so
# every profile opens with at least this many straight segments.
START_STRAIGHT = 4

# Rivals a circuit may put on the road at once; the demo's array is fixed.
MAX_TRAFFIC = 6

# The C++ names of the six tones, in `palette::Tone` order. They are the ROM's
# six race palettes (see `Palette.h`), named after the landscape each one paints.
TONES = ["green", "orange", "meadow", "crimson", "night", "desert"]
TONE_ENUM = ["Green", "Orange", "Meadow", "Crimson", "Night", "Desert"]

# --- The minimap -------------------------------------------------------------
# These five constants and `outline()` mirror src/game/rules/Minimap.h. The host
# suite asserts the outline the panel receives; this copy exists so the
# generator can refuse to write two circuits that would draw the same loop. If
# the header changes, change this: nothing else in the file depends on it.
MINIMAP_POINTS = 96
MINIMAP_STEPS = 32
MINIMAP_SCALE = 100
MINIMAP_TURN = [
    127, 125, 117, 106, 90, 71, 49, 25, 0, -25, -49, -71, -90, -106, -117, -125,
    -127, -125, -117, -106, -90, -71, -49, -25, 0, 25, 49, 71, 90, 106, 117, 125,
]

# Mean `|dx| + |dy|` below which two outlines read as the same shape. The ten
# shipped circuits keep a floor of about 12; the rounded rectangles they replace
# scored 1.0 on their closest pair and five pairs under 1.8. A duplicated family
# with a corner nudged a few segments lands under 6, so this is the line a new
# profile has to beat twice to be the old one again. `test_circuits.cpp` re-checks
# the same number with the same algorithm.
DISTINCT_GAP = 10.0

OUT = pathlib.Path(__file__).resolve().parent.parent / "src" / "generated" / "circuits.h"

# The ten profiles, in the order the demo numbers them.
#
# Each row is the circuit's name, its shape family in words (emitted as the
# comment above its table), the **half lap** as a list of (turn, segments)
# sections, the direction, the lap seconds, the traffic and the tone.
#
# A section of `0` turn is a straight; any other turn is spread as evenly as the
# segment count allows, so a 90-degree corner over 24 segments is twenty-four
# segments of 43 turn units. The half must add up to HALF_SEGMENTS segments and
# exactly HALF_TURN turn units -- the builder checks both before anything else.
#
# The clock and the traffic tighten with the index, so the later levels are
# shorter and busier on the same road; the tone is the circuit's sky (F6) and is
# data like the clock, because the same circuit must not have two skies.
CIRCUITS = [
    (
        "kLongOval",
        "a long oval: two straights and one 180-degree cap per end",
        [(0, 80), (HALF_TURN, 96), (0, 80)],
        1, 41, 3, "green",
    ),
    (
        "kSweeper",
        "a parallelogram: one long 45-degree sweeper against a 135-degree return",
        [(0, 32), (QUARTER // 2, 44), (0, 128), (QUARTER + QUARTER // 2, 20), (0, 32)],
        1, 41, 3, "orange",
    ),
    (
        "kHourglass",
        "an hourglass: two 90s facing each other through a waist",
        [(0, 32), (QUARTER, 44), (0, 24), (QUARTER // 2, 36), (0, 8),
         (-QUARTER // 2, 44), (0, 32), (QUARTER, 16), (0, 20)],
        -1, 40, 3, "meadow",
    ),
    (
        "kBowtie",
        "a bowtie: the road crosses its own middle twice",
        [(0, 46), (-QUARTER // 2, 16), (0, 70), (QUARTER + QUARTER // 2, 36), (0, 28),
         (-QUARTER // 2, 36), (QUARTER + QUARTER // 2, 24)],
        1, 39, 4, "crimson",
    ),
    (
        "kKeyhole",
        "a folded square: one corner turned back into the middle",
        [(0, 36), (QUARTER, 24), (0, 72), (QUARTER, 20), (-QUARTER // 2, 16), (0, 8),
         (QUARTER // 2, 32), (0, 48)],
        1, 38, 4, "night",
    ),
    (
        "kStaircase",
        "a staircase: 90, 45, 135 and a reversal, like three flights of steps",
        [(0, 56), (QUARTER, 16), (0, 40), (QUARTER // 2, 8), (0, 48),
         (QUARTER + QUARTER // 2, 20), (0, 40), (-QUARTER, 12), (0, 16)],
        -1, 38, 4, "desert",
    ),
    (
        "kHook",
        "a hook: a long flat that turns back on itself at one end",
        [(0, 48), (-QUARTER, 44), (0, 32), (QUARTER + QUARTER // 2, 24), (0, 48),
         (QUARTER, 20), (0, 24), (QUARTER // 2, 16)],
        -1, 37, 5, "green",
    ),
    (
        "kNotchedDiamond",
        "a notched diamond: 135-degree ends and one bite out of a side",
        [(0, 4), (-QUARTER, 16), (0, 32), (QUARTER + QUARTER // 2, 44), (0, 84),
         (QUARTER // 2, 32), (0, 20), (QUARTER, 20), (0, 4)],
        -1, 36, 5, "orange",
    ),
    (
        "kRipple",
        "a ripple: four alternating turns, so the body waves",
        [(0, 16), (-QUARTER // 2, 16), (0, 56), (QUARTER + QUARTER // 2, 44), (0, 4),
         (QUARTER // 2, 32), (0, 72), (QUARTER // 2, 12), (0, 4)],
        1, 35, 5, "meadow",
    ),
    (
        "kNeedle",
        "a needle: a long diagonal straight with a hook at its far end",
        [(0, 16), (QUARTER + QUARTER // 2, 44), (-QUARTER, 20), (0, 156),
         (QUARTER + QUARTER // 2, 20)],
        -1, 34, 6, "crimson",
    ),
]


def spread(turn: int, segments: int) -> list[int]:
    """`turn` turn units spread over `segments` segments, summing to exactly it."""
    base, extra = divmod(abs(turn), segments)
    values = [base + (1 if i < extra else 0) for i in range(segments)]
    return [value if turn >= 0 else -value for value in values]


def half_lap(recipe: list[tuple[int, int]], sign: int) -> list[int]:
    """One half of the lap: the recipe flattened to one curvature per segment."""
    segments = sum(count for _, count in recipe)
    assert segments == HALF_SEGMENTS, f"{segments} segments in a half, not {HALF_SEGMENTS}"
    curves: list[int] = []
    for turn, count in recipe:
        curves += [0] * count if turn == 0 else spread(sign * turn, count)
    turned = sum(curves)
    assert abs(turned) == HALF_TURN, f"the half turns {turned}, not +/-{HALF_TURN}"
    assert max(abs(curve) for curve in curves) <= MAX_CURVE, "a segment is sharper than int8"
    return curves


def lap(recipe: list[tuple[int, int]], sign: int) -> list[int]:
    """The lap: the half, then the same half again."""
    first = half_lap(recipe, sign)
    return first + first


def walk(curves: list[int]) -> tuple[float, float, float, float, float, float, float]:
    """Integrate the profile the way the car would drive it.

    Heading is advanced before the step, so the first segment of a corner is
    already turning; that keeps the two halves identical and the closure exact.

    Returns (x, y, heading, min_x, max_x, min_y, max_y), distances in world units.
    """
    heading = 0.0
    x = y = 0.0
    min_x = max_x = 0.0
    min_y = max_y = 0.0
    for curve in curves:
        heading += curve * 2.0 * math.pi / LAP_TURN
        x += math.cos(heading) * SEGMENT_LENGTH
        y += math.sin(heading) * SEGMENT_LENGTH
        min_x = min(min_x, x)
        max_x = max(max_x, x)
        min_y = min(min_y, y)
        max_y = max(max_y, y)
    return x, y, heading, min_x, max_x, min_y, max_y


def truncate(value: int, divisor: int) -> int:
    """`value // divisor` rounded towards zero, the way C++ divides."""
    quotient = abs(value) // divisor
    return quotient if value >= 0 else -quotient


def outline(curves: list[int]) -> tuple[list[int], list[int]]:
    """The minimap outline: the same walk, flat. Mirrors Minimap.h."""
    raw_x = [0] * MINIMAP_POINTS
    raw_y = [0] * MINIMAP_POINTS
    heading = 0
    x = y = 0
    taken = 0
    count = len(curves)
    for i in range(count):
        while taken < MINIMAP_POINTS and taken * count // MINIMAP_POINTS <= i:
            raw_x[taken] = x
            raw_y[taken] = y
            taken += 1
        heading += curves[i]
        step = truncate(heading * MINIMAP_STEPS, LAP_TURN)
        x += MINIMAP_TURN[step & (MINIMAP_STEPS - 1)]
        y += MINIMAP_TURN[(step - MINIMAP_STEPS // 4) & (MINIMAP_STEPS - 1)]

    min_x, max_x = min(raw_x), max(raw_x)
    min_y, max_y = min(raw_y), max(raw_y)
    span_x, span_y = max_x - min_x, max_y - min_y
    span = max(span_x, span_y)
    mid_x, mid_y = (min_x + max_x) // 2, (min_y + max_y) // 2
    landscape = span_y > span_x
    points_x: list[int] = []
    points_y: list[int] = []
    for k in range(MINIMAP_POINTS):
        px = truncate((raw_x[k] - mid_x) * 2 * MINIMAP_SCALE, span)
        py = truncate((raw_y[k] - mid_y) * 2 * MINIMAP_SCALE, span)
        if landscape:
            px, py = py, px
        points_x.append(max(-127, min(127, px)))
        points_y.append(max(-127, min(127, py)))
    return points_x, points_y


def outline_gap(a, b) -> float:
    """Mean gap between two outlines, the best of every shift and both directions."""
    best = 1e9
    for reversal in (False, True):
        points_x, points_y = (b[0][:], b[1][:])
        if reversal:
            points_x.reverse()
            points_y.reverse()
        for shift in range(MINIMAP_POINTS):
            total = 0
            for i in range(MINIMAP_POINTS):
                j = (i + shift) % MINIMAP_POINTS
                total += abs(a[0][i] - points_x[j]) + abs(a[1][i] - points_y[j])
            best = min(best, total / (2.0 * MINIMAP_POINTS))
    return best


def build():
    built = []
    for name, family, recipe, sign, seconds, traffic, tone in CIRCUITS:
        curves = lap(recipe, sign)
        built.append((name, family, curves, seconds, traffic, tone))
    return built


def validate(built) -> None:
    names = set()
    previous_seconds = None
    previous_traffic = -1
    tones = set()
    outlines = []
    for name, family, curves, seconds, traffic, tone in built:
        assert name not in names, f"duplicate circuit name {name}"
        assert tone in TONES, f"{name}: {tone} is not one of {TONES}"
        tones.add(tone)
        names.add(name)
        assert len(curves) == LAP_SEGMENTS, f"{name}: {len(curves)} segments, not {LAP_SEGMENTS}"
        assert len(curves) & (len(curves) - 1) == 0, f"{name}: {len(curves)} is not a power of two"
        assert all(-MAX_CURVE <= c <= MAX_CURVE for c in curves), f"{name}: curve out of int8 range"
        assert any(c != 0 for c in curves), f"{name}: no curvature at all"

        # The construction: half a lap, then the same half again. Heading closes
        # because each half turns half a circle; position closes because the
        # second half is the first half rotated by 180 degrees.
        first = curves[:HALF_SEGMENTS]
        assert curves[HALF_SEGMENTS:] == first, f"{name}: the second half is not the first"
        assert abs(sum(first)) == HALF_TURN, f"{name}: the half does not turn half a circle"

        # Clockwise circuits close on -LAP_TURN; both are a closed loop.
        total = sum(curves)
        assert abs(total) == LAP_TURN, f"{name}: heading closes on {total}, not +/-{LAP_TURN}"

        x, y, heading, min_x, max_x, min_y, max_y = walk(curves)
        # Doubles, 512 steps: a millimetre of drift would be a real asymmetry,
        # so the tolerance is far tighter than anything the eye could see.
        assert abs(x) < 1e-6, f"{name}: loop returns {x:.6f} units off in x"
        assert abs(y) < 1e-6, f"{name}: loop returns {y:.6f} units off in y"
        assert abs(abs(heading) - 2.0 * math.pi) < 1e-9, f"{name}: heading does not close"

        width = max_x - min_x
        height = max_y - min_y
        assert width > 4 * SEGMENT_LENGTH, f"{name}: shape is {width:.0f} units wide, too flat"
        assert height > 4 * SEGMENT_LENGTH, f"{name}: shape is {height:.0f} units tall, too flat"

        # The start/finish line is segment 0, and the band draws its marker
        # there: it has to be a straight, or the marker reads as a kink.
        assert all(first[i] == 0 for i in range(START_STRAIGHT)), (
            f"{name}: the start line is not on a straight"
        )

        # The minimap is the same table walked flat: the outline has to meet
        # itself at the start line, and it has to lie down landscape so the band
        # reads a map and not a bar.
        points_x, points_y = outline(curves)
        assert max(points_x) - min(points_x) >= MINIMAP_SCALE, f"{name}: map is too small"
        assert max(points_y) - min(points_y) <= max(points_x) - min(points_x), (
            f"{name}: the map is not landscape"
        )
        longest = max(
            (points_x[i] - points_x[(i + 1) % MINIMAP_POINTS]) ** 2
            + (points_y[i] - points_y[(i + 1) % MINIMAP_POINTS]) ** 2
            for i in range(MINIMAP_POINTS)
        )
        seam = (points_x[0] - points_x[-1]) ** 2 + (points_y[0] - points_y[-1]) ** 2
        assert seam <= longest, f"{name}: the map outline does not meet at the start line"
        outlines.append(((points_x, points_y), name))

        # The clock has to leave room to drive the lap, and the difficulty has to
        # rise with the index: a later circuit that is easier is a table mistake.
        fastest_ms = len(curves) * FASTEST_LAP_MS_PER_SEGMENT
        assert seconds * 1000 > MIN_LAP_TIME_MARGIN * fastest_ms, (
            f"{name}: a {seconds} s clock is not above the {fastest_ms / 1000:.1f} s fastest lap"
        )
        assert previous_seconds is None or seconds <= previous_seconds, (
            f"{name}: clock {seconds} s is easier than the circuit before it"
        )
        assert 0 <= traffic <= MAX_TRAFFIC, f"{name}: {traffic} rivals do not fit the field"
        assert traffic >= previous_traffic, f"{name}: traffic gets lighter later in the table"
        previous_seconds = seconds
        previous_traffic = traffic

        peak = max(abs(c) for c in curves)
        print(
            f"{name:16s} {len(curves):4d} segments  "
            f"box {width / 1000.0:5.1f}k x {height / 1000.0:5.1f}k  "
            f"map {max(points_x) - min(points_x):3d} x {max(points_y) - min(points_y):3d}  "
            f"peak {peak:3d}  clock {seconds:2d} s  traffic {traffic}  tone {tone:6s} {family}"
        )

    # Two circuits that differ only in direction are the same layout driven
    # backwards, which is fine; identical tables would not be.
    tables = [tuple(curves) for name, family, curves, seconds, traffic, tone in built]
    assert len(set(tables)) == len(tables), "two circuits share a curvature profile"

    # A tone nobody runs would be a palette column nobody sees.
    assert tones == set(TONES), f"the circuits do not use every tone: {sorted(tones)}"

    # And the shapes have to differ, not merely the tables: the map is what the
    # player picks a circuit by, so two circuits that walk into the same outline
    # are the same circuit with two names.
    closest = (1e9, "", "")
    for i in range(len(outlines)):
        for j in range(i + 1, len(outlines)):
            gap = outline_gap(outlines[i][0], outlines[j][0])
            if gap < closest[0]:
                closest = (gap, outlines[i][1], outlines[j][1])
            assert gap >= DISTINCT_GAP, (
                f"{outlines[i][1]} and {outlines[j][1]} read as the same shape "
                f"({gap:.2f} < {DISTINCT_GAP})"
            )
    print(f"\nclosest pair: {closest[1]} / {closest[2]} at {closest[0]:.1f} "
          f"(floor {DISTINCT_GAP})")


def emit(built) -> str:
    lines = [
        "// Generated by tools/generate_circuits.py -- do not edit by hand.",
        "//",
        "// Each circuit is a vector of signed curvatures, one per segment of",
        f"// {SEGMENT_LENGTH} world units. A full circle is {LAP_TURN} turn units, so a lap",
        "// of a closed profile sums to exactly that.",
        "//",
        "// Every lap is half a profile and that half again: the second half of the",
        "// lap is the first half seen from the other side. Heading closes because a",
        "// half turns half a circle, and position closes because the second half is",
        "// the first one rotated by 180 degrees. That is what frees the shape of the",
        "// half -- corners, reversals, hooks -- so the ten circuits are ten shapes",
        "// rather than ten rounded rectangles.",
        "//",
        "// Segment 0 is the start/finish line, and every profile opens with a",
        "// straight so the band's marker sits on one. The host suite re-checks",
        "// closure, the construction and the outline of the ten.",
        "",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        '#include "game/rules/Circuit.h"',
        "",
        "namespace f1::circuits {",
        "",
    ]

    for name, family, curves, seconds, traffic, tone in built:
        lines.append(f"// {family};")
        lines.append(f"// half a lap of {HALF_SEGMENTS} segments, {tone} sky.")
        lines.append(f"inline constexpr Segment {name}[] = {{")
        for start in range(0, len(curves), 16):
            chunk = ", ".join(f"{{{c}, 0}}" for c in curves[start : start + 16])
            lines.append(f"    {chunk},")
        lines.append("};")
        lines.append("")

    lines.append("/// Indexable by the demo's circuit selector.")
    lines.append("inline constexpr Circuit kCircuits[] = {")
    for name, family, curves, seconds, traffic, tone in built:
        lines.append(
            f"    {{{name}, {len(curves)}, {seconds}, {traffic}, "
            f"palette::Tone::{TONE_ENUM[TONES.index(tone)]}}},"
        )
    lines.append("};")
    lines.append("")
    lines.append(f"inline constexpr int kCount = {len(built)};")
    lines.append("")
    lines.append("} // namespace f1::circuits")
    lines.append("")
    return "\n".join(lines)


def main(argv: list[str]) -> int:
    built = build()
    validate(built)
    if "--check" in argv:
        return 0

    OUT.parent.mkdir(parents=True, exist_ok=True)
    text = emit(built)
    OUT.write_text(text, encoding="utf-8")
    print(f"wrote {OUT.relative_to(OUT.parent.parent.parent)} ({len(text)} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
