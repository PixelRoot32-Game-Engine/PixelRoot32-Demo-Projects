# Asset provenance

Every graphic in this demo is either derived from the supplied `F-1 Race (Japan) (Beta).nes`
(SHA-256 `4230997c…21c90`, mapper 0) or reconstructed from it. The pack directory is
gitignored: only the demo's own generators and tables are committed, and each carries the
tile ids it came from.

The evidence came from a local NROM emulator written for this pass (CPU + PPU, sprite-0 hit,
per-scanline scroll timeline) plus a 6502 disassembler. That rig lives inside the pack and is
not shipped. It is what makes the claims below observable rather than remembered.

| Demo asset | Lives in | Source | Palette | Evidence |
|---|---|---|---|---|
| Player car, 40x32 | `src/generated/car.h` (tool: `tools/art_car.py`) | sprite table tiles `$00 $02 $03 $04 $05 $06 $07 $08 $09`, five columns by four rows, right column mirrored | sprite subpalette 4: `$0F` dark, `$16` body, `$30` light | OAM dump during a race: rows y=`$B8/$C0/$C8/$D0`, columns x=`$6C/$74/$7C/$84/$8C` |
| Rival cars, five sizes | `src/generated/rivals.h` (tool: `tools/art_rivals.py`) | the player's frame, sampled down with nearest neighbour | subpalettes 4/5/6/7 | the beta places no opponent sprites in 900 frames at any skill level, so rivals reuse the one car the ROM draws, under the subpalettes the ROM reserves for it |
| Band geometry | `src/game/render/HudLayout.h` | nametable rows 2..5 (y = 16..47), 32 px tall, and columns 2..29 — a 224-px field inset 16 px from each edge of the console's 256 | background subpalettes 2 and 3 | nametable + attribute dump of a race frame; the black field's bounding box measures x = 16..239, y = 16..47 in the framebuffer |
| Tachometer | `HudLayout.h`, `HudPainter.h` | tiles `$41 $47 $42 $39 $3D $3E $36 $3F $40` | `$0F` dark, `$26` salmon, `$2C` cyan | bar tops measured pixel by pixel off the rendered frame: sixteen 3-px bars at 4-px pitch, four climbing 4 px each, the rest flat |
| Speed digits | `HudPainter.h` (`paintDigit`) | two-tile-tall readout, 8x16 per digit | `$26` salmon | the speed column is tiles 6..8 of the band |
| `km/h` unit | `HudPainter.h` (`kUnitRows`) | background tiles `$3D $3E` over `$3F $40` | `$2C` cyan | tile bitmaps traced straight out of the pattern table |
| LOW/HI tower | `HudLayout.h`, `HudPainter.h` | labels `$29 $2A` / `$11 $12`, trapezoids `$4C $4D` / `$4E $4F` | lit gear `$26`, idle `$00` | row widths measured off the frame: 13, 11, 9, 7 |
| Circuit map | `HudPainter.h` (`paintMinimap`) | the ROM's nine-by-four-tile box at columns 21..29 | loop `$26`, finish `$2C`, car `$30` | the ROM's second marker colour is the cyan tick; the car is the white dot |
| START banner | `src/game/rules/RoadSigns.h` | ten sprites: `$EF $39 / $F0 $F0 / $E6 $E6 / $F1 $F2 / $F0 $F0` at x=`$1C`/`$24`, with the right-hand tiles flipped only where the OAM attribute says `$40` | `$0F`, `$16`, `$30` | OAM dump of a lap: the banner's OAM y grows `$99`→`$B3` and its x runs to the frame edge, i.e. it slides with the road. It is drawn in whole divisions (1, 1/2, 1/4) by distance — deviation D4 |
| Landscape, six variants | `src/game/rules/Palette.h` | PRG prefix table `$C93A-$C969` + shared tail `$C922-$C939` | the ROM's own NES codes, snapped to RGB332 | disassembly of `$C560` and of the selector fold at `$ECE1`; palette RAM read back at run time |
| Title screen | `src/game/render/TitlePainter.h` | nametable 0 of the title: banner rows 3..6 with the notch, `F-1` at rows 2..6 cols 11..21, `RACE` at rows 9..13 cols 5..27 (background tiles `$2E`, `$2D`, `$FA-$FF`, `$A9`, `$BA`) | menu palette `$EC8F-$ECAE`: `$21` logotype, `$26` level rows, `$38` marker, `$2A` TOP row, `$30` licence | rig capture of the settled title; the two logotype blocks and the banner compare pixel for pixel against the emulator's framebuffer |

## What is reconstructed rather than proven

