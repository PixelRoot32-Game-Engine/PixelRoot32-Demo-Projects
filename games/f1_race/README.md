# F-1 Race

> **⚠️ UNOFFICIAL CLONE — DEMONSTRATION ONLY**
>
> A clone of the 1984 Famicom racing game, written from scratch and shipped
> **for demonstration purposes only**. *F-1 Race* is a trademark of Nintendo;
> this demo is not affiliated with, endorsed by, or licensed by Nintendo, and
> reproduces none of the original's art, music, circuit data or code. The
> circuits are new curvature profiles, the cars are drawn here, and the sounds
> (when they land) are synthesised from original note data.

> **Demonstration project** — provided as an example of what the PixelRoot32
> Game Engine can do. It is not a product: parts may be incomplete,
> experimental, or deliberately simplified to keep one idea in focus.

**A rear-view Formula 1 arcade racer on a 240×240 panel, where the circuit is a
table of curvatures rather than a map.** The same segment vector draws the
asphalt in perspective, places the traffic, decides the collisions and draws the
minimap in the band. Ten circuits of two bytes per segment, three overlapping
levels, no tilemap, no texture, no asset file.

**This repository state is phase F5, with its assets reworked.** The game has a
shape: ten circuits, three overlapping skill levels (1–5, 3–7, 6–10 as the manual
lists them) and a title screen that chooses between them. Since the last pause
the cars are drawn properly — a 32×22 player's car and five sizes of rival, so
the field shrinks with distance — and the band carries a minimap of the circuit
with the car's place on it. F4's traffic and crash are behind that, then F3's two
gears, lap clock and HUD proved at compile time, then F2's road: a projection
built one screen row at a time, tarmac written as raw spans. The frame still has
exactly two writers, which still agree.

Select on a board still opens the **colour probe** from phase F1: it draws each
palette role twice, reads the raw ones back and reports `PASS n/n`. That is the
contract the road renderer depends on, and it is worth re-checking on real
hardware rather than trusting a simulator.

Language: C++17  
Engine: `gperez88/PixelRoot32-Game-Engine@^1.15.0`  
Environments: `native`, `esp32dev_ST7789`, `esp32dev_ILI9341`, `host_test`  
Category: Games

## Requirements (build flags)

Set in [`lib/platformio.ini`](lib/platformio.ini):

| Flag | Value | Why |
|------|-------|-----|
| `PIXELROOT32_ENABLE_4BPP_SPRITES` | on | The player's car and the rivals are 16-colour sprites. Without it the sprite descriptors compile to nothing. The engine cannot scale a 4bpp blit, so the rivals ship as five sizes and the road picks one per row; nothing is resampled at run time. |
| `PIXELROOT32_ENABLE_AUDIO` | `0` | No sound in this phase. F6 turns it on with its own measured cost; the platform wiring for I2S and SDL2 audio is already there behind the flag. |
| `PIXELROOT32_ENABLE_PARTICLES` | `0` | No effects yet. |
| `PIXELROOT32_ENABLE_UI_SYSTEM` | `0` | The HUD is `Renderer` text and rectangles; a layout tree would be dead weight. |
| `PIXELROOT32_ENABLE_PHYSICS` | `0` | Collision is two integers compared in `src/game/rules/` — a length and a lateral overlap — not a collider graph. |
| `PIXELROOT32_ENABLE_GAMEPLAY_GRID_SPACE` | `0` | The car moves continuously in `z` and `x`; there is no grid. |
| `PIXELROOT32_ENABLE_DEPTH_SORT` | `0` | Traffic is painted in `z` order by construction (far to near), so a per-frame sort would only re-derive it. |
| `PIXELROOT32_ENABLE_DIRTY_REGIONS` | `0` | The scene repaints the whole framebuffer every frame from raw spans. It never calls `Renderer` for the road, so the dirty grid would track cells nothing marks, and `beginFrame()` would clear a surface that is overwritten anyway. |
| `PIXELROOT32_TFT_12BIT_COLOR` | `1` | RGB444 over the wire on both ESP32 targets. The road palette is chosen on the RGB332 grid, which is a strict subset of RGB444, so 12-bit transfer cannot collapse two of its colours. |

