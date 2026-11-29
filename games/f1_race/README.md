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

**This repository state is phase F2.** The road is here: three circuits, a
projection built one screen row at a time, and tarmac written as raw spans,
driven by the keyboard with no car on it yet. What the screen shows is the
whole idea of the demo before any of its decoration — a curvature table turned
into asphalt, kerbs and dashes by integer maths, where the bend of the road
comes out of the same bytes that will later place the traffic.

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
| Steer the camera across the road | Left / Right arrows | D-pad left / right |
| Throttle | Space (A) or Up | A or D-pad up |
| Brake | S (B) or Down | B or D-pad down |
| Next circuit | Escape (Start) | Start |
| Colour probe | — (no Select pin) | Select |

Gears, laps and the timer are phase F3; this phase is the road itself. The
"speed" on screen is only a readout of how fast the camera runs along the lap.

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
  stays in its band, the bend has the sign of the curve, it grows with distance,
  the road at the camera stays centred, and a lateral offset moves the road by
  exactly the half width at the edge. The painter writes through a two-method
  `Target`, so the same code renders into the framebuffer and into a test that
  asserts no row escapes the frame.
- **The bushes are not an asset.** The ridge on the horizon is a triangle wave
  evaluated per column, shifted by a fraction of the road's bend so the
  landscape lags the tarmac. It costs four constants and no data.
- **A design that fits the compiler.** An off-grid colour fails
  `static_assert` in [`Palette.h`](src/game/rules/Palette.h); an environment
  that drops the 4bpp sprites fails to link them.

## Project layout

```text
src/
├── main.cpp                  platform selector
├── platforms/                backend wiring per target
├── generated/circuits.h      curvature tables, emitted by tools/
├── game/
│   ├── rules/                engine-free: everything the host suite can reach
│   │   ├── Palette.h         the roles, all on the RGB332 grid
│   │   ├── Circuit.h         segments, lap length, mask wrap
│   │   ├── RoadMath.h        per-row projection and the curvature walk
│   │   └── RoadView.h        sky, ridges, tarmac, kerbs, dashes
│   ├── render/               DirectSurface and RoadRenderer: the raw-pixel path
│   └── scenes/               RaceScene — the road, and the probe on Select
tools/
├── generate_circuits.py      emits generated/circuits.h; refuses a lap that does not close
└── preview_road.cpp          renders one frame to a BMP with the demo's own code
test/
├── test_palette/             RGB332 exactness and packing
└── test_road/                closure, projection, bend, player offset, frame coverage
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

`--z` is the position on the lap in segments, `--x` the lateral offset
(-256..256) and `--size WxH` the canvas. It prints the far bend, which is the
number that says whether the projection is doing anything at all.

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
| Cars, roadside props | Not present yet (F4) | Will be CC0 1.0, generated by `tools/` scripts committed here |

No image, sprite sheet, note or circuit from the original game is included or
derived from. The palette is an original set of flat colours chosen for a
240×240 panel, not a transcription of the Famicom's.