- **Rival cars.** The supplied beta never places an opponent sprite; the field is the player's
  16 sprites, two START signs, four cloud tiles, one horizon bar and one dot — 42 sprites in
  the busiest frame. The rivals therefore reuse the player's picture under the ROM's other
  sprite subpalettes, which is what the hardware would have done with them.
- **Striped post and arrow board.** Sprite tiles `$0A-$0F` exist in the pattern table and are
  never placed by this build's race screen. Their assemblies stay as the demo's own primitive
  marks for now; a retail capture would settle them.
- **Map shape per circuit.** The beta's map is a nine-by-four box with a cyan tick and a white
  marker; the loop drawn inside it is the demo's own outline, which is what the retail screen
  shows.
- **Band width.** The original's field is 224 px on a 256 screen, i.e. 16/256 of
  the width on each side, and its columns are offsets inside that field. The demo
  keeps the proportion, so the field is 15 px in from each edge at 240 and 20 at
  320, and every readout moves with it. The console's 256 leaves the map 72 px;
  a 240-px canvas leaves it 57, because the map is the element that gives way —
  the readouts keep their absolute columns. On a wider canvas the map grows back,
  capped at three times its height.
- **Eye and band.** The ROM draws its road band as one fixed trapezoid in the
  nametable and writes the PPU's horizontal scroll per scanline: a sampled frame
  runs `124, 126, 134, ... 284`, i.e. about 1.3 px per line, so the near tarmac
  sweeps while the horizon stays. The demo reproduces that as a lateral eye
  position applied to every row in proportion to its own half width — 88 % of the
  car's travel — and leaves the remaining 12 % as the car's movement on screen,
  which is the ~10 px the ROM's sprite strays from x=128. `road::Camera::xQ8` is
  that value and `road::bottomCentre` is where the car is placed against it. The
  eye follows the car with a 160 ms first-order lag (`Drive::kEyeLagMs`) and is
  capped at 154 units a second (`Drive::kEyeMaxRateQ8`), because the wheel is
  digital: at 30 fps one held frame moves the car 21 units, and an eye that copied
  it shifted the band's bottom edge seven pixels per tap — a curve read as a
  vibration. The cap is the ROM's own speed: measured frame by frame, its tarmac's
  right edge walks one pixel per frame at 60 Hz while a direction is held (eighteen
  pixels in forty frames). With both, a tap moves the band one pixel and a held
  direction slides it at the original's rate, so a two-pixel dash never skips six.
  The bend itself is integrated in Q8 from the camera, splitting each row's step at
  segment boundaries: with whole segments the centre of a row jumped two pixels and
  came back every time the car crossed a boundary, which is what made the dashes
  and the rivals shimmer.
- **One banner per lap.** The circuit tables are half a lap repeated, so their
  halfway point is the far side of the circuit, not a second start line. An earlier
  phase put a "goal" banner there; once the art became the ROM's START sign, it read
  as the lap restarting mid-circuit. The mark is gone and the line is drawn once per
  lap, at segment 0, on both verges — which is what the ROM's OAM shows.
- **Board scale.** The original's banner is a fixed 16x40 sprite because its
  roadside scrolls instead of converging; the demo's road is a projection, where
  a fixed 40-pixel board thirty segments away would stand as tall as the whole
  band. It is therefore drawn at 1:1, 1/2 or 1/4 by distance, nearest neighbour
  only, and shows inside 32 segments of the line.
- **Title inks.** The demo's `hud::Ink` set has no green: the ROM's `$2A` TOP row
  is drawn in cyan and the `$26` vermilion level rows in red. The words use the
  engine's 5x7 face, so `©` is omitted from the licence line; the two logotypes
  and the banner are the ROM's pixels.
- **Palette per circuit.** The ROM rolls one of six variants pseudo-randomly per race
  (the fold at `$ECE1` feeds the selector in `$2E`), so circuit 1 renders orange-ground in one
  run and green-ground in another. The demo assigns variant `circuit % 6` instead, so a
  circuit always looks like itself and all six landscapes appear.
- **End of circuit and the circuit's screen.** The sequence has two beats and
  two kinds of evidence. The car's departure is a reconstruction of the user's
  description: the finished car recedes through the same five size tiers the ROM's
  one car already yields for the rivals, until its top row crosses the horizon. The
  presentation that follows is the retail game's full screen -- black, a checkered
  frame, the circuit's loop and `CIRCUIT No.N` in green -- which the supplied beta
  does not contain: this build only has the small caption over the road. The screen
  is therefore reconstructed from the retail capture, with the loop being the demo's
  own `minimap::Shape` folded from the curvature table. No new asset is stored for
  either beat.