## Platforms

| Environment | Display | Driver | Input |
|-------------|---------|--------|-------|
| `native` | 320×240 logical | SDL2 (`DisplayType::NONE`) | Keyboard (SDL scancodes) |
| `esp32dev_ST7789` | 240×240 ST7789 | TFT_eSPI | 6 GPIO buttons + Start/Select |
| `esp32dev_ILI9341` | 240×320 ILI9341 (rotation 3, effective 320×240) | TFT_eSPI | 6 GPIO buttons + Start/Select |

**ST7789 buttons:** Up 32, Down 27, Left 33, Right 14, A 13, B 12, Start 34, Select 35.  
**ILI9341 (Cheap Yellow Display) buttons:** Up 32, Down 33, Left 25, Right 26, A 27, B 13, Start 34, Select 35.

Both maps are `top_down_city`'s, unchanged: F-1 Race needs exactly six inputs —
left/right to steer, up/down to shift, A to accelerate, B to brake.

## Controls

| Action | Native | ESP32 |
|--------|--------|-------|
| Steer the car across the road | Left / Right arrows | D-pad left / right |
| Throttle | Space (A) | A |
| Brake | S (B) | B |
| Shift up / down | Up / Down arrows | D-pad up / down |
| Next circuit | Escape (Start) | Start |
| Colour probe | — (no Select pin) | Select |

Up and Down are the gear lever, not the throttle — the two-speed box is the
point of this phase. LOW tops out at 135 km/h and pulls twice as hard as HI,
which is the only way past 135, and a downshift at speed drops the car back to
LOW's ceiling instead of letting it brake gradually.

Every control is a level, not a tap: hold A to accelerate, hold B to brake, hold
a direction to move across the road. Releasing A lets the drag rule pull the car
down, which is the manual's own wording — "press the A Button to accelerate and
release to decelerate" — and the score is distance, so lifting off costs points.
The pad indices are the engine's; the demo asks for the held state
(`isButtonDown`), because `isButtonPressed` is the single frame a button goes
down and a pedal wired to it produces one frame of thrust and then nothing.

On the title screen Up/Down move the level cursor and A or Start begins; in the
race the same buttons are the gear lever and “next circuit”, so the pad has one
meaning per screen and no mode switch.

Each circuit is two laps. The clock is the circuit's own — 41 s for the first,
34 s for the tenth — and the traffic thickens from three rivals to six on the
same road, so the ten profiles are also ten difficulties. The first lap refills
the clock, the second clears the circuit, and when the clock runs out the car
stops where it is. Start moves on to the next circuit of the level; after the
level's fifth there is no results screen yet, so it returns to the title. The
score is one point per ten world units covered, so it stops with the clock.

## What it demonstrates (so far)

- **One framebuffer, two writers.** `DirectSurface` binds to whichever buffer
  the driver exposes — 8bpp RGB332 on the ESP32, a `uint16_t` RGB565 array on
  native — and writes spans with a clipped `memset`/fill. The HUD still goes
  through `Renderer` on the same bytes. The probe's read-back is the proof.
- **No `setPalette8`.** The engine has it, and it is the obvious tool for an
  indexed framebuffer, but it replaces the expansion of **every** byte in the
  frame — including the bytes the engine's primitives wrote. So this demo does
  not install a palette: it picks its colours on the RGB332 grid, where the
  narrowing is lossless, and both writers then agree without a LUT. The host
  suite asserts that property for every role, and reproduces the engine's
  three-shift packing to check the two paths compute the same byte.
