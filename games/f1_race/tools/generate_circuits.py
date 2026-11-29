#!/usr/bin/env python3
"""Emit src/generated/circuits.h -- circuits as curvature profiles.

A circuit in this demo is a vector of signed curvatures, one per segment of
`kSegmentLength` world units. There is no map, no tile and no coordinate: the
same vector draws the asphalt in perspective (F2), places the traffic (F4) and
plots the minimap (F6).

The generator only emits profiles that provably close, so the "does the lap
return to where it started" test in the host suite is a property of the data
rather than a hope:

  * every circuit is four 90-degree corners joined by straights, so the heading
    returns to zero after 4096 turn units (the demo's full circle);
  * the two pairs of opposite straights have the same lengths, so their
    displacements cancel exactly and the loop closes on its origin.

The script walks the profile with doubles and refuses to write the header if
either property fails -- a check on the *profile*, not on the renderer.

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
MAX_CURVE = 127
SEGMENT_LENGTH = 200

# Nominal pace used to derive each circuit's clock: what a car covers at the
# demo's cruise speed (20 segments of 200 units per second). The clock is data
# the timer reads in F3, not a measurement.
NOMINAL_SPEED = 4000

# A clock equal to a perfect lap would be a clock nobody can beat: one corner
# taken wide and the circuit is over before the second lap. The floor below is
# the fastest lap anyone could run (512 segments at HI's 20 segments a second,
# 25.6 s) times this margin, and the table's numbers are all above it. The host
# suite re-checks the same bound (test_every_generated_circuit_has_a_startable_clock).
MIN_LAP_TIME_MARGIN = 1.25

# The fastest lap the car can physically run, in milliseconds: every segment at
# the top gear's ceiling.
FASTEST_LAP_MS_PER_SEGMENT = 1000 / 20

OUT = pathlib.Path(__file__).resolve().parent.parent / "src" / "generated" / "circuits.h"


def quarter(segments: int, sign: int) -> list[tuple[int, int]]:
    """A 90-degree corner in `segments` pieces, summing to exactly `QUARTER`."""
    base, extra = divmod(QUARTER, segments)
    return [(sign * (base + (1 if i < extra else 0)), 1) for i in range(segments)]


def circuit(corner: int, straight_a: int, straight_b: int, sign: int = 1):
    """A closed rounded rectangle: Q La Q Lb Q La Q Lb.

    All four corners are identical and the straights come in pairs, so the
    heading closes after 4096 units and the four straight displacements cancel.
    """
    sections: list[tuple[int, int]] = []
    for run in (straight_a, straight_b, straight_a, straight_b):
        sections += quarter(corner, sign)
        sections.append((0, run))
    return sections


def flatten(sections: list[tuple[int, int]]) -> list[int]:
    out: list[int] = []
    for curve, count in sections:
        out += [curve] * count
    return out


def walk(curves: list[int]) -> tuple[float, ...]:
    """Integrate the profile the way the car would drive it.

    Heading is advanced before the step, so the first segment of a corner is
    already turning; that keeps the four corners identical and the closure
    exact.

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


# The ten profiles, in the order the demo numbers them.
#
# name, corner segments, straight a, straight b, direction, lap seconds, traffic, tone
#
# Every one is 4 * corner + 2 * a + 2 * b = 512 segments, and `a + b` must be
# `256 - 2 * corner` for the pair of opposite straights to cancel and the profile
# to close. The corner length is what the lap feels like: 10 segments per quarter
# is 102 turn units a segment (the tightest the int8 table allows), 48 is 21 and
# reads as a long sweeper. The clock and the traffic tighten with the index, so
# the later levels are shorter and busier on the same road.
#
# The tone is the circuit's sky (F6): the four landscape roles resolved from
# `palette::kTones` instead of the base table. It is data like the clock, not a
# property of the level, because the same circuit must not have two skies.
CIRCUITS = [
    ("kLongStraights", 24, 168, 40, 1, 41, 3, "day"),
    ("kSweepers", 16, 192, 32, 1, 41, 3, "day"),
    ("kKinetic", 40, 128, 48, -1, 40, 3, "sunset"),
    ("kTightEnds", 12, 176, 56, 1, 39, 4, "sunset"),
    ("kHairpins", 10, 180, 56, -1, 38, 4, "night"),
    ("kFastStretch", 20, 184, 32, 1, 38, 4, "night"),
    ("kSlowCorners", 48, 120, 40, 1, 37, 5, "forest"),
    ("kWideSweeps", 28, 152, 48, -1, 36, 5, "forest"),
    ("kCornerHeavy", 32, 144, 48, -1, 35, 5, "night"),
    ("kLongRun", 14, 200, 28, 1, 34, 6, "sunset"),
]

