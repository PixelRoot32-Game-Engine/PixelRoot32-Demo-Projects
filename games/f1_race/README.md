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
table of curvatures rather than a map.** The same segment vector will draw the
asphalt in perspective, place the traffic, decide the collisions and plot the
minimap: ten circuits of two bytes per segment, no tilemap, no texture, no
asset file.

**This repository state is phase F1.** The road renderer is not here yet. What
is here is the skeleton — three build environments plus a host suite — and a
**colour probe** that proves the contract the road will depend on: raw spans
written straight into the driver's framebuffer and the engine's own primitives
land in the same buffer, in the same colour space, on both backends. The probe
draws each palette role twice and reads the raw ones back; the on-screen
`PASS n/n` is the result of that read-back, not a decoration.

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
| Steer | Left / Right arrows | D-pad left / right |
| Shift LOW / HI | Up / Down arrows | D-pad up / down |
| Accelerate | Space (A) | A |
| Brake | S (B) | B |
| Swap the probe's swatch order (F1 only) | Space (A) | A |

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
- **A design that fits the compiler.** An off-grid colour fails
  `static_assert` in [`Palette.h`](src/game/rules/Palette.h); an environment
  that drops the 4bpp sprites fails to link them.

## Project layout

```text
src/
├── main.cpp                  platform selector
├── platforms/                backend wiring per target
├── game/
│   ├── rules/                engine-free: the palette and its contract
│   ├── render/               DirectSurface, the only writer of raw pixels
│   └── scenes/               RaceScene — the colour probe
test/
└── test_palette/             host suite: RGB332 exactness and packing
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

## Upload (ESP32)

```bash
pio run -e esp32dev_ST7789 --target upload
pio device monitor                   # 115200 baud
```

## License

Source code: [MIT](../../LICENSE).

| Asset | Source | License |
|-------|--------|---------|
| Palette and `DirectSurface` | This repository | MIT — original code, no third-party data |
| Cars, roadside props, circuits | Not present yet (F4/F5) | Will be CC0 1.0, generated by `tools/` scripts committed here |

No image, sprite sheet, note or circuit from the original game is included or
derived from. The palette is an original set of flat colours chosen for a
240×240 panel, not a transcription of the Famicom's.