- **A circuit is a curvature table.** 1 KB per circuit: two bytes per segment,
  one of signed curvature and one reserved for hills. There is no map,
  no tile and no coordinate — the camera's position is one scalar along the lap
  plus a lateral offset, so a lap is a sum, the table wraps with a mask instead
  of a modulo, and the traffic of F4 will be placed by the same index.
- **A projection you can test.** `road::walk` turns a row's distance into a
  road centre, a width, a kerb and a dash, and it is engine-free integer maths,
  so the suite checks the properties that matter without a display: every row
  stays in its band, the bend has the sign of the curve, and it grows with
  distance. The road does not slide: the car moves across it, and the car's
  column is a separate, separately tested function of the road's edge. The
  nearest rows leave a verge and a kerb visible either side of the car — with
  the tarmac running off both edges of the frame there is nothing to line the
  car up against. The painter writes through a two-method `Target`, so the same
  code renders into the framebuffer and into a test that asserts no row escapes
  the frame.
- **The bushes are not an asset.** The ridge on the horizon is a triangle wave
  evaluated per column, shifted by a fraction of the road's bend so the
  landscape lags the tarmac. It costs four constants and no data.
- **Two gears, checked at frame rate.** `GearBox` is 20 lines of arithmetic:
  half the pull in HI, a ceiling per gear, drag when nothing is held — that is
  the manual's “release to decelerate”, and it is what makes lifting off a
  decision — and a downshift that clamps to the lower gear's top. The scene
  feeds the rule levels, not edges: the gearbox derives the edges itself, so “a
  held button shifts once” is a line in the host suite rather than something you
  can only find by leaning on the D-pad, and a pedal held for a second is a
  second of thrust, not one frame of it. The suite runs the same throttle at 60
  and at 120 fps and requires the same speed, so the integration cannot come to
  depend on the frame rate.
- **The clock is a rule, not a loop.** `Race` owns the time left, the lap and the
  distance; the scene tells it how far the car went and nothing else. A lap,
  a timeout and a finished circuit are three integers moving, which is why the
  suite can run a whole race — including the refill on lap one and the freeze
  after the flag — in microseconds and without a road.
- **A HUD layout the compiler checks.** Every column of the band is a
  `constexpr` in [`HudLayout.h`](src/game/render/HudLayout.h), and a
  `static_assert` per column proves the labels, the tachometer, the gear, the
  speed, the clock, the score and the minimap all fit a 240-px frame without
  touching each other — and that the band stays above the horizon. The wider
  canvas gets the
  extra pixels as gap, because the right cluster is placed from the frame's
  right edge. The drawing itself is a template over a surface
  ([`HudPainter.h`](src/game/render/HudPainter.h)), which is why the suite can
  record the band's commands and assert them, and why
  `tools/preview_road.cpp` can paint the same band to a bitmap — the demo, the
  test and the preview all run one painter.
- **The car is a sprite in the engine's format.** Three 32×22 4bpp frames (a
  straight one and its mirror for the turn) packed by
  [`tools/art_car.py`](tools/art_car.py) from ASCII art that is the actual
  source: index 0 is transparent, so the road shows through the gaps between the
  tyres, and the palette is six engine `Color`s — body, wing, tyre, shadow and
  rim — which keeps the sprite on the same RGB332 grid as everything else. The
  turning frame is not a recolour: the whole silhouette moves two pixels left and
  the wing loses its outer tip, so a corner shows in the shape and not only in
  the body colour.
- **A rival is one of five cars, and the road picks.** `tools/art_rivals.py`
  draws the same car five times, from 24×16 down to 8×5, sharing one four-slot
  palette; [`assets/Rival.h`](src/game/assets/Rival.h) points three of those
  palettes — amber, blue, green — at each frame, so six rivals in three colours
  cost five pictures. `rules/RivalTiers.h` owns the sizes and the thresholds, and
  the suite checks the generated art against it: a tier cannot shrink without its
  picture. The tier is chosen from the row's own half width, so the shrink is the
  road's geometry rather than a table of distances.