# Rivals a circuit may put on the road at once; the demo's array is fixed.
MAX_TRAFFIC = 6


# The C++ names of the four tones, in `palette::Tone` order.
TONES = ["day", "sunset", "night", "forest"]
TONE_ENUM = ["Day", "Sunset", "Night", "Forest"]


def build() -> list[tuple[str, list[int], int, int, int, str]]:
    out = []
    for name, corner, straight_a, straight_b, sign, seconds, traffic, tone in CIRCUITS:
        curves = flatten(circuit(corner, straight_a, straight_b, sign))
        out.append((name, curves, corner, seconds, traffic, tone))
    return out


def validate(built) -> None:
    names = set()
    previous_seconds = None
    previous_traffic = -1
    tones = set()
    for name, curves, corner, seconds, traffic, tone in built:
        assert name not in names, f"duplicate circuit name {name}"
        assert tone in TONES, f"{name}: {tone} is not one of {TONES}"
        tones.add(tone)
        names.add(name)
        assert len(curves) & (len(curves) - 1) == 0, f"{name}: {len(curves)} is not a power of two"
        assert all(-MAX_CURVE <= c <= MAX_CURVE for c in curves), f"{name}: curve out of int8 range"
        # Clockwise circuits close on -LAP_TURN; both are a closed loop.
        total = sum(curves)
        assert abs(total) == LAP_TURN, f"{name}: heading closes on {total}, not +/-{LAP_TURN}"
        assert any(c != 0 for c in curves), f"{name}: no curvature at all"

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

        print(
            f"{name:16s} {len(curves):4d} segments  "
            f"box {width / 1000.0:5.1f}k x {height / 1000.0:5.1f}k  "
            f"corner {corner:2d} seg  curvature {QUARTER // corner:3d}  "
            f"clock {seconds:2d} s  traffic {traffic}  tone {tone}"
        )

    # Two circuits that differ only in direction are the same layout driven
    # backwards, which is fine; identical tables would not be.
    tables = [tuple(curves) for name, curves, corner, seconds, traffic, tone in built]
    assert len(set(tables)) == len(tables), "two circuits share a curvature profile"

    # A tone nobody runs would be a palette column nobody sees.
    assert tones == set(TONES), f"the circuits do not use every tone: {sorted(tones)}"


def emit(built) -> str:
    lines = [
        "// Generated by tools/generate_circuits.py -- do not edit by hand.",
        "//",
        "// Each circuit is a vector of signed curvatures, one per segment of",
        f"// {SEGMENT_LENGTH} world units. A full circle is {LAP_TURN} turn units, so a lap",
        "// of a closed profile sums to exactly that. The host suite re-checks the",
        "// closure it depends on; this file is the data, not a promise.",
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

    for name, curves, corner, seconds, traffic, tone in built:
        lines.append(
            f"// 4 corners of {corner} segments, {QUARTER // corner} turn units each, "
            f"{tone} sky."
        )
        lines.append(f"inline constexpr Segment {name}[] = {{")
        for start in range(0, len(curves), 16):
            chunk = ", ".join(f"{{{c}, 0}}" for c in curves[start : start + 16])
            lines.append(f"    {chunk},")
        lines.append("};")
        lines.append("")

    lines.append("/// Indexable by the demo's circuit selector.")
    lines.append("inline constexpr Circuit kCircuits[] = {")
    for name, curves, corner, seconds, traffic, tone in built:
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
