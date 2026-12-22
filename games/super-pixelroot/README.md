# super-pixelroot

Playable recreation of **Super Mario Bros. World 1-1** for the PixelRoot32 Game
Engine 1.17.0, built as an end-to-end exercise of the four PixelRoot32 ToolSuite
modules (Tilemap Editor, Sprite Compiler, Music Editor, SFX Editor).

- 256×240 NES canvas (16×15 tiles of 16 px), 2x window in the native simulator.
- One 211×30 scene tilemap placed as in the reference sheet: overworld on
  rows 0..14 (cols 0..210) and the 16×15 underground bonus room below it at
  cols 48..63 rows 15..29, declared as Room 1 of the Tilemap Editor Room
  layer, 1:1 with the reference map.
- Engine physics (`PIXELROOT32_ENABLE_PHYSICS=1`): SMB movement and collision run
  through `KinematicActor::moveAndSlide` against merged static tile bodies.
- Art style: flat geometric PixelRoot palette (see below) with cell sizes and
  general proportions taken from the NES reference sheets.

## Controls (native SDL2)

| Key | NES button | Action |
|---|---|---|
| Arrows | D-pad | Move; Down = crouch (big) / enter pipe |
| Z | A | Jump (hold for higher jump) |
| X | B | Run; throw fireball (fire form) |
| Enter | Start | Restart after `COURSE CLEAR!` / `GAME OVER` |
| Right Shift | Select | Unused |

The native bindings live in `src/platforms/native.h`; button slots are defined in
`src/GameConstants.h`.

## Build, run, test

Requirements: PlatformIO Core, the `native` platform (SDL2; on Windows the
MSYS2/MinGW include/lib paths in `platformio.ini`), and the engine dependency
`gperez88/PixelRoot32-Game-Engine@^1.17.0` (fetched by PlatformIO).

```powershell
cd games/super-pixelroot

# Native simulator (SDL2 window, 256x240 logical, opens 2x)
pio run -e native
.pio\build\native\program.exe

# Host unit tests (engine-free rules layer, no display, Unity)
pio test -e host_test
```

`host_test` runs three suites (29 cases): `test_rules_physics` (SMB constants and
motion), `test_rules_world` (blocks, power-ups, enemies, shells, fireballs, bonus
room, flagpole, scoring, lives) and `test_smoke` (fixed-step and level data).

## Gameplay

World 1-1 with the original layout: grounds, pipes, staircases, pits, question
blocks (coins, mushroom/fire flower, hidden 1-Up block), brick blocks (small
bumps, big/shell breaks, 10-coin brick), question/brick contents, power-ups
(mushroom, fire flower, 1-Up), Goombas and one green Koopa Troopa (stomp to
shell, kick, shell slides and kills enemies / breaks bricks), fireballs, pipes,
the underground bonus room with 19 coins and its return pipe, flagpole slide,
walk-to-castle course clear with time bonus, 100-coin extra life, death and
lives, `COURSE CLEAR!` / `GAME OVER` overlays, HUD (`MARIO`, score, coins,
`WORLD 1-1`, `TIME`, lives) and the NES-style sound profile (`Nes`).

Places: `src/rules/` is an engine-free simulation (SMB physics constants, world
state, scoring, progression) covered by the host tests; `src/scenes/` adapts it
to the engine (physics actors, renderer, HUD, music/SFX playback).

## ToolSuite asset workflow

All assets are authored as ToolSuite projects under `assets_src/` and exported
into `src/generated/` **from the PixelRoot32 ToolSuite desktop app**
(`feature/visual-redesign` branch): every file under `src/generated/` is a
ToolSuite export, never a script output.

| Module | Project files | Exported output |
|---|---|---|
| Tilemap Editor | `assets_src/tilemap/world_1_1/world_1_1.pr32scene.bin` (+ `*.spec.json`, `tileset.png`; one 211×30 scene with Rooms) | `src/generated/tilemaps/superpixelroot_level_1_1.{h,cpp}` |
| Sprite Compiler | `assets_src/sprites/{mario_small,mario_big,enemies,items,tiles_extra}/*.pr32sprite` (+ sheet PNG) | `src/generated/sprites/*_sprites.h` |
| Music Editor | `assets_src/music/*.pr32music` (overworld, underground, clear, death, gameover; `Nes` profile) | `src/generated/audio/smb_*.h` (+ sidecars) |
| SFX Editor | `assets_src/sfx/smb_sfx.pr32sfx` (16 effects) | `src/generated/audio/smb_sfx.h` (+ sidecar) |

Export settings used in the app:

