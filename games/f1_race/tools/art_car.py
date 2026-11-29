#!/usr/bin/env python3
"""Emit src/generated/car.h -- the player's car, traced from the NES CHR ROM.

The shape is not drawn here: it is the assembly the original ROM builds for the
player's car, 16 sprites of 8x8 taken from the sprite pattern table at $0000.

Source tiles, straight from the OAM dump of a race frame:

    row  y=$B8  col x=$70 tile $00            col x=$88 tile $00 (flipped)
    row  y=$C0  col x=$70 tile $02            col x=$88 tile $02 (flipped)
                col x=$78 tile $03            col x=$80 tile $03 (flipped)
    row  y=$C8  col x=$6C tile $04            col x=$8C tile $04 (flipped)
                col x=$74 tile $05            col x=$84 tile $05 (flipped)
                col x=$7C tile $06
    row  y=$D0  col x=$6C tile $07            col x=$8C tile $07 (flipped)
                col x=$74 tile $08            col x=$84 tile $08 (flipped)
                col x=$7C tile $09

40 x 32 pixels, three colour indices. The NES sprite subpalette decides what they
mean -- index 1 dark, index 2 livery, index 3 light -- which is why one tile set
draws the player and every rival: only the palette changes (`assets/Car.h`).

The ASCII below is that assembly, so a reviewer can diff it against the ROM
without decoding hex, and the file stays the single source of truth for both the
car and the five rival sizes (`art_rivals.py` imports it).

Usage:
    python3 tools/art_car.py            # write src/generated/car.h
    python3 tools/art_car.py --check    # validate only, write nothing
"""

from __future__ import annotations

import pathlib
import sys

WIDTH = 40
HEIGHT = 32

# Slots: '.' transparent (index 0, which the engine's 4bpp blitter skips),
# 'a' dark (index 1), 'b' livery (index 2), 'c' light (index 3). Every row is
# exactly WIDTH characters; the tool refuses to write otherwise.
ROWS = [
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    ".......aaaa..................aaaa.......",
    "......acacca.....bccccb.....accaca......",
    "......aaaaaa.cccbccaaccbccc.aaaaaa......",
    "......aaaaaacccbbcaaaacbbcccaaaaaa......",
    "......aaccaaaabbaaabbaaabbaaaaccaa......",
    "......aacaccccccccccccccccccccacaa......",
    "......aacaccccccccccccccccccccacaa......",
    "......aaccaaaaaaaaaaaaaaaaaaaaccaa......",
    ".......acccaaaaaaaccccaaaaaaaccca.......",
    "........cccabbbaaaccccaaabbbaccc........",
    "........cccabbacbbccccbbcabbaccc........",
    ".aaaaaaaccabbacccbccccbcccabbaccaaaaaaa.",
    "aaaaaaaacabbbaccabccccbaccabbbacaaaaaaaa",
    "acaccccaabbbaaaaaaccccaaaaaabbbaaccccaca",
    "aaaaaaaaabaacaacacaccacacaacaabaaaaaaaaa",
    "aaaaaaaaaaaaacacaccaaccacacaaaaaaaaaaaaa",
    "aaaaaaaaabaaccaaccccccccaaccaabaaaaaaaaa",
    "aaaaaaaaaaaaaaaaaacaacaaaaaaaaaaaaaaaaaa",
    "aaaaaaaaaaaaaabbaacaacaabbaaaaaaaaaaaaaa",
    "aaaaaaaaa.acaabbaaaccaaabbaaca.aaaaaaaaa",
    "aaaaaaaaaaa..aaacccaacccaaa..aaaaaaaaaaa",
    "aaaaaaaaa.aa.a.caaccccaac.a.aa.aaaaaaaaa",
    "aaaaaaaaa..aaaaaaaccccaaaaaaa..aaaaaaaaa",
    "aaaaaaaaa........aaaaaa........aaaaaaaaa",
    ".aaaaaaa........................aaaaaaa.",
]

PALETTE = {".": 0, "a": 1, "b": 2, "c": 3}

# How far the turning frame slides toward the inside of the corner. The NES car
# is one picture; the demo keeps the two extra frames because a 2-pixel slide is
# what its steering already reads as, and the ROM has no steering rotation to
# copy.
LEAN = 2

OUT = pathlib.Path(__file__).resolve().parent.parent / "src" / "generated" / "car.h"


def validate() -> None:
    assert len(ROWS) == HEIGHT, f"{len(ROWS)} rows, expected {HEIGHT}"
    for index, row in enumerate(ROWS):
        assert len(row) == WIDTH, f"row {index}: {len(row)} columns, expected {WIDTH}"
        for char in row:
            assert char in PALETTE, f"row {index}: unknown slot {char!r}"


def grid() -> list[list[int]]:
    return [[PALETTE[char] for char in row] for row in ROWS]


def lean(direction: int) -> list[list[int]]:
    """The same frame slid `LEAN` columns, vacated columns transparent."""
    source = grid()
    out = [[0] * WIDTH for _ in range(HEIGHT)]
    for y in range(HEIGHT):
        for x in range(WIDTH):
            source_x = x - direction * LEAN
            if 0 <= source_x < WIDTH:
                out[y][x] = source[y][source_x]
    return out


def pack(frame: list[list[int]]) -> list[int]:
    """Two pixels per byte, low nibble first, row-major."""
    data = []
    for row in frame:
        for x in range(0, WIDTH, 2):
            data.append(row[x] | (row[x + 1] << 4))
    return data


def emit(pixels: list[int]) -> str:
    lines = []
    for i in range(0, len(pixels), 12):
        chunk = ", ".join(str(value) for value in pixels[i:i + 12])
        lines.append("    " + chunk + ",")
    return "\n".join(lines)


def main() -> int:
    validate()
    frames = {
        "kCarCentre": grid(),
        "kCarLeft": lean(-1),
        "kCarRight": lean(+1),
    }
    header = [
        "// Generated by tools/art_car.py -- do not edit by hand.",
        "//",
        "// 40x32 4bpp frame traced from the NES CHR ROM: 16 sprites from pattern",
        "// table $0000, tiles $00 $02 $03 $04 $05 $06 $07 $08 $09 with the right",
        "// column mirrored (see the tool for the OAM assembly). Two pixels per byte,",
        "// low nibble first; index 0 transparent, 1 dark, 2 livery, 3 light.",
        "",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        "namespace f1::generated {",
        "",
        f"inline constexpr int kCarWidth = {WIDTH};",
        f"inline constexpr int kCarHeight = {HEIGHT};",
        "",
    ]
    for name, frame in frames.items():
        header.append(f"inline constexpr std::uint8_t {name}[] = {{")
        header.append(emit(pack(frame)))
        header.append("};")
        header.append("")
    header.append("} // namespace f1::generated")
    text = "\n".join(header) + "\n"
    if "--check" in sys.argv:
        current = OUT.read_text() if OUT.exists() else ""
        if current != text:
            print("car.h is stale", file=sys.stderr)
            return 1
        print("car.h is current")
        return 0
    OUT.write_text(text)
    print(f"wrote {OUT} ({len(pack(frames['kCarCentre']))} bytes per frame)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