- **The minimap is the circuit, not a drawing of it.**
  [`rules/Minimap.h`](src/game/rules/Minimap.h) walks the same curvature table a
  second time, a thirty-second of a turn per step, and samples the walk into
twenty-six points: the loop that comes out is the track the road draws in
perspective, folded flat. A circuit whose table did not close would show as an
outline that does not meet — the most useful thing a minimap can say about a
broken track. The loop is normalised into a square, kept to its own aspect and
laid down landscape, then the band scales it into its 30-px box; the car's dot is
one of the outline's own points, so it cannot drift off the line. It is built
once per circuit, not once per frame, and drawn with the engine's `drawLine`.
- **The driving loop is a rule, and the suite runs it.** `Drive::step` takes the
  pad, advances the gearbox, banks the distance, wraps the lap and moves the car
  across the road — one frame at a time, no window and no engine. That is the
  shape the demo learned the hard way: with the loop inside the scene, the day a
  pedal was read as an edge instead of a level every rule test stayed green while
  the car sat at 0 km/h. `test_drive` now runs a second of throttle at 60 and at
  120 fps, checks that a held pedal is a second of thrust rather than a frame of
  it, and drives the car over both kerbs and onto the grass, where the column is
  checked against the tarmac's edge.
- **Traffic is a distance, not a position.** The rivals are a fixed array of six
  and each one holds only how far in front of the camera it is, which lane, its
  own pace and a colour. Nothing on the lap: the lap's wrap never touches them,
  the projection finds a rival's row from that distance alone, and a pass
  recycles it forward, pushed clear of every other car by construction. Two cars
  in one lane keep a bumper of five segments instead of driving through each
  other. The field is laid out from a seed, so the same seed is the same race
  and the suite can assert the spacing over a minute flat out.
- **A collision is two intervals.** A hit needs a rival inside the car's length
  *and* inside its width — no pixel, no sprite, no collider graph. The crash is
  derived from the time left rather than stored beside it: three frames of blast,
  then a 1.5 s stall, then the car back on the centreline. The clock pays three
  seconds at impact, so a collision costs more than the time the car spends
  stopped, and the suite checks both halves of that bill.
- **The corner and the verge are numbers too.** The drift is the curvature
  under the car times the speed it carries, accumulated in sub-units so a slide
  of a third of a pixel a frame is not rounded away sixty times a second — and
  exactly zero at a standstill, which is the rule that is easy to lose. Past the
  kerb the grass takes speed away *after* the pedals have had their say, so
  holding the throttle on the grass is a losing trade rather than a shortcut.
- **The pad is read once, and the seam is guarded.** `controls::readPad` maps six
  button indices to the levels the rules take, so the demo has exactly one line
  that decides *how* a button is read. That line cannot be tested — the engine's
  `isButtonDown` and `isButtonPressed` have the same signature, so no type can
  tell them apart — so `test_drive` reads the scene's source and fails if a
  driving control is queried with the edge call, or if the pad is read anywhere
  but once. A one-frame pedal is now a red suite, not a car at 0 km/h.
- **Three levels that are a table, not a mode switch.** `rules/Levels.h` is
  fifteen bytes: three ranges of five circuits, stored 0-based, two apart. The
  title prints them, the race starts from one, and the overlap (3–5 and 6–7
  belong to two levels each) falls out of the numbers instead of being written
  twice. The host suite checks the ranges against the generated circuit count, so
  a circuit that no level runs is a red test rather than a screen nobody reaches.
- **The title screen is a painter too, and it is the ROM's screen.**
  `render/TitlePainter.h` is a template over the same surface the HUD uses —
  `rect`, `text` — so the suite records its commands and asserts the rows, the
  cursor and that nothing leaves a 240-px frame. The layout is transcribed from
  the original's nametable (banner rows 3–6, `F-1` inside the banner's notch,
  `RACE` at rows 9–13, three `SKILL LEVEL` rows, `TOP-`, the licence line), and
  the two logotypes are traced from the background tiles the ROM composes them
  from (`$2E`, `$2D`, `$FA-$FF`, `$A9`, `$BA`). The chequered bands are white
  squares on the black the screen is already painted with; the preview draws the
  whole screen with `--title`.