- **Tilemap Editor** (open the `.pr32scene.bin`, File → Export As):
  C++ Namespace `superpixelroot`, Store data in Flash on, Install palette in
  `init()` = `Background`, output folder `src/generated/tilemaps`. The scene
  is `level_1_1`, so the files and namespace come out as
  `superpixelroot_level_1_1` / `superpixelroot::level_1_1`. The 211×30 scene
  holds Room 0 `(0,0,211,15)` (overworld) and Room 1 `(48,15,16,15)` (bonus
  room below it, as painted in the reference sheet) and exports
  `SUPERPIXELROOT_LEVEL_1_1_ROOMS` / `_ROOM_LAYER` under
  `PIXELROOT32_ENABLE_GAMEPLAY_ROOM` (enabled in `platformio.ini`). The batch
  export also writes an unused `superpixelroot_tilemap_palette.h`
  (single-palette scenes embed their own palette); do not commit it.
- **Sprite Compiler** (open the `.pr32sprite`, Export): the output path is
  stored in the project (`../../../src/generated/sprites/<sheet>_sprites.h`,
  resolved from the project folder).
- **Music Editor / SFX Editor** (open the project, Export): save to
  `src/generated/audio/<name>.h`; the exporter writes the `.pr32music` /
  `.pr32sfx` sidecar next to it.

`src/assets/SpriteBank.h` joins the compiled 4bpp arrays into `Sprite4bpp`
descriptors and frame enums. Files that ToolSuite does not produce are
hand-maintained headers in `src/assets/`: `SpritePalette.h` (sorted-RGB sprite
slot palette), `Font8x8.h` (HUD font) and `level_data.h` (rules-layer view of
the tilemap: question blocks, bricks, pipes, coin cells, enemy spawns,
flagpole, castle, solid grids).

The authoring scripts and owner references live in the local, git-ignored
`_ref/` folder. `_ref/tools/build_assets.py` only authors the inputs
(`assets_src/` project files + the three `src/assets/` headers) through Python
generators (`gen_tilemap.py`, `hero_art.py`, `enemy_item_art.py`,
`gen_sprites.py`, `gen_font.py`, `gen_music.py`, `gen_sfx.py`,
`gen_level_data.py`) and `pr32-assetgen tilemap-save` (spec → `.pr32scene.bin`);
it does not write `src/generated/`. A clean clone reproduces the game from the
committed project files and generated sources; re-export from the ToolSuite app
after editing a project.

**Tilemap exporter notes.**

- The ToolSuite exporter's conversion palette prepends `#000000` (transparent
  sentinel) to the sorted colour list, which already starts with `#000000` when
  the art uses ink black. `ImageProcessor::toMultibpp` used `colorMap.size()`
  as the index, so the duplicate did not grow the map and every later colour
  landed one slot early (hills grey, clouds green, black glyphs green dark).
  Fixed in ToolSuite `native_export/image_processor.cpp` (the index is the
  palette position, `paletteRgb` is sized by the palette) with the regression
  test `test_tomb_sentinel_black_duplicate_keeps_indices` in
  `tests/test_image_processor.cpp`. The committed tilemaps are exported by that
  fixed build; no post-processing of the exported files is needed.
- ToolSuite's `ExportOrchestrator::collectBehaviorLayerData` forces `TILE_SOLID`
  on every cell (`tileIndex >= 0`, including blank tile 0) of a layer marked
  `collisionLayer`. The scene specs therefore set `"collisionLayer": false` and
  declare solidity per tile through `solidTiles`; the exported behavior layers
  carry 574 (overworld) and 86 (bonus room) solid cells, matching the rules-layer
  grids. Marking the layer as a collision layer makes the whole map solid.

**Engine physics note.** `Rect::intersects()` in engine 1.17.0 is inclusive, so
a `KinematicActor` whose bottom edge sits exactly on the floor top counts as
colliding with the floor at every probe along a horizontal move, and
`moveAndSlide()` refuses to slide. The scene keeps a 0.05 px gap while grounded
so horizontal movement works; this is a workaround in
`SuperPixelrootScene::runOneTick`, not a rules change.

## Art style

