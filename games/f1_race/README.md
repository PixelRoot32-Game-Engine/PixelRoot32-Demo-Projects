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
asphalt in perspective, and will place the traffic, decide the collisions and
plot the minimap: circuits of two bytes per segment, no tilemap, no texture, no
asset file.

**This repository state is phase F3.** The car is on the road: two gears to
work, a clock per lap and a score that is simply how far the clock let you get,
under a HUD whose geometry is proved at compile time. The road itself is F2's —
three circuits, a projection built one screen row at a time, tarmac written as
raw spans — and the car is a 4bpp sprite drawn through the engine's renderer, so
the frame still has exactly two writers and they still agree.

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
| `PIXELROOT32_ENABLE_4BPP_SPRITES` | on | The player's car and the rivals are 16-colour sprites. Without it the sprite descriptors compile to nothing. |
| `PIXELROOT32_ENABLE_AUDIO` | `0` | No sound in this phase. F6 turns it on with its own measured cost; the platform wiring for I2S and SDL2 audio is already there behind the flag. |
| `PIXELROOT32_ENABLE_PARTICLES` | `0` | No effects yet. |
| `PIXELROOT32_ENABLE_UI_SYSTEM` | `0` | The HUD is `Renderer` text and rectangles; a layout tree would be dead weight. |
| `PIXELROOT32_ENABLE_PHYSICS` | `0` | Collision will be two integers compared in `src/game/rules/` — a `z` window and a lateral overlap — not a collider graph. |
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

Each circuit is two laps. The clock gives 41 s per lap: the first lap refills
it, the second clears the circuit, and when it runs out the car stops where it
is. The score is one point per ten world units covered, so it stops with the
clock.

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
  speed, the clock and the score all fit a 240-px frame without touching each
  other — and that the band stays above the horizon. The wider canvas gets the
  extra pixels as gap, because the right cluster is placed from the frame's
  right edge. The drawing itself is a template over a surface
  ([`HudPainter.h`](src/game/render/HudPainter.h)), which is why the suite can
  record the band's commands and assert them, and why
  `tools/preview_road.cpp` can paint the same band to a bitmap — the demo, the
  test and the preview all run one painter.
- **The car is a sprite in the engine's format.** Three 24×16 4bpp frames (a
  straight one and its mirror for the turn) packed by
  [`tools/art_car.py`](tools/art_car.py) from ASCII art that is the actual
  source: index 0 is transparent, so the road shows through the gap under the
  wing, and the palette is five engine `Color`s, which keeps the sprite on the
  same RGB332 grid as everything else.
- **The driving loop is a rule, and the suite runs it.** `Drive::step` takes the
  pad, advances the gearbox, banks the distance, wraps the lap and moves the car
  across the road — one frame at a time, no window and no engine. That is the
  shape the demo learned the hard way: with the loop inside the scene, the day a
  pedal was read as an edge instead of a level every rule test stayed green while
  the car sat at 0 km/h. `test_drive` now runs a second of throttle at 60 and at
  120 fps, checks that a held pedal is a second of thrust rather than a frame of
  it, and drives the car into both kerbs to prove its column stays on the
  tarmac.
- **The pad is read once, and the seam is guarded.** `controls::readPad` maps six
  button indices to the levels the rules take, so the demo has exactly one line
  that decides *how* a button is read. That line cannot be tested — the engine's
  `isButtonDown` and `isButtonPressed` have the same signature, so no type can
  tell them apart — so `test_drive` reads the scene's source and fails if a
  driving control is queried with the edge call, or if the pad is read anywhere
  but once. A one-frame pedal is now a red suite, not a car at 0 km/h.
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
│   └── car.h                 the car's 4bpp frames, emitted by tools/
├── game/
│   ├── assets/               Car.h: the sprite descriptors and their palette
│   ├── rules/                engine-free: everything the host suite can reach
│   │   ├── Palette.h         the roles, all on the RGB332 grid
│   │   ├── Circuit.h         segments, lap length, mask wrap
│   │   ├── RoadMath.h        per-row projection, the curvature walk, the car's column
│   │   ├── RoadView.h        sky, ridges, tarmac, kerbs, dashes
│   │   ├── Gears.h           LOW and HI: pull, ceilings, drag, edge-triggered shifts
│   │   ├── Race.h            clock, laps and score
│   │   ├── Drive.h           the loop: pad levels → gearbox → lap → car column
│   │   └── Controls.h        button indices and the one pad read
│   ├── render/
│   │   ├── DirectSurface.h   the raw-pixel sink the road writes into
│   │   ├── RoadRenderer.*    the road's path to the framebuffer
│   │   ├── HudLayout.h       the band's geometry, proved by static_assert
│   │   ├── HudPainter.h      the band's drawing, surface-agnostic
│   │   └── Hud.*             the engine adapter: Renderer → the band
│   └── scenes/               RaceScene — reads the pad and draws; the rules are in rules/
tools/
├── generate_circuits.py      emits generated/circuits.h; refuses a lap that does not close
├── art_car.py                emits generated/car.h from the ASCII frames it holds
└── preview_road.cpp          renders one frame to a BMP with the demo's own code
test/
├── test_palette/             RGB332 exactness and packing
├── test_road/                closure, projection, bend, frame coverage, car column
├── test_race/                gearbox, clock and laps, band geometry and commands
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
The glyphs are a 5x7 face owned by the tool — pulling the engine's font in would
drag SDL and the Arduino shim behind it — so the letterforms are the tool's,
while the cells, the advances and every position are the demo's.

## Profiling (native)

The native build times its own road draw with `std::chrono` and prints, every
120 frames, the draw cost, the frame period and the share of the frame the road
takes:

```text
f1 profile: road draw 0.03 ms, frame 8.33 ms (120.0 fps), road is 0.3% of the frame
```

That sample is a 320x240 SDL2 window on a 120 Hz panel: the frame is pinned by
vsync, and the road costs 0.02-0.03 ms of it, so drawing is nowhere near the
budget. On the panel the constraint is the bus time, not this loop -- which is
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
| Rival cars, roadside props | Not present yet (F4) | Will be CC0 1.0, generated by `tools/` scripts committed here |

No image, sprite sheet, note or circuit from the original game is included or
derived from. The palette is an original set of flat colours chosen for a
240×240 panel, not a transcription of the Famicom's.