- **A design that fits the compiler.** An off-grid colour fails
  `static_assert` in [`Palette.h`](src/game/rules/Palette.h); an environment
  that drops the 4bpp sprites fails to link them.

## Project layout

```text
src/
├── main.cpp                  platform selector
├── platforms/                backend wiring per target
├── generated/
│   ├── circuits.h            curvature tables, emitted by tools/
│   ├── car.h                 the car's 4bpp frames, emitted by tools/
│   └── rivals.h              the rivals' five sizes, emitted by tools/
├── game/
│   ├── assets/               Car.h and Rival.h: sprite descriptors and palettes
│   ├── rules/                engine-free: everything the host suite can reach
│   │   ├── Palette.h         the roles, all on the RGB332 grid
│   │   ├── Circuit.h         segments, lap length, mask wrap
│   │   ├── RoadMath.h        per-row projection, the curvature walk, the car's column
│   │   ├── RoadView.h        sky, ridges, tarmac, kerbs, dashes
│   │   ├── RoadTraffic.h     where each rival stands, and how small it is there
│   │   ├── Gears.h           LOW and HI: pull, ceilings, drag, edge-triggered shifts
│   │   ├── Race.h            clock, laps and score
│   │   ├── Traffic.h         the rivals: distance, lane, pace, recycling, hits
│   │   ├── Crash.h           blast, stall and the moment the driver is back
│   │   ├── Drive.h           the loop: pad levels → gearbox → lap → traffic
│   │   ├── Levels.h          the three overlapping skill levels
│   │   ├── Minimap.h         the loop, walked out of the curvature table
│   │   ├── RivalTiers.h      the five sizes of rival and where each takes over
│   │   └── Controls.h        button indices and the one pad read
│   ├── render/
│   │   ├── DirectSurface.h   the raw-pixel sink the road writes into
│   │   ├── RoadRenderer.*    the road's path to the framebuffer
│   │   ├── HudLayout.h       the band's geometry, proved by static_assert
│   │   ├── HudPainter.h      the band's drawing, surface-agnostic
│   │   ├── Hud.*             the engine adapter: Renderer → the band
│   │   ├── TitlePainter.h    the title screen, same two-method surface
│   │   └── InkColor.h        the one place an ink becomes an engine Color
│   └── scenes/               TitleScene picks a level; RaceScene reads the pad and draws
tools/
├── generate_circuits.py      emits generated/circuits.h; refuses a lap that does not close
├── art_car.py                emits generated/car.h from the ASCII frames it holds
├── art_rivals.py             emits generated/rivals.h: five sizes of rival car
└── preview_road.cpp          renders one frame to a BMP with the demo's own code
test/
├── test_palette/             RGB332 exactness and packing
├── test_road/                closure, projection, bend, frame coverage, car column
├── test_race/                gears, clock, laps, levels, band and title geometry
├── test_traffic/             field spacing, recycling, hits, the crash, the penalty
└── test_drive/               the driving loop, the pad seam and its guard
```

## Build

From this folder:

```bash
pio run -e native
pio run -e esp32dev_ST7789
pio run -e esp32dev_ILI9341
pio test -e host_test
```

The `native` environment links SDL2; the ESP32 ones do not, and the host suite
links neither.

## Preview without a board

`tools/preview_road.cpp` paints a frame with the same `Projection`, the same
curvature table and the same `road::paint` the demo runs — only the sink
changes — and writes a BMP:

```bash
c++ -std=c++17 -O2 -I src tools/preview_road.cpp -o /tmp/preview_road
/tmp/preview_road --circuit 0 --z 200 -o /tmp/road.bmp
```