Flat solid fills, crisp 90° stair-steps on a 2/4 px grid, no outlines, no
gradients, no dithering; 1–3 colours per object. Palette (15 colours, index 0 is
transparent): ink black `#000000`, white `#FFFFFF`, cloud gray `#4D4C4C`,
charcoal `#3A3634`, green `#4ECA64`, green shade `#3FA753`, green dark `#2C6335`,
maroon `#8C2543`, crimson `#BE2856`, red `#CD2F50`, yellow `#FBCD1E`, skin
`#F6D7AA`, brown `#8A6947`, orange `#E76F48`, gray mid `#868686`. Fire form
swaps red and white (sprite palette slot 1). The ground grass strip uses green
shade `#3FA753` so it reads apart from the bright-green hills and bushes; the
Koopa Troopa and spinning shell use a green dark `#2C6335` dome with green
shade `#3FA753` scutes for the same reason. The overworld sky is a solid
`#3568D8` fill drawn by the scene behind the tilemap (`drawFilledRectangleW`,
outside the 15-colour palette), with white clouds and ink-black castle
openings; the bonus room keeps its black background.

Sizes and proportions follow the NES reference sheets:

| Asset | Size |
|---|---|
| Small hero | 16×16 (idle 2, walk 4, run 4, skid, jump 4, dead, climb 2) |
| Big hero | 16×32 with a 13-row head (same frame set + crouch, 16 px tall) |
| Goomba | 16×16 walk 4 + 16×8 flat |
| Koopa Troopa | 16×24 art (bottom-aligned in its 16×32 sheet cell), walk 4 |
| Shell | 16×16, spin 4 |
| Mushroom / 1-Up / fire flower | 16×16 (flower 2-frame colour flash) |
| Fireball | 8×8, 4-frame orange/yellow/white flash |
| Coin | 8×8 flat yellow square shrinking to a bar (4-frame spin); bonus-room coin tiles use the same square |
| Brick debris / used block | 8×8 / 16×16 |
| Level tiles | 16×16, screen 16×15 tiles |

Sprites are 4bpp and use the toolchain's sorted-RGB palette slot order
(`src/assets/SpritePalette.h`); tilemap background colours use the single
exported 4bpp tilemap palette (10 colours + transparency, the union of the
overworld and bonus room art) installed once by `level_1_1::init()`.

## Verification and known limitations

Verified:

- `pio run -e native` builds; the native window runs and screen captures show
  the HUD, tilemap, hero and sprites rendering with the expected palette.
- `pio test -e host_test`: 29/29 cases pass.
- Scripted keyboard playthrough in the native window (captured frames in the
  local, not committed `_ref/tools/`): walk/run/jump cycles with the new sizes,
  camera scrolling, block bump from below (question block becomes used block,
  mushroom emerges and walks), power-up pickup (1000 popup, grow to big hero),
  Goomba spawn/walk/stomp/damage, HUD score/time updates.
- Bonus room: it is Room 1 `(48,15,16,15)` of the single 211×30 `level_1_1`
  scene tilemap, painted below the overworld where the reference sheet puts
  it (the scene draws the same tilemap shifted by the Room origin and builds
  its tile bodies from the Room rect). Starting the scene in the bonus room
  (temporary debug start, reverted before the final build) renders it from
  the shared tilemap with the shared 4bpp palette: maroon/crimson bricks,
  yellow coin squares, green two-tone pipes, gray/charcoal floor; the hero
  walks on its floor bodies, collects the 19 coins, enters the exit pipe and
  returns to the overworld at the return pipe (captured at the flagpole/castle
  section, score 4350, coins 19).
- All `src/generated/` files were re-exported from the ToolSuite desktop app
  (`feature/visual-redesign`): the single 211×30 tilemap (with `ROOMS` /
  `ROOM_LAYER`), the five sprite sheets, the five music headers and the SFX
  bank. The sprite/audio outputs match the previously committed data; the
  tilemap export now carries the Room layer and the 10-colour palette.
- Asset regenerations and preview sheets were checked out of band (stored under
  the local `_ref/tools/`, not committed).

Known limitations / not verified:

- Audio (music loops and the 16-effect SFX bank with the `Nes` profile) has not
  been auditioned by ear.
- Not exercised end-to-end in the automated run: fire flower/fireballs, the
  overworld warp pipe into the bonus room (the rules tests cover the warp;
  the bonus-room bodies/draw and the exit pipe back to the overworld were
  verified from a direct bonus start), flagpole and course clear (the rules
  test covers the slide to the ground and the walk to the castle door), game
  over/restart; a full human playthrough is still recommended.
- Only the native simulator environment is configured in `platformio.ini`; the
  ESP32 target was not built or run (`src/platforms/esp32_*.h` are not present).
- The Tilemap Editor `collisionLayer` workaround lives in the scene specs /
  project files, not in ToolSuite itself; the floor-gap workaround lives in the
  scene. (The exporter's duplicate-black palette bug is fixed in the ToolSuite
  branch with a regression test.)
- The bonus-room coins and coin item use the owner-preferred flat 8×8 square
  design rather than the NES 8×14 oval.