`--z` is the position on the lap in segments and `--size WxH` the canvas.
`--x` is the car's lateral position (-256..256) and `--frame centre|left|right`
picks the steering frame, so the preview shows the same car the demo would blit
in that state. It prints the far bend — the number that says whether the
projection is doing anything at all — and where the car landed relative to the
road's edge.

The HUD band is painted by `hud::paint`, the same function the scene calls, so
the tool shows the band's real geometry at the real columns. Give it a state to
look at:

```bash
/tmp/preview_road --kmh 137 --gear hi --time 33 --score 420 -o /tmp/hud.bmp
/tmp/preview_road --state timeout --time 0 --score 900 -o /tmp/out.bmp
```

`--kmh`, `--gear low|hi`, `--time`, `--score` and `--state
running|timeout|finish` set the readouts, and `--no-hud` leaves the band out.
The band carries the circuit's minimap, built from the same table, so `--z`
moves the dot along the loop as well as the camera up the road.

The traffic is placed by `road::planRivals` and blitted from the same five
frames the panel uploads, with the same three palettes, so a rival that reads
wrong at 24 pixels reads wrong here first:

```bash
/tmp/preview_road --rivals 6 --seed 99 -o /tmp/traffic.bmp
/tmp/preview_road --no-rivals -o /tmp/empty.bmp
```

`--rivals N` overrides the circuit's own count (three to six, by circuit) and
`--seed N` lays the field out from another seed; the summary line prints every
rival's distance and lane. `--circuit N` reaches all ten profiles now, and the
last three are only in level 3.

The title screen is drawn by `title::paint`, the function the scene calls:

```bash
/tmp/preview_road --title --level 2 -o /tmp/title.bmp
/tmp/preview_road --title --level 0 --size 320x240 -o /tmp/title-wide.bmp
```

`--level N` (0..2) picks which line the cursor is on; the summary prints the
circuits that level runs.
The glyphs are a 5x7 face owned by the tool — pulling the engine's font in would
drag SDL and the Arduino shim behind it — so the letterforms are the tool's,
while the cells, the advances and every position are the demo's.

## Profiling (native)

The native build times its own road draw with `std::chrono` and prints, every
120 frames, the draw cost, the frame period and the share of the frame the road
takes:

```text
f1 profile: road draw 0.04 ms, frame 8.34 ms (119.9 fps), road is 0.5% of the frame
```

That sample is a 320x240 SDL2 window on a 120 Hz panel: the frame is pinned by
vsync, and the road plus six rivals cost 0.04 ms of it, so drawing is nowhere
near the budget. On the panel the constraint is the bus time, not this loop -- which is
F7's measurement, not F2's.

The profiler is compiled only into `native`: the engine's
`PIXELROOT32_PROFILE_*` macros are no-ops in 1.16.0 unless physics is built.

## Upload (ESP32)

```bash
pio run -e esp32dev_ST7789 --target upload
pio device monitor                   # 115200 baud
```

## License

Source code: [MIT](../../LICENSE).

| Asset | Source | License |
|-------|--------|---------|
| Palette, `DirectSurface` and the projection | This repository | MIT — original code, no third-party data |
| Circuit curvature tables (`src/generated/circuits.h`) | `tools/generate_circuits.py` | CC0 1.0 — layouts generated here, nothing taken from the original |
| The player's car (`src/generated/car.h`) | `tools/art_car.py`, whose ASCII frames are the source | CC0 1.0 — drawn here, nothing traced or transcribed |
| Rival cars | `RoadTraffic.h` — four rectangles per car, no asset | MIT — original code, nothing traced or transcribed |
| Roadside props | Not present yet (F6) | Will be CC0 1.0, generated by `tools/` scripts committed here |

No image, sprite sheet, note or circuit from the original game is included or
derived from. The palette is an original set of flat colours chosen for a
240×240 panel, not a transcription of the Famicom's.
