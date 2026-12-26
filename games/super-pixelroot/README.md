# super-pixelroot

Playable recreation of **Super Mario Bros. Worlds 1-1, 1-2, 1-3, 1-4, 2-1, 2-2, 2-3, 2-4, 3-1, 3-2, 3-3, 3-4, 4-1, 4-2, 4-3, 4-4, 5-1, 5-2, 5-3, 5-4, 6-1, 6-2, 6-3, 6-4, 7-1, 7-2, 7-3, 7-4, 8-1, 8-2, 8-3 and 8-4** for the PixelRoot32
Game Engine 1.18.0, built as an end-to-end exercise of the four PixelRoot32 ToolSuite
modules (Tilemap Editor, Sprite Compiler, Music Editor, SFX Editor).

- 240×240 canvas (15×15 tiles of 16 px), pixel-perfect on the ST7789 panel
  and in the native simulator (2x window, 480×480). The ILI9341 target centers
  the same 240×240 canvas on its 320×240 rotated panel (1:1, 40 px side bars).
- One ToolSuite tilemap project (`assets_src/tilemap/superpixelroot/`) with one
  scene per level and one shared tileset: `level_1_1` is a 211×30 scene placed
  as in the reference sheet (overworld rows 0..14, bonus room at cols 48..63
  rows 15..29, declared as Room 1), `level_1_2` is a 192×45 scene holding four
  Rooms (start overworld, underground, coin room, end overworld);
  `level_1_3` is a 164x15 one-room athletic sky scene (MarioWiki NES map +
  SMB1 `L_GroundArea7`/`E_GroundArea7`: 17 green-topped islands, 4 lifts,
  hard-block pyramid, one power-up `?` block, flagpole and start/end castles);
  `level_2_1` is a 213x30 scene holding three Rooms (main 213x15 overworld,
  80x15 scrolling Athletic Coin Heaven, 16x15 underground bonus) from SMB1
  `L_GroundArea9`/`L_GroundArea12`/`L_UndergroundArea3` page 0, appending the
  2-1 flat tree/fence/cloud-block tiles after 1-4;
  `level_2_2` is a 192x30 scene holding three Rooms (16x15 pipe intro,
  192x15 underwater water area from SMB1 `L_WaterArea2`, 32x15 ending room
  from area `$25` page 11) from SMB1 `L_GroundArea10`/`L_WaterArea2`/`$25`,
  appending three flat water/coral tiles after 2-1 and reusing the shared
  horizontal pipe mouth art;
  `level_2_3` is a 237x15 one-room athletic sky scene from SMB1
  `L_GroundArea8`/`E_GroundArea8` (clouds, start/end ground, three tree
  ledges, thirteen bridges, hard-block pillars/stairs, one power-up `?`
  block, 35 coins, flagpole and castles), appending two flat bridge rail/deck
  tiles after 2-2;
  `level_2_4` is a 160x15 one-room castle scene from SMB1
  `L_CastleArea3`/`E_CastleArea3` (the shared 2-4/5-4 castle: gray bricks, one
  power-up `?` block at (23,3), 6 open coins, two rope lifts on white ropes,
  4 lava pools, 6 fire bars, 2 Podoboos, the bridge/axe/Bowser and the
  retainer); castle levels 1-4, 2-4 and 3-4 use the flat gray `castle_brick`
  tile (index 71, appended after 1-3) and 2-4 appended one flat white rope
  tile after 2-3 (index 83);
  `level_3_1` is a 210x30 three-room scene from SMB1
  `L_GroundArea5`/`E_GroundArea5` (main 210x15 overworld), `L_GroundArea21`
  Coin Heaven (96x15 black-backdrop sub-room, page 6) and our shared
  `L_UndergroundArea3` page 4 bonus room (16x15), reusing the 2-1
  trees/fences, cloud floor/cloud blocks, bridges, water crest, pipe and
  flagpole art;
  `level_3_2` is a 219x15 one-room night overworld ground scene from SMB1
  `L_GroundArea22`/`E_GroundArea22` (black backdrop, trees/fences, three
  pits, two short castles);
  `level_3_3` is a 163x15 one-room night athletic scene from SMB1
  `L_GroundArea1`/`E_GroundArea1` (tree ledges, 6 horizontal lifts, 1 flimsy
  lift, 2 balance pairs with pulleys, start/end ground) and appends the last
  two flat tiles to the shared tileset: `pulley_bar` (index 84, non-solid
  wheel-bar line) and `pulley_wheel` (index 85, non-solid wheel dot);
  `level_3_4` is a 160x15 one-room castle scene from SMB1
  `L_CastleArea4`/`E_CastleArea4` (gray bricks, three `?` blocks, 3 coins,
  4 opening pits, 6 lava pools, 9 short slow fire bars, 6 Podoboos, lift,
  bridge/axe/Bzzy-Bowser and retainer) and appends no tiles;
  `level_4_1` is a 240x30 two-room scene from SMB1
  `L_GroundArea3`/`E_GroundArea3` (main 240x15 overworld with castle-wall
  columns 0..6, six holes, pillars, staircase, ten-coin brick, flagpole) and
  `L_UndergroundArea3` page 6 (16x15 underground bonus), reusing the shared
  art and appending no tiles;
  `level_4_2` is a 224x30 five-room scene from SMB1 `L_GroundArea10` intro
  (16x15), `L_UndergroundArea2`/`E_UndergroundArea2` main (224x15
  underground: 10 pipes, 7 large lifts, exit pipe elbow, 60 blocks), the
  `L_GroundArea16` warp zone (64x15, mushroom ledges + beanstalk), the page 8
  underground bonus (16x15) and the shared ending room (32x15, hill +
  staircase + flagpole + castle); it appends the last eight flat tiles
  (`mushroom_cap_left/mid/right` 86..88 solid, `mushroom_stem_top/body`
  89..90 non-solid, beanstalk `bean_top/bean_a/bean_b` 91..93 non-solid);
  `level_4_3` is a 159x15 one-room athletic scene from SMB1
  `L_GroundArea13`/`E_GroundArea13` (20 mushroom ledges, 4 pulleys with
  4 balance pairs, 3 vertical lifts, one power `?`, 27 coins, flagpole and
  end wall/castle) and appends no tiles;
  `level_4_4` is a 192x15 one-room castle scene from SMB1
  `L_CastleArea2`/`E_CastleArea2` (944 gray bricks, 5 lava pools, 4 fire bars,
  Podoboo, Bowser's Flame, two SMB1 loops at cols 74/142, bridge/axe/Spiny
  Bowser and retainer) and appends no tiles; tileset **94 cells**; the
  owner's ToolSuite tile edits are encoded in the generator and
  preserved.
  `level_1_1`, `level_1_2`, `level_2_1`, `level_2_2`, `level_3_1`,
  `level_3_2`, `level_4_1` and `level_4_2` also carry a `foreground` layer
  holding only the interactive pipes (pipes the hero enters or where a Piranha
  Plant emerges); the scene draws it after the actors so the hero and Piranha
  Plants are clipped behind the pipe art. Decorative pipes stay in `background`
  (rule noted in the local `_ref/HANDOFF.md` for future pipe levels).
- Engine physics (`PIXELROOT32_ENABLE_PHYSICS=1`): SMB movement and collision run
  through `KinematicActor::moveAndSlide` against merged static tile bodies;
  World 1-2's vertical moving platforms are one-way `KinematicActor` floors whose
  velocity is fed from the rules layer, so the engine carries the rider.
- Art style: flat geometric PixelRoot palette (see below) with cell sizes and
  general proportions taken from the NES reference sheets.

## Controls (native SDL2)

| Key | NES button | Action |
|---|---|---|
| Arrows | D-pad | Move; Down = crouch (big) / enter pipe. Run + Down crouch-slides under a one-tile-high gap |
| Z | A | Jump (hold for higher jump) |
| X | B | Run; throw fireball (fire form) |
| Enter | Start | Title: start a new game (hold Z = A for Continue after Game Over). Advance after `COURSE CLEAR!` / `GAME OVER` |
| Right Shift | Select | Toggle debug invincibility during play (`DEBUG` on the HUD; see below) |

The native bindings live in `src/platforms/native.h`; button slots are defined in
`src/GameConstants.h`.

### Debug invincibility (native)

```
.pio\build\native\program.exe --level 8-4 --debug   # any level, no enemy/hazard damage
.pio\build\native\program.exe --level 1-1 --invincible   # alias
.pio\build\native\program.exe --level 8-4 --debug --lives 99  # 99 lives (no Game Over reset)
```

`--debug` (alias `--invincible`) starts any `--level` in game mode with debug
invincibility on. While on, `World::hurtPlayer()` is skipped: enemy contact
(walkers, shells, Paratroopas, Piranha Plants, Spinies, Bullet Bills,
Cheep-cheeps, Bloopers, Hammer Bro hammers, Lakitu's eggs), underwater
contact, fire bars, Podoboos, Bowser flames/hammers and Bowser contact cannot
shrink or kill the hero. Stomps, shells, fireballs, power-ups, coins, blocks,
pipes, warps, loops, flagpole and the boss/axe/ending flow keep working, so
every level can be played to its exit. Pits, lava and the level timer still
kill because they call `die()` directly (still testable as level mechanics).
Right Shift (Select) toggles the mode live while playing (edge-triggered, with
the pause tone); a yellow `DEBUG` label at the bottom-right of the HUD shows
when it is on. The mode persists across rooms, deaths, level transitions and
the title. The bench tool accepts the same `--debug` / `--invincible` flag.

`--lives <n>` (debug lives override, 1..250; larger values clamp to 250) makes
every new game, title boot and level reset start with n lives instead of 3, so
dying (pits, lava, timer, or with invincibility toggled off) still respawns in
the same level instead of reaching Game Over and returning to the title / World
1-1. Lives still decrement per death and 1-UPs add up to the normal 250 cap;
the HUD shows `LIVES xN`. `World::debugSetLives(0)` restores the normal 3
lives. The bench tool accepts `--lives <n>` too.

### Level viewer (native, frozen inspection)

```
.pio\build\native\program.exe --viewer                # starts World 1-1
.pio\build\native\program.exe --viewer --level 7-4    # or 1-1..1-4 / 2-1..2-4 / 3-1..3-4 / 4-1..4-4 / 5-1..5-4 / 6-1..6-4 / 7-1..7-4 / 8-1..8-4
```

`--viewer` (alias `--inspect`) freezes the world (no timer, enemy AI or
physics) and draws every enemy of the room at its spawn position (Piranha
Plants fully out of their pipes) so the generated levels can be reviewed
without playing. A yellow line at the bottom shows
`VIEW <level> R<room>/<rooms> COL <camera col>/<map width>`.

| Key | Action |
|---|---|
| Left / Right | Pan the camera (hold X to pan fast) |
| Up / Down | Previous / next room of the level (wraps; 1-room levels ignore it) |
| Enter | Next level (1-1 -> 1-2 -> 1-3 -> 1-4 -> 2-1 -> 2-2 -> 2-3 -> 2-4 -> 3-1 -> 3-2 -> 3-3 -> 3-4 -> 4-1 -> 4-2 -> 4-3 -> 4-4 -> 5-1 -> 5-2 -> 5-3 -> 5-4 -> 6-1 -> 6-2 -> 6-3 -> 6-4 -> 7-1 -> 7-2 -> 7-3 -> 7-4 -> 8-1 -> 8-2 -> 8-3 -> 8-4 -> 1-1), always room 1 |

## Game flow (single player)

- Boot shows a single-player title screen (`SUPER PIXELROOT`, `1 PLAYER GAME`,
  `PRESS START`); no 2-player/Luigi/Select mode.
- Start on the title shows the black `WORLD X-Y` card (`WORLD 1-1`,
  `MARIO  X3`) for 2 s, then the level. `COURSE CLEAR!` + Start shows the card
  for the next level: 1-1 -> 1-2 -> 1-3 -> 1-4 -> 2-1 -> 2-2 -> 2-3 -> 2-4 -> 3-1 -> 3-2 ->
  3-3 -> 3-4 -> 4-1 -> 4-2 -> 4-3 -> 4-4 -> 5-1 -> 5-2 -> 5-3 -> 5-4 -> 6-1 -> 6-2 -> 6-3 -> 6-4 -> 7-1 -> 7-2 -> 7-3 -> 7-4 -> 8-1 -> 8-2 -> 8-3 -> 8-4 (keeping the hero's power form). Clearing 8-4 (real Bowser, axe/bridge) plays the 5-line Princess ending (`THANK YOU MARIO!` ... `TO SELECT A WORLD`); B then returns to the title and unlocks Hard Mode plus the title world selector 1..8.
- Game Over shows `GAME OVER`; Start (or the 3 s timer) returns to the title.
  On the title, Start begins a new game and A+Start (Z+Enter) continues from
  the start of the saved world; both reset score, coins and lives to 3.
- SMB1 halfway checkpoint: 1-1 page col 80, 1-2 col 96, 1-3 page 4 col 65 (the
  island under the `CHECK POINT` label), 2-1 page 6 col 96, 2-2 page 5
  col 80, 2-3 page 7 col 112 (second tree ledge), 3-1 page 6 col 96, 3-2 page
  6 col 96, 3-3 page 4 col 65, 4-1 page 6 col 96, 4-2 page 6 col 96 (main
  room), 4-3 page 4 col 65, 5-1 page 6 col 96, 5-2 page 6 col 96, 5-3 page 4
  col 65, 6-1 page 6 col 96, 6-2 page 6 col 96, 6-3 page 4 col 97 (respawn
  lands on the (97,13) ledge), 7-1 page 6 col 96, 7-2 page 5 col 80, 7-3 page
  7 col 112; 1-4, 2-4, 3-4, 4-4, 5-4, 6-4, 7-4 and 8-1..8-4 have none
  (castle levels / World 8, SMB1 halfway page 0).
  Once the camera reaches
  that page, a lost life respawns at the left edge of the checkpoint page
  (same room, small hero); before it, the room restarts at its start. Dying in
  a 1-2 room keeps that room (underground/end) instead of replaying the intro;
  dying in the 8-4 water room respawns standing on its arrival pipe B with the
  Underwater music (and plain teleports across 8-4's loop triggers 96/176/256
  fire the immediate loopback while armed; the forward pipes 81/152/228 stay
  reachable before them).

## General SMB1 systems (complete, single-player — T1–T19)

- Platform kinds (`rules::PlatformKind`): `Vertical` (existing lifts, wrap at
  the ends), `Horizontal` (left/right, wrap), `Flimsy` (stays put until the
  hero stands on it, then accelerates downward carrying the rider) and
  `Balance` (seesaw pair linked by index: weight on one side lowers it and
  raises the partner, clamped to the travel range), and `Right` (SMB1
  `RightPlatform` `$2a`: motionless until the hero stands on it, then slides
  right at 1 px/tick and stops at `maxX` without wrapping). Reader carries the
  rider on both axes; the scene feeds the engine platform actors the per-tick
  displacement. `RoomTheme::Athletic` exists (same sky palette).
  `RoomTheme::Night` (value 5, black backdrop, Overworld BGM, excluded from
  the sky themes) was added for World 3-1 Coin Heaven, 3-2 and 3-3; the
  platform capacity is `kMaxPlatforms = 12` (3-3 has 11 lifts).
- Koopa Paratroopas: green hops continuously along the ground; red hovers
  32 px up/down in place. Stomping either removes the wings and turns it into
  a green Koopa Troopa (next stomp shells it); fireballs would kill them as
  normal walkers.
- Jumping boards (trampolines, SMB1 `Jumpspring`): a 16×32 spring resting on
  the ground (two tiles tall, solid). Landing on its top starts the SMB1
  4-stage cycle: the hero's own movement is suspended and the board moves him
  2 px/tick down for 8 ticks (plate offsets +8, +16 px) then 2 px/tick up for
  8 ticks (plate +8, 0 px), keeping his horizontal speed. The 16th tick
  launches him at 7 px/tick; a fresh A press during the compression/rebound
  (stages 2–4; A already held on landing does not count) raises it to
  12 px/tick. Data: `level_data::TrampolineDef {room, x, y}`
  (x = column, y = top row); the scene draws the flat spring (white plate,
  orange coil, charcoal base) and builds its 16×32 body.
- Castle systems (S5/S10): `RoomTheme::Castle` (black backdrop, SMB1 castle
  palette) and the `MusicCue::Castle` castle theme (`smb_castle`, 140 BPM
  C-minor loop, `Nes` profile; the room-theme music selection now lives in
  `World::roomMusic()`, and a Starman still overrides it and returns to it).
  Lava pools (`LavaDef {room, x, y, widthTiles, heightTiles}`): top row is the
  killing surface (pit-equivalent), cells stay non-solid; the scene clears the
  region and paints the flat pool (red body, orange surface band, drifting
  yellow crests). Fire-Bar (`FireBarDef {room, x, y, length, speed, dir}`):
  rotates around a solid pivot tile with the SMB1 8.8 spin state (32 angle
  steps per turn, speed byte 0x28 slow / 0x38 fast, dir clockwise adds /
  counter-clockwise subtracts); 6 balls short / 12 long every 8 px along the
  ray; an 8×8 ball hurts on contact (Starman ignores it). Podoboo
  (`PodobooDef {room, x, y}` on a lava surface row): leaps at -7 px/tick with
  SMB1 gravity 0x1C/256 (max fall 3, ~224 px apex), falls back into the lava,
  hides `kPodobooHideTicks` (32) ticks and leaps again; 8×8 contact hurts.
  Bowser's flame: spawned by `World::spawnFlame(x, y, targetY)` (T7's boss
  will use it), 24×8 three-block flame; SMB1 `X_MoveForce -= 0x40` travel
  left (2,1,1,1 px per 4 ticks = 1.25 px/tick average), drifts 1 px/tick to
  `targetY` and stops, hurts on contact (16×8 box), disappears off-screen
  left.
- Castle boss room (S5/S7): `LevelDef` gains `world` (1–8) and the boss-room
  fields `bossRoom` (-1 = none), `bossX/bossY`, `axeX/axeY`,
  `bridgeX/bridgeY/bridgeWidth`. The bridge is solid (rules solidity + per-tile
  16×16 scene bodies drawn as orange/brown planks); the axe tile sits at its
  right end. Touching the axe (`Phase::CastleVictory`) freezes input; a living
  Bowser's bridge drops one tile every 4 ticks from the right end, then Bowser
  turns defeated and falls until Y ≥ 224 (`LevelComplete`). Bowser:
  28×32 hitbox standing on the bridge, patrols 2 px every 4th tick within
  ±33 px of his origin, hops (`DEC Y`, −2 px/tick, SMB1 EnemyFrameTimer 0x20)
  then slow-falls back (gravity 0x0F/256, max 2) and reloads; breathes a
  Bowser flame (boss.x − 14, boss.y + 8; targets 144/128/112/144) every 64
  ticks in worlds 1–5 and 8; throws hammers in worlds 6–8 while dropping
  (every 4th tick: vx ±1 px/tick, vy −2, gravity 0x10/256, max 4); contact
  hurts (Starman protects, cannot be stomped). Five fireball hits remove one
  `hp` each; the fifth makes him hop and fall with a 5000-point popup
  (fake Bowser in worlds 1–7 maps to `fakeKind` 1..7 = SMB1 BowserIdentities
  Goomba/Koopa/Buzzy/Spiny/Lakitu/Blooper/HammerBro; world 8 is the real
  Bowser, `fakeKind` 0). If he was already defeated by fireballs the axe
  skips the bridge collapse (SMB1 behaviour). The room then enters
  `Phase::CastleMessage` (castle clear / ending, see the next bullet).
- Castle clear and ending (S3/S11): `Phase::CastleMessage` shows one line at
  a time for `kCastleMessageTicks` (48) ticks. Worlds 1-7 show the three
  Mushroom Retainer lines (`THANK YOU MARIO!`, `BUT OUR PRINCESS IS IN`,
  `ANOTHER CASTLE!`) with the flat Retainer figure, then advance like the
  flagpole clear. World 8 shows the five-line Princess ending (`THANK YOU
  MARIO!`, `YOUR QUEST IS OVER.`, `WE PRESENT YOU A NEW QUEST.`, `PUSH
  BUTTON B`, `TO SELECT A WORLD`) and waits on the last line; a fresh B press
  returns to the title and sets `hardModeUnlocked()`. The title then shows
  the world selector: B cycles `WORLD 1`..`WORLD 8`, and a game started from
  the title runs with `hardMode()` true. Worlds 1, 2, 3 and 4 have authored
  levels: selecting world 2 starts at 2-1, world 3 at 3-1 and world 4 at 4-1,
  while worlds 5-8 still fall back to 1-1;
  the Hard Mode rules are in the Buzzy Beetle / Hard Mode bullet below. Scene: `drawCastleMessage`
  (Retainer or Princess, line reveal).
- Underwater (S6/S10): `RoomTheme::Underwater` (blue water backdrop like the
  sky) and `MusicCue::Underwater` (new `smb_underwater` loop, 100 BPM; also
  selected when the tool/test override `debugSetUnderwater(true)` forces
  swim mode). Swim physics: a fresh A press starts a paddle stroke at -2
  px/tick (SMB1 `$FE`), reloads `kSwimTimerTicks` (0x20, 32 ticks) and emits
  the stomp-bank tick; a fresh press can re-stroke while the timer is loaded
  or the hero is not rising. Rising while A is held uses `0x0D/256` gravity,
  releasing/dumping uses `0x0A/256` (slow sink); horizontal cap 1.5 px/tick
  with the walk acceleration regardless of B (1.0 standing on solid ground);
  a stroke at or above the water surface (`kSwimSurfaceY` 20, SMB1 `$14`) is
  zeroed and the engine move clamps the hero below it. No stomp: in a water
  room every enemy contact hurts (Starman still kills). Water currents
  (`level_data::CurrentDef {room, x, widthTiles}` -> `Current`; SMB1
  whirlpools): inside the extent the hero is pulled 1 px toward the centre
  every other tick (never into a solid tile), the stroke weakens to -1
  px/tick with `0x04`/`0x09` swim forces, and a `0x10/256` downward pull
  clamps vertical speed to +-1. Coral reefs (`level_data::CoralDef {room, x,
  y, widthTiles, heightTiles}` -> `Coral`): solid rectangles through
  `isCellSolid`, drawn flat green with a scene body per reef. Scene:
  `drawCorals`, `drawCurrents` (inward arrows + dashed centre line),
  debug hooks `debugSetUnderwater`/`debugAddCurrent`/`debugAddCoral`.
- Cheep-cheeps and Blooper (S6/S7): data codes 6/7/8 -> `EnemyType::CheepRed`
  / `CheepGray` / `Blooper` (14x14 hitbox, new flat sprites `cheep_red0..1`,
  `cheep_gray0..1`, `blooper0..1`). Red Cheep-cheep in a dry room (SMB1
  `FlyingCheepCheep`): leaps from below the screen (spawn y 248 = `$F8`) with
  vy -5 px/tick, gravity `0x0D/256` and max fall 5; horizontal speed 1 px/tick
  (even spawn columns from the hero's right, odd from the left; offsets cycle
  `0x80/0x30/0x40` from `FlyCCXPositionData`); free arc (no tile collision),
  at most `kFlyingCheepMax` (3) in the air, stompable like a Goomba. In water
  rooms the red one swims like SMB1 `$0B`: left at `0x80/256` (0.5 px/tick).
  Gray Cheep-cheep (`$0A`) swims left at `0x40/256` (0.25 px/tick). Both
  swimmers ignore terrain, start upward and wave +-15 px around their spawn
  row at `0x20/256` px/tick, despawning past the left edge. Blooper
  (`MoveBloober`/`ProcSwimmingB`): swims up and sideways toward the hero while
  the speed ramps 0 -> 1 -> 2 px/tick every 8 ticks and back to 0, then
  floats down 0.5 px/tick until 16 px above the hero and repeats; never
  above row `0x20`; steering turns toward the hero every 64 ticks
  (deterministic stand-in for the LFSR mask 0x3F).
- Buzzy Beetle and Hard Mode rules (S7/S11): data code 9 -> `EnemyType::Buzzy`
  (14x14 hitbox, new flat sprites `buzzy_walk0..1`, `buzzy_shell0..1`).
  Stomping a Buzzy turns it into a shell (`EnemyState::ShellIdle`, 14 px tall)
  that can be kicked like a Koopa shell and stopped again by stomping; a
  moving shell kills other walkers. Buzzy Beetles are fireproof (SMB1
  `HandleEnemyFBallCol`): a fireball that touches one is spent with a bump
  and the beetle survives; Starman still kills it. Hard Mode (`hardMode()`,
  set by Start once the world select is unlocked; tool hook
  `debugSetHardMode`): every Goomba entry (single and group) loads as a Buzzy
  Beetle; walking Goombas, Koopas (green and red) and Buzzies move at
  `NormalXSpdData[1]` `$F4` = 0.75 px/tick (normal `$F8` = 0.5); platforms
  wider than 32 px (`kHardModeLiftWidth`, SMB1 `SPBBox` bound box 5 = `$20`,
  last two 8 px sprites off-screen) shrink to 32 px from the same left edge;
  the flying Cheep-cheep cap rises to 4 (`SecondaryHardMode`); Blooper
  steering re-evaluates every 16 ticks (LFSR mask 0x03 vs 0x3F). Scene:
  `drawEnemies` walk/shell frames, debug hook `debugSetHardMode`.
- Hammer Bro (S7): data code 10 -> `EnemyType::HammerBro` (14x24 hitbox, new
  flat sprites `hammer_bro0..3`: 16x24 art bottom-aligned in a 16x32 cell,
  walk frames 0-1 and raised-arm throw pose 2-3). Hops: when the jump timer
  expires (`HammerBroJumpCode`) it launches at `$FA` = -6 px/tick when in the
  lower screen half or `$FD` = -3 above (the `$70-$7F` band picks by a
  deterministic spawn bit); gravity `0x3D/256`, max fall 3; landing waits for
  the `EnemyFrameTimer` air lock (32 ticks, or 55 `$37` in Hard Mode when the
  upper-screen bit matches); the next jump timer is `$C0` plus a deterministic
  6-bit pattern from the spawn column/row. While the jump timer counts it
  throws hammers on `HammerThrowTmrData` (`$30` = 48 ticks, Hard Mode `$1C` =
  28): a hammer is held above the head (enemy X+2, Y-10) for 14 ticks, then
  launched at vy -2 and vx +-1 px/tick in the Hammer Bro's facing direction
  with gravity `0x10/256` and max fall 4, off-screen despawn; touching the
  hero hurts, bounces once horizontally, and Starman takes no damage. The
  throw pose draws while it holds a hammer. Movement: shimmy +-0.25 px/tick on
  `FrameCounter` bit 6, facing the hero; once the walking timer (`$80` interval
  ticks of 21 frames = 2688 frames, ~100 time units; Hard Mode `$50` = 1680)
  expires with the hero on its left it charges left at -0.5 px/tick. Stomping
  defeats it (tumbles down off-screen); fireballs, moving shells, block bumps
  and Starman also kill it. Hammer Bros are placed in pairs in level data
  (two adjacent entries; SMB1 has no pair-spawning code).
- Lakitu, Spiny and Spiny Egg (S7): data code 11 -> `EnemyType::Lakitu`
  (14x24 hitbox; flat sprites `lakitu0..1`, 16x24 art bottom-aligned in a
  16x32 cell) and data code 12 -> `EnemyType::Spiny` (14x14 hitbox; sprites
  `spiny_walk0..1`, `spiny_egg0..1`). Lakitu spawns 32 px past the right
  screen edge at Y `$20` (`PutAtRightExtent`), holds that height and follows
  the hero horizontally: `PlayerLakituDiff` clamps the horizontal difference
  to 60 px (`$3C`), subtracts the distance steps (1/16 px each) from
  `LakituDiffAdj` (`$15` standing / `$30` walking / `$40` running) and only
  re-evaluates the direction beyond 60 px (left-to-right turns at once;
  right-to-left decelerates 1/16 px/tick first). Every `$80` frames
  (`FrenzyEnemyTimer`) it drops a Spiny Egg unless the hero is above Y `$2C`,
  drawing the raised-arm throw frame for the last `$10` ticks. The egg starts
  at the cloud, 8 px above it, launched up at `$FD` (-3 px/tick) with
  horizontal speed from `PRDiffAdjustData` (`$20` minus the distance steps)
  toward the hero, gravity `$20/256` and max fall 3; landing hatches it into
  a Spiny walking at 0.5 px/tick toward the hero. Spiny (and egg) contact
  hurts instead of stomping, block bumps cannot kill them, and fireballs,
  Starman and moving shells kill them. Stomping or fireballing a Lakitu
  tumbles it off-screen; after `kLakituRespawnTicks` (128-frame deterministic
  stand-in for `LakituReappearTimer >= 7`) it reappears at the right extent.
  Once the hero grabs the flagpole the Playing tick stops, so the Lakitu
  stops moving and stops counting its egg timer. Scene: `drawEnemies` draws
  Lakitu normal/throw frames by the egg timer and Spiny egg/walk frames.
- Bullet Bill and Turtle Cannon (S7): `EnemyType::BulletBill` (spawned by
  cannons only, 14x14 hitbox; flat sprite `bullet_bill`, 16x16) and
  `CannonDef { room, x, y, heightTiles }` -> `Cannon` (up to 6 per room,
  `buildCannons`; the stack is solid through `isCannonSolid`). `stepCannons`
  follows `ProcessCannons`: it skips water areas and fires one Bullet Bill
  from each cannon every `kCannonFireTicks` (80 ticks; 40 in Hard Mode, the
  deterministic stand-in for SMB1's `Cannon_Timer` + `SecondaryHardMode`
  LFSR mask cadence). `BulletBillHandler`: the bill spawns at the cannon's
  column, centred on the barrel row, flies straight horizontally at 1.5
  px/tick (`BulletBillXSpdData` `$18`/`$E8`) with no gravity or terrain
  collision toward the hero's side, and is discarded at once when the hero
  is inside the SMB1 `$00+$28 < $50` window (40 px left .. 39 px right of
  the barrel), so the cannon never fires point-blank or under the hero.
  Bullet Bills are immune to fireballs (the fireball is spent with a Bump
  and the bill lives), are stomped into a straight-down defeated tumble
  (gravity `$3D/256`, max 3, no horizontal motion), die to Starman, moving
  shells and block bumps, and are erased past the off-screen bounds. Scene:
  `drawEnemies` draws `kBulletBill`; `drawCannons` draws the flat
  charcoal/gray stack; `debugAddCannon` places one in bench/tools.
- Beanstalk/vine block, climbing and Coin Heaven (S9): `BlockKind::VineBrick`
  (generator kind code `kBlockVine = 7`; authored in 2-1 at (83,5)) is
  hit from below and turns into a used block that grows a `Vine` from its
  top (`spawnVine`, up to 4): `VineObjectHandler` grows 1 px on frames where
  `FrameCounter` bit 1 is set (2 of every 4 ticks) until `baseY +
  kVineAboveTop` (one tile above the screen top). The hero grabs a grown
  vine with Up/Down when his centre is within 6 px of the vine column and
  his body overlaps the stem above the block; while `PlayerState::climbing`
  the rules move him directly (engine actor skipped like the jumping board):
  Up/Down climb 1 px/tick, horizontal position snaps to the vine centre,
  Down at the base dismounts onto the block, A jumps off, and the top clamps
  at the grown tip. Climbing off the top edge (`feet <= 0`) triggers a
  `WarpTrigger::VineTop` warp: 1-1 room 2 and 1-2 room 4 are built-in 15x15
  Athletic Coin Heaven sub-rooms (cloud floor row 12 cols 0..10, raised
  cloud row 9 cols 5..8, exit gap cols 11..14) with 10 coins from
  `LevelDef::extraCoins` loaded only when entered (main-level coin tables
  unchanged), dropping the hero in at column 2. Falling below the room
  (`y > 256`, SMB1 CloudExit) returns to the main room on top of the used
  vine block with the saved vine state restored; World 2-1 sets
  `LevelDef::coinHeavenExitX = 160` (SMB1 page 10 screen left) so its exported
  80x15 scrolling Coin Heaven (room 1) drops the hero back into the main room
  at col 160 + 40 px with the camera on that page instead; normal rooms still
  die in pits. Scene: `drawProceduralRoom` draws the flat white cloud platforms and
  spinning coin sprites for rooms without an exported tilemap,
  `buildProceduralRoomBodies` gives their solid cells static bodies,
  `drawVines` draws the green stem/leaves, active `VineBrick` blocks draw
  flat maroon/crimson brick art, `drawPlayer` uses the climb frames while
  climbing; `debugAddVineBlock(tx, ty)` stages a block for bench.
- Items (S9): only one active power-up item at a time — `spawnItem` reuses
  the single item slot (SMB1 `PowerUpObject` in enemy slot 5), so releasing
  a new Mushroom / Fire Flower / 1-Up / Starman removes the previous one;
  coins are not items and are unaffected. The item still rises 1 px/tick
  for `h` ticks (`emerge`); on the release tick a Mushroom, 1-Up or Starman
  takes `kItemSpeed` (0.5 px/tick) to the right (SMB1 `GrowThePowerUp` always
  starts right; only a wall reverses it). It does not depend on the hero's
  side (the SMB3 rule). Fire Flowers stay where they rose (`vx = 0`,
  `moving = false`).
- SMB1 hurtboxes (`BoundBoxCtrlData`, disassembly `$E1FD`): damage, stomp,
  item pickup and hazards use SMB1's compact, feet-anchored boxes instead of
  the movement boxes. Hero: 10x12 small (1 px inset each side, 12 px tall at
  the feet), 12x24 big standing (8 px head clearance) and 12x12 big crouching;
  `moveAndSlide`/tile clearance keep `kPlayerWidth=12` and heights 15/31/15.
  Enemies: Goomba/Cheep/Blooper/Spiny/Piranha/Bullet Bill 10x6 (bottom 4 px
  above the feet), Koopa/Paratroopa/Buzzy/Lakitu 12x12 (bottom 3 px above),
  Hammer Bro 8x24; power-ups 12x12; the player fireball stays 8x8. Earlier
  bullets' 14x14/14x24 sizes describe the movement/sprite boxes, unchanged.
  Bowser, Bowser flames and hammers keep their previous boxes for now
  (visual-anchor verification pending).
- Bump column selection: `handleCeilingBump` walks the columns the hero's
  12 px box overlaps and bumps the first block that is not `Broken`. A
  broken brick is no longer solid, so jumping with the head at the corner of
  a neighbouring brick skips the empty tile instead of consuming the bump on
  a no-op. `test_broken_brick_does_not_swallow_corner_bump` pins the 1-2
  2-row brick block case (break (84,8), then bump the corner of (85,8)).
- Combat scoring and shell bulldozer chain (S8): the enemy point table
  (`enemyPoints`, SMB1 FloateyNum values) awards Goomba / Koopa / Red Koopa /
  Buzzy 100, Piranha Plant / Cheep-cheep (red and gray) / Blooper / Bullet
  Bill / Spiny (and its egg) / Lakitu 200, Paratroopa (green/red) 400 and
  Hammer Bro 1000 (Bowser stays 5000). Fireball kills, block bumps and Starman
  contact award that table value; Buzzy Beetles and Bullet Bills stay
  fireproof (fireball spent, enemy lives, no score), Spiny cannot be stomped
  or block-killed and Piranha Plants cannot be stomped. Stomp-chain scoring
  follows SMB1 `HandleStompedShellE`: `StompChainCounter` (reset on landing)
  plus `StompTimer` (incremented per stomp, decays one per tick) select
  FloateyNum control 1..11 = 100, 200, 400, 500, 800, 1000, 2000, 4000, 5000,
  8000, 1-UP (control 11 also emits `Sfx::OneUp`, matching SMB1
  `FloateyNumbersRoutine`); the normal bounce rhythm gives the full sequence
  and the 11th stomp is a 1-UP (`test_stomp_sequence_uses_smb1_floatey_table`).
  Cheep-cheeps,
  Blooper, Hammer Bro, Lakitu, Bullet Bill and Paratroopa award their table
  value flat (stomping a Paratroopa still demotes it to a green Koopa). A
  kicked shell's bulldozer chain (`Enemy::shellChain`, reset on every kick)
  awards 500, 800, 1000, 2000, 4000, 5000, 8000 and then a 1-UP for each
  further enemy defeated by that kick. Kicking an idle shell awards SMB1 kick
  points (`control = 3 + StompChainCounter`: 400 on the ground, 500 after one
  stomp, 1-UP from counter 8; the revival-window `KickedShellPtsData` case is
  not modeled because shells do not revive here). Stomping a shell (idle or
  moving) bounces the hero: an idle shell is kicked away (kick points), a
  moving shell is stopped and awards the stomp chain (`HandleStompedShellE`),
  so repeatedly bouncing on the same shell without touching the ground yields
  points and reaches 1-UPs (`test_shell_stomp_chain_scores_and_one_up_bounce`).
  A moving shell's wall/pipe rebound sound (`Sfx::Bump`) only plays while the
  shell is in the camera view (`test_moving_shell_bounce_sfx_only_on_screen`).
- Off-screen enemy erasure (SMB1 `OffscreenBoundsCheck`): after enemy movement
  each frame, normal enemies are erased once their X leaves the extended screen
  bounds: `cameraX - 72` on the left and `cameraX + 240 + 72` on the right
  (port canvas 240 px vs the NES 256, margins unchanged). Hammer Bro and
  Piranha Plant use the SMB1 16 px left margin (`cameraX - 16`); Piranha Plant
  and the Spiny egg are kept on the right side; the dry-room Flying Cheep-cheep
  skips the check; Bullet Bills keep their own bounds check. A shell left far
  behind is therefore erased and cannot bounce off a distant pipe and return
  (`test_offscreen_bounds_erase_matches_smb1`).
- Time, hurry-up and single-player pause (S10): the level timer counts down
  one unit per 24 ticks only while `Phase::Playing`; at 0 Time Up ends the
  life (death sound/music, big or small hero) and the respawned life reloads
  400. `World::hurryUp()` is true strictly below 100 units (`kHurryUpTime`);
  the scene raises the music tempo through `MusicPlayer::setTempoFactor`
  (`kHurryTempoFactor` 1.5) only for in-level area cues (overworld,
  underground, Star, castle, underwater) and restores 1.0 for clear, death,
  game-over and stop. Start during play toggles `World::paused`
  (edge-triggered, `Sfx::Pause` on both pause and resume, the toggle tick
  itself frozen): while paused the rules tick, timer, enemies, animations and
  engine physics are skipped and the scene pauses/resumes the MusicPlayer;
  the `pause` bench scenario runs right, holds inputs through a pause
  (frames 10..49) and resumes at frame 50.
- World 1-3 uses the Horizontal lift kind, red Koopas, red Paratroopas and its
  own 300 s timer; World 1-4 authors the castle room (lava pools, 7 slow fire
  bars, 6 hidden coin blocks, a 2-tile horizontal lift, the standalone
  Bowser's Flame stream, the screen-gated fake Bowser, bridge/axe collapse and
  the retainer message), 2-1 authors the trampoline at (188,11), the vine
  block at (83,5)/`VineTop` warp, the 80-column scrolling Coin Heaven, the
  underground bonus warp and the `Right` cloud lift, and 2-2 authors the
  underwater water room (whirlpool currents, coral/green blocks, Bloopers and
  the water Cheep-cheep frenzy). Flimsy/Balance platforms and cannons still
  have no authored level data
  (the 1-1/1-2 Coin Heaven sub-rooms exist but no authored block triggers
  them there); they are covered by host tests
  (`test_athletic_platform_kinds`,
  `test_paratroopas_hop_hover_and_lose_wings`,
  `test_trampoline_bounce_and_high_bounce`,
  `test_castle_lava_kills_like_a_pit`, `test_firebar_spins_and_hurts`,
  `test_podoboo_leaps_from_lava_and_hurts`,
  `test_bowser_flame_travels_left_and_hurts`,
  `test_bowser_boss_patrol_jump_and_breath`,
  `test_bowser_fireballs_fake_and_real_boss`,
  `test_axe_bridge_collapse_and_boss_defeat`,
  `test_boss_hammers_and_world_rules`,
  `test_castle_clear_message_then_next_level`,
  `test_princess_ending_unlocks_hard_mode_world_select`,
  `test_underwater_swim_stroke_and_buoyancy`, `test_underwater_no_stomp`,
  `test_water_current_weakens_swim_and_pulls`, `test_coral_reef_is_solid`,
  `test_cheep_red_leaps_from_below_screen`, `test_cheep_swimmers_and_blooper`,
  `test_buzzy_beetle_shell_and_fire_immunity`,
  `test_hard_mode_goombas_speed_and_narrow_lifts`,
  `test_hammer_bro_hop_throw_and_hammer_rules`,
  `test_hammer_bro_pair_stomp_and_hard_mode`,
  `test_lakitu_follows_drops_eggs_and_respawns`,
  `test_spiny_egg_hatches_and_spiny_rules`,
  `test_cannon_fires_bullet_bill_and_breaks_off_near_hero`,
  `test_bullet_bill_fireball_immunity_stomp_and_despawn`,
  `test_vine_block_grows_beanstalk_and_climbs_to_coin_heaven`,
  `test_vine_edge_cases_and_world12_coin_heaven`,
  `test_single_active_item_replaces_previous`,
  `test_item_release_direction_always_right`,
  `test_smb1_player_and_enemy_hurtboxes`,
  `test_broken_brick_does_not_swallow_corner_bump`,
  `test_world13_layout_blocks_and_coins`,
  `test_world13_enemy_table_matches_original`,
  `test_world13_platforms_move_and_wrap`,
  `test_world13_checkpoint_flagpole_and_title`,
  `test_enemy_scoring_table_for_fireball_block_and_star`,
  `test_stomp_chain_and_shell_bulldozer_chain`,
  `test_hurry_up_threshold_and_time_up_kills_big_hero`,
  `test_pause_toggles_with_start_and_freezes_world`,
  `test_world21_layout_blocks_and_coins`,
  `test_world21_enemy_table_matches_original`,
  `test_world21_warps_underground_and_return_pipe`,
  `test_world21_beanstalk_cloud_heaven_lift_and_exit`,
  `test_world21_checkpoint_respawn`,
  `test_world21_flagpole_clear_advances_to_world22`,
  `test_world22_layout_rooms_terrain_enemies_and_coins`,
  `test_world22_intro_water_exit_and_flagpole`,
  `test_world22_checkpoint_ending_respawn_and_hole_death`,
  `test_world22_water_cheep_frenzy`)
  and the `trampoline` / `castle` / `boss` / `ending` / `underwater` /
  `leaping` / `water` / `buzzy` / `hardmode` / `hammerbro` / `lakitu` /
  `bulletbill` / `vine` / `w21` / `w22` / `pause` bench scenarios.

## Build, run, test

Requirements: PlatformIO Core, the `native` platform (SDL2; on Windows the
MSYS2/MinGW include/lib paths in `platformio.ini`), and the engine dependency
`gperez88/PixelRoot32-Game-Engine@^1.17.0` (fetched by PlatformIO; World 8 needs
the 1.18.0 release, whose `TileMapGeneric::width/height` are `uint16_t` so rooms
wider than 255 tiles render untruncated. Until 1.18.0 is published, build
against the engine branch `feat/tilemap-16bit-dimensions`; `^1.17.0` resolves to
1.18.0 automatically once published).

```powershell
cd games/super-pixelroot

# Native simulator (SDL2 window, 240x240 logical, opens 2x = 480x480)
pio run -e native
.pio\build\native\program.exe              # World 1-1
.pio\build\native\program.exe --level 1-2  # start World 1-2 directly
.pio\build\native\program.exe --level 1-3  # start World 1-3 directly
.pio\build\native\program.exe --level 1-4  # start World 1-4 directly
.pio\build\native\program.exe --level 2-1  # start World 2-1 directly
.pio\build\native\program.exe --level 2-2  # start World 2-2 directly
.pio\build\native\program.exe --level 2-3  # start World 2-3 directly
.pio\build\native\program.exe --level 2-4  # start World 2-4 directly
.pio\build\native\program.exe --level 3-1  # start World 3-1 directly
.pio\build\native\program.exe --level 3-2  # start World 3-2 directly
.pio\build\native\program.exe --level 3-3  # start World 3-3 directly
.pio\build\native\program.exe --level 3-4  # start World 3-4 directly
.pio\build\native\program.exe --level 4-1  # start World 4-1 directly
.pio\build\native\program.exe --level 4-2  # start World 4-2 directly
.pio\build\native\program.exe --level 4-3  # start World 4-3 directly
.pio\build\native\program.exe --level 4-4  # start World 4-4 directly
.pio\build\native\program.exe --level 5-1  # start World 5-1 directly
.pio\build\native\program.exe --level 5-2  # start World 5-2 directly
.pio\build\native\program.exe --level 5-3  # start World 5-3 directly
.pio\build\native\program.exe --level 5-4  # start World 5-4 directly
.pio\build\native\program.exe --level 6-1  # start World 6-1 directly
.pio\build\native\program.exe --level 6-2  # start World 6-2 directly
.pio\build\native\program.exe --level 6-3  # start World 6-3 directly
.pio\build\native\program.exe --level 6-4  # start World 6-4 directly
.pio\build\native\program.exe --level 7-1  # start World 7-1 directly
.pio\build\native\program.exe --level 7-2  # start World 7-2 directly
.pio\build\native\program.exe --level 7-3  # start World 7-3 directly
.pio\build\native\program.exe --level 7-4  # start World 7-4 directly
.pio\build\native\program.exe --level 8-1  # start World 8-1 directly
.pio\build\native\program.exe --level 8-2  # start World 8-2 directly
.pio\build\native\program.exe --level 8-3  # start World 8-3 directly
.pio\build\native\program.exe --level 8-4  # start World 8-4 directly
.pio\build\native\program.exe --level 8-4 --debug  # same + debug invincibility
.pio\build\native\program.exe --level 8-4 --debug --lives 99  # + 99 lives

# ESP32 hardware targets (same wiring as games/top_down_city; flash with -t upload)
pio run -e esp32dev_ST7789
pio run -e esp32dev_ILI9341

# Host unit tests (engine-free rules layer, no display, Unity)
pio test -e host_test

# Scripted benchmark / playtest driver (headless SDL dummy video)
pio run -e bench
.pio\build\bench\program.exe idle          # also: walk, runjump, pipe, viewer, bonus, full, auto, w12, w13, w14, w21, w22, w23, w24, w31, w32, w33, w34, w41, w42, w43, w44, w51, w52, w53, w54, w61, w62, w63, w64, w71, w72, w73, w74, w81, w82, w83, w84, underground, slide, crawl, star, fireworks, title, trampoline, castle, boss, ending, underwater, leaping, water, buzzy, hardmode, hammerbro, lakitu, bulletbill, vine, climb, anim, pause
.pio\build\bench\program.exe auto 3600 --csv bench.csv
.pio\build\bench\program.exe runjump --realtime --window --csv rt.csv
.pio\build\bench\program.exe underground --level 1-2 --room 1 --teleport 2224,208 --shot 1=shot.ppm
.pio\build\bench\program.exe idle 60 --level 8-1 --debug --shot 30=shot.ppm
```

`host_test` runs four suites (188 cases): `test_rules_physics` (SMB constants and
motion, crouch-slide), `test_rules_world` (blocks, power-ups, enemies, shells,
fireballs, bonus room, flagpole, scoring, lives, World 1-2 warps, World 1-3
layout/objects/enemy table/platforms/checkpoint/flagpole/title, World 1-4
layout/blocks/hidden coin blocks/lava/fire bars/lift/flame stream/boss gate/
axe-message-to-title, World 2-3 layout/coins/airborne Cheep frenzy/checkpoint/
flagpole-to-2-4-card, World 2-4 layout/EmptyBlocks/Podoboos/fire bars/rope
lifts/boss/axe/retainer/title/return, World 3-1 rooms/blocks/coins/warps/
vine/checkpoint/flagpole-to-3-2-card, World 3-2 Night layout/36 enemies/pit
terrain/flagpole-to-3-3-card, World 3-3 Night layout/coins/7 enemies/11 lifts
(horizontal/flimsy/balance+links)/flagpole-to-3-4-card, World 3-4 layout/
EmptyBlocks/4 opening pits/6 lava pools/6 Podoboos/9 fire bars/lift/Buzzy
Bowser/axe/retainer/title, World 4-1 layout/blocks/hidden 1-Up/coins/7
enemies/rooms/warps/checkpoint/flagpole-to-4-2-card, World 4-2 layout/5
rooms/60 main blocks/42 coins/7 lifts/23+1 enemies/intro auto-walk/5
warps/vine-to-warp-zone/bonus/ending flagpole-to-4-3-card, World 4-3
layout/ledges/pulleys/balance pairs/vertical lifts/6 enemies/checkpoint/
flagpole-to-4-4-card, World 4-4 layout/loops (pass, fail, camera rewind,
enemy reload)/hazards/Spiny Bowser/axe/retainer/title, World 5-1
layout/blocks/hidden 1-Up/coins/35 enemies/bonus warps/flagpole-to-5-2-card,
World 5-2 layout/3 rooms/55 blocks/73 coins/24 enemies/2 cannons/trampoline/
3 warps/Coin Heaven/water lift carry, World 5-3 layout/1 ? block/23 coins/
8 enemies/2-tile lifts/Bullet Bill frenzy, World 5-4 layout/765 bricks/
11 fire bars/6 Podoboos/secondary flame parameters/Lakitu Bowser/bridge/
retainer-to-title, World 6-1 Night layout/blocks/hidden coin blocks/hidden 1-Up/
Lakitu stop/Lakitu+Piranha/flagpole-to-6-2-card, World 6-2 layout/5 rooms/
109 blocks/100 coins/42 enemies (28 Piranhas)/3 warps chain/water frenzy/
Coin Heaven/coin capacity, World 6-3 layout/1 ? block/24 coins/16 platforms
(2-tile, balance pairs, flimsy)/trampolines/checkpoint 97/Bullet Bill frenzy,
World 6-4 layout/999 bricks/11 fire bars/3 Podoboos/Bloober Bowser hammers
without breath/secondary flame parameters/retainer-to-title, World 7-1 layout/blocks/hidden 1-Up/19 coins/15 enemies/
13 cannons/bonus warps/flagpole-to-7-2-card, World 7-2 3 rooms/14 enemies/
28 coins/3 currents/water frenzy/2 warps, World 7-3 layout/one ? block/35
coins/7 `$4x` enemies incl. flying `$10` Paratroopas/flying Cheep frenzy,
World 7-4 layout/1113 bricks/1 fire bar/2 Podoboos/2 flimsy lifts/4 lava/
Hammer Bro Bowser/6 grouped loops (tally, one loopback, legacy 4-4),
World 8-1 layout/blocks/hidden 1-Up/32 coins/62 enemies/13 pipes + bonus warps,
World 8-2 layout/71 blocks/23 enemies/10 cannons/trampoline/Lakitu stop 62/
bonus warps, World 8-3 layout/33 blocks/14 enemies/3 cannons/wall/flagpole-to-
8-4 card, World 8-4 layout/1117+364 bricks/HiddenCoin/29 enemies (16 Piranhas)/
6 lava/5 water fire bars/Podoboo/HoriPlatform/8 warps/3 immediate loops/
real Bowser + Princess ending + Hard Mode unlock, water-room respawn on pipe B,
horizontal-lift-over-lava survival, secondary-hard cannon/Hammer Bro timings,
7-4 -> 8-1 card and world-select 8 -> 8-1,
world-select 3-4 -> 4-1, 4-4 -> 5-1, 5-4 -> 6-1 and 6-4 -> 7-1,
flame stream/boss gate, moving
platforms, brick breaks, level progression, crouch under a low ceiling, the
1-1 contents/enemy table, Starman, bonus-room bricks, fireworks, athletic
platform kinds and Paratroopas, the jumping-board bounce/high-bounce cycle,
the castle hazards (lava kill, fire-bar spin/contact, Podoboo leap cycle,
Bowser flame travel), the boss room (patrol/jump/breath, 5-fireball defeat
and fake identity, axe/bridge collapse, hammers and world rules), and the
castle clear / ending (Retainer message lines -> next level, Princess ending
-> B unlocks Hard Mode and the title world selector 1..8), and underwater
(swim stroke/buoyancy/surface clamp/speed cap, no stomp in water, current
pull + weakened swim, coral solidity), Cheep-cheeps/Blooper (red leap
arc/timer/cap, gray/red swim speeds + wave, Blooper ramp/float-down/steer/top
limit), and the Buzzy Beetle / Hard Mode (stomp to shell + kick + fire
immunity, Goomba-to-Buzzy conversion for singles and groups, 0.75 enemy walk
speed, 32 px lifts, flying-Cheep cap 4, 16-tick Blooper steering), and Hammer
Bro (hop launch/timers/air lock, hammer hold/launch/gravity/bounce/Starman,
walk-timer charge and shimmy, pair + Hard Mode timers, stomp/fall and
fireball), and Lakitu/Spiny (Lakitu right-edge spawn at Y `$20`, idle/walk
speed adjusters, hero-height egg skip, egg spawn above the cloud with the
throw-frame window, defeat/respawn and flagpole freeze; Spiny egg arc and
hatch into a 0.5 px/tick Spiny, stomp hurts while the Spiny survives,
fireball kills it, block bump kills a Goomba on top but not the Spiny), and
Bullet Bill / Turtle Cannon (first-tick fire cadence 80 ticks / Hard Mode
40, bill at the barrel column centred on the barrel row, straight 1.5
px/tick flight without gravity, the hero next to or on top of the cannon
suppressing the shot with the timer still resetting, opposite-side fire,
fireball spent with Bump while the bill lives, stomp tumble, Starman kill,
off-screen erase, flagpole freeze and water-area skip), and Beanstalk/vine
block + Coin Heaven (block bump turns it into a used block and spawns a vine
from its top, growth 1 px on FrameCounter bit-1 frames = 4 px per 8 ticks
and clamps at one tile above the top, used block does not spawn a second
vine, Up/Down grabs only a grown vine while centred on its column, 1 px/tick
climb up/down, dismount at the base, A jumps off, feet <= 0 warps to the
15x15 Athletic Coin Heaven drop-in at col 2 with 10 extra coins loaded for
1-1 room 2 and 1-2 room 4 while base tables stay 19/34, coin overlap
awards a coin and score, falling past y=256 returns to the main room on top
of the used vine block with the vine restored, and normal-room pit death is
unchanged), and items (a coin block leaves the active item in place,
releasing a new power-up removes the previous one so one item stays active,
Mushroom/1-Up/Starman start moving right on release (also with the hero to
the right; a wall reverses them) and the Fire Flower stays put with zero
horizontal speed), and SMB1 hurtboxes (small hero 10x12, big 12x24, crouch
12x12; Goomba 10x6; Koopa 12x12; Hammer Bro 8x24; the movement boxes are
unchanged; `test_smb1_player_and_enemy_hurtboxes`), and combat scoring (fireball kills
award the table: Goomba 100, Koopa 100, Piranha 200, Cheep 200, Blooper 200,
Spiny and egg 200, Lakitu 200, Paratroopa 400, Hammer Bro 1000; Buzzy and
Bullet Bill spend the fireball with no score and live; block bumps award Koopa
100 and Hammer Bro 1000; Starman contact awards Goomba 100 and Hammer Bro 1000
without touching the stomp chain; the Goomba stomp chain goes 100 -> 200 and
resets on landing; a Paratroopa stomp awards 400 flat and demotes to Koopa;
the shell bulldozer chain awards 500/800/1000/2000/4000/5000/8000 then a 1-UP
on the eighth enemy, and a fresh kick resets the chain), and time/pause
(hurry-up is false at 100 and true at 99, Time Up kills a big hero with the
death cue, costs a life and reloads the timer to 400; Start pauses on an
edge and plays Sfx::Pause, held Start does not toggle again, holding
right+run+jump for 30 ticks while paused freezes time, hero and enemy,
releasing/repressing Start resumes with the resume tick frozen too, and Start
on the title still starts the game), and debug invincibility (enemy side
contact and direct `hurtPlayerForTest` are ignored for small and big heroes,
stomps and score still work, Select toggles the mode edge-triggered, pits stay
lethal, the flag survives level loads;
`test_debug_invincible_blocks_hurt_and_toggles_with_select`), debug lives
override (level/title/new-game resets use the override, a death decrements it
and respawns in the same level, 0 restores 3;
`test_debug_lives_override_survives_resets_and_death`), SMB1 StompChainCounter/
StompTimer table and shell kick/stomp scoring (11-step FloateyNum table to
1-UP, kick control 3 + counter, idle shell kicked, moving shell stopped, chain
kept while airborne; `test_stomp_sequence_uses_smb1_floatey_table`,
`test_shell_stomp_chain_scores_and_one_up_bounce`), moving-shell rebound audio
(`Sfx::Bump` only while on screen;
`test_moving_shell_bounce_sfx_only_on_screen`), and SMB1 off-screen enemy
erasure (72 px left/right margins, 16 px Hammer Bro/Piranha left margin,
right-side Piranha/Spiny-egg exemptions, flying Cheep-cheep exemption;
`test_offscreen_bounds_erase_matches_smb1`)) and `test_smoke` (fixed-step,
rounded native step and level data).

### Native frame pacing

The native simulator does not use the stock `Engine::run()` loop. On Windows
SDL's default Direct3D 9 renderer with `SDL_RENDERER_PRESENTVSYNC` alternated
~2 ms and ~33 ms presents under DWM; with the engine's integer-millisecond
delta the 60 Hz fixed step then ran 0/2 rules ticks per frame, visible as
acceleration/braking. `src/platforms/native.h` now prefers Direct3D 11,
disables SDL vsync (`SDL_HINT_RENDER_VSYNC=0`) and paces
`NativeEngine::runPaced()` on a steady 60 Hz high-resolution clock (DWM still
composites the window tear-free). The scene drives its 60 Hz rules clock from
a rounded microsecond accumulator (`FixedStep::advanceRoundedMicros`) so
+-1 ms OS jitter still yields exactly one tick per frame.

Native builds define `PIXELROOT32_DEBUG_MODE`; the scene then logs one `[FPS]`
line per second through `pixelroot32::core::logging` (real fps, frame spread,
long frames, update cost and the 0..5 tick histogram). Focused 1-1 playthrough
(Right+X+Jump): 60.0 fps each second, 15-19 ms intervals, `long>20ms=0`, all
frames in `ticks[1]`; before the change it was 53-58 fps with 16-24 long
frames per second and ticks split roughly 16/14/23 across 0/1/2. The `bench`
env undefines the debug flag (`-UPIXELROOT32_DEBUG_MODE`) and its deterministic
fixed-frame results are unchanged.

## Performance (ESP32-oriented)

The scene is sized for the ESP32 target's RAM and CPU budget:

- **Blank-cell skip (tilemap draw)**: the exported scenes use tile index 1 for
  empty cells and the maps are mostly sky/black. `SuperPixelrootScene::init()`
  builds a `tileVisibleMask` (792 bytes for the 211×30 1-1 map, 1080 bytes for
  the 192×45 1-2 map) and hands it to the tilemap's `runtimeMask`, so
  `drawTileMap` skips the blank cells before the 16×16 pixel loop. Tilemap draw
  cost dropped 57-66% in the bench (`tilemap` section: 146-158 us -> 47-68 us
  on the desktop proxy; 58-124 us on the larger 1-2 rooms).
- **No temporary layer copy (RAM)**: `buildTileBodies` sweeps the block table
  directly while merging (the old 3165-byte `filterLayer` buffer is gone).
- **Merged 2D tile bodies (entities/RAM/heap)**: solid cells are covered by
  greedy 2D rectangles instead of per-row runs (1-1 overworld 62 -> 57 bodies,
  bonus 28 -> 7; 1-2 underground 69 bodies, coin room 18, start 8, end 18).
  Broken bricks are excluded from the sweep and rebuilt on `blockRevision`, so
  every brick is solid until broken without a per-brick body. Overworld
  entities 106 -> 87; 1-2 underground 74 entities (69 bodies + 4 platform
  actors + player).
- **Right-sized engine capacities (`lib/platformio.ini`)**: `MAX_ENTITIES` and
  `PHYSICS_MAX_ENTITIES` 640 -> 128, `PHYSICS_MAX_CONTACTS` 256 -> 32,
  `PHYSICS_MAX_PAIRS` 256 -> 32, `PHYSICS_MAX_CANDIDATES_PER_BODY` 128 -> 32,
  spatial-grid cells 32/16 -> 8/4 (the scene never runs
  `CollisionSystem::update()`, so contacts and grid cells are unused). The
  multi-level `World` (blocks 320, coins 48, enemies 32, platforms 4, per-room
  objects) is 8,208 bytes; `sizeof(SuperPixelrootScene)` is 19,752 bytes on the
  64-bit desktop build (32-bit ESP32 smaller still).

Bench results (fixed 60 Hz frames, desktop proxy, 240×240 canvas): update
4-16 us, draw 119-160 us, frame 143-175 us, zero frames over 16.7 ms in every
scenario (1-1 and 1-2; `w12` and `underground` run at update 13-16 us, draw
150-158 us, max frame 222-301 us). The optimization pass was compared at
256×240 (idle frame pixel-identical, every scenario same end state); after
moving the canvas to 240×240, `idle`/`runjump`/`full` still end in the same
state (positions, score, coins). With the SMB1 enemy activation rule (screen
right edge + 48 px, pairs at the screen edge) `walk` now meets the first Goomba
at 299.89/259.25 (death slide) and `bonus` exits to the overworld with score
2400 and 11 coins under the SMB1 hurtboxes (was 296.89/268.24 and 2000/10
before them). `star` and `fireworks`
are the 1-1 fidelity scenarios (see Verification). The `--realtime --window` mode
mimics the stock `Engine::run` vsync loop for comparison; the game work itself
stays under 0.5 ms, so the vsync spikes it reports come from the OS window
compositor, not the game loop (the native simulator now uses its own 60 Hz
paced loop; see Native frame pacing).

Not addressed (needs the ESP32 board/driver): the full-frame SPI present is
the ESP32 FPS ceiling (`PIXELROOT32_ENABLE_DIRTY_REGIONS` /
`PIXELROOT32_ENABLE_PARTIAL_PRESENT` are off, and partial present refuses
frames that draw a `LayerType::Static` layer, which this scene does).

## Gameplay

World 1-1 with the original layout and contents (mariowiki + SMB1
disassembly): grounds, six pipes (2/3/4/4/2/2), three pits (2/3/2 tiles), four
4-step stairs + one 8-step, flagpole at col 198 on its one-block base, 13 `?`
blocks (3 power-ups: left `?` of the first row at (21,9), the `?` past the
first pit (78,9), the high `?` of the triangle (109,5); 10 coin `?`s), 30
bricks: ten-coin brick at (94,9) and the star brick at (101,9) (second of the
two bricks at cols 100/101; item bricks turn into used blocks on the first hit
and never break), hidden 1-Up block at (64,8), 16 Goombas + one green Koopa
Troopa (singles at cols 22, 40, 80 & 82 on the high brick row, Koopa at 107;
six Goomba pairs keyed at cols 54, 100, 117, 127, 131, 177 that spawn at the
screen's right edge 24 px apart; every enemy spawns when screen right + 48 px
reaches its column), Starman (bounces, 720-tick invincibility, star music,
palette flash, kills enemies on contact, `1000` popup), mushroom / fire
flower / 1-Up, Goomba stomp, Koopa shell (stomp, kick, shell slides and kills
enemies / breaks bricks), fireballs, pipes, the underground bonus room with 19
coins, 39 breakable bricks and its return pipe, flagpole slide, walk-to-castle
course clear with time bonus and fireworks (timer last digit 1, 3 or 6 fires
that many bursts at 500 points each), 100-coin extra life, death and lives,
`COURSE CLEAR!` / `GAME OVER` overlays, HUD (`MARIO`, score, coins, `WORLD 1-1`,
`TIME`, lives) and the NES-style sound profile (`Nes`).

Interactive pipes: the 1-1 down pipe at (57,9) and the bonus-room exit mouth
are in the scene's `foreground` layer, drawn after the actors, so the hero's
body is clipped behind the pipe art while he sinks or walks in; the other
pipes (including the overworld return pipe) stay `background`-only.

World 1-2 (underground) continues from 1-1 after `COURSE CLEAR!` + Start,
keeping score, coins, lives and power form:

- Start overworld is the SMB1 pipe-intro area: an autonomous animation. On
  level start the hero walks right on his own into the horizontal pipe mouth
  (player input — Left, Jump, Run — is ignored), slides into the mouth behind
  the rim and the warp drops into the underground room; control returns in
  the underground. This replays after a death restart of 1-2.
- Underground: 192 tiles wide, ceiling and brick/hard-block structures, 5
  question blocks at cols 10..14 row 9 (the first, (10,9), is the power-up and
  the other four hold coins), 225 breakable bricks (ceiling, left wall and
  right wall bricks stay terrain) including the SMB1 item bricks: ten-coin
  bricks at (29,8) and (73,8), power-up bricks at (69,8) and (150,8), star
  brick at (46,7) and the 1-Up brick in the ceiling row at (89,2); item bricks
  become used blocks on the first hit and never break. 17 coins, pipes B /
  tall deco pipe / C / D, and four 4-tile-wide vertical moving platforms
  (cols 139..142 going down, 154..157 going up, range rows 1..13,
  0.5 px/frame, wrapping at the ends). Mario rides them through the engine's
  `KinematicActor` floor velocity.
- SMB1 1-2 enemy table (14 Goombas, 3 green Koopas, 1 red Koopa, 4 Piranha
  Plants): singles (16,13), (17,12) falling onto the floor, (29,13),
  green Koopa (59,13), (62,13), (64,13), (73,5) on the high bricks, (113,13),
  red Koopa (146,13); groups that spawn at the screen's right edge 24 px
  apart when screen right + 48 px reaches the key column: 2 green Koopas
  (col 47, floor), 2 Goombas (col 79, feet row 9), 3 Goombas (col 102,
  floor), 2 Goombas (col 138, feet row 9); end room pair of Goombas keyed at
  local col 1. Red Koopa Troopas turn around at ledges instead of walking
  off (green Koopas and Goombas still fall). Piranha Plants sit on pipes
  (103, top 10), (109, top 9), (115, top 11) and end room pipe (3, top 11):
  they stay hidden, rise 1 px/tick to 24 px, wait, then sink; they never
  emerge while the hero stands on/over the pipe, cannot be stomped, hurt on
  contact and die to a fireball or Starman.
- Big Mario crouch-slide (SMB style): holding Down while big crouches to a
  15 px collision height (same as small); a run keeps its momentum and coasts under the
  2-tile brick overhang at cols 54..55 (`kCrouchSlideDecel`, ~4 tiles of slide
  from full run), and holding a direction crawls at `kMaxCrawlSpeed` (0.75
  px/frame) so a low gap can never trap him. Releasing Down under a one-tile
  ceiling keeps him crouched until there is headroom to stand (`canStandTall`).
- Pipe B (stand on it, press Down) enters the 16×15 coin room (17 coins: 9
  bottom row + 8 middle row, and a ten-coin brick at local (12,9)); its
  right-hand exit pipe emerges on pipe C in the underground. Pipe D's mouth
  (walk right along the brick platform) warps to the End overworld: pipe D,
  hard-block staircase, flagpole and castle. The warp-zone area at the right
  end shows `WELCOME TO WARP ZONE!` with pipes 4/3/2 and their digits; those
  three pipes are geometry only (no worlds to warp to yet).
- Foreground pipe layer: the start pipe A mouth, underground pipe B, the tall
  pipe at (109,9), pipe C, the pipe D mouth, the coin-room exit mouth and the
  end-room pipe D are in the scene's `foreground` layer, drawn after the actors,
  so the hero entering the side pipes and the four Piranha Plants rising/sinking
  are clipped behind the pipe art; the warp-zone pipes and other decorative
  pipes stay `background`-only.
- Clearing 1-2 advances to World 1-3 behind the `WORLD 1-3` card (hero form kept);
  clearing 1-3 advances to World 1-4 behind the `WORLD 1-4` card (hero form
  kept); clearing 1-4 returns to the title. Death restarts the current level
  from its start room / checkpoint. HUD shows `WORLD 1-2`, `WORLD 1-3` or
  `WORLD 1-4`.

## World 1-3 (164x15 athletic sky level, MarioWiki NES map + SMB1 L_GroundArea7)

- Map: `_ref/NES - Super Mario Bros - Stages - World 1-3.png` (MarioWiki NES
  map, 2624x240 = 164x15 tiles) decoded by `_ref/tools/gen_tilemap_1_3.py` into
  the `level_1_3` ToolSuite scene (one 164x15 room) and `level_data.h`
  namespace `level_1_3`; HUD glyphs, the `CHECK POINT` label and enemy/lift
  sprites are stripped from the tilemap. Flat style: green-topped maroon-shaft
  islands, existing ground/hard-block/`?`/coin/cloud/castle/flagpole art. Only
  the green island top row is solid; the maroon shafts are background art, so
  the hero passes in front of them to reach the islands below.
- Layout: start ground cols 0..15 rows 13..14, end ground cols 129..163 rows
  13..14, 17 island tops (row: cols): 4:40..46, 5:26..30, 5:60..63, 6:76..81,
  7:104..111, 8:35..39, 9:24..31, 9:70..72, 9:116..119, 9:122..125, 11:98..101,
  12:18..21, 12:32..34, 13:50..53, 13:59..63, 13:65..69, 13:113..115; 37-tile
  hard-block pyramid (cols 138..152 rows 5..12); flagpole col 152 rows 2..12;
  start castle cols 0..4 rows 8..12; end castle cols 155..163 rows 2..12.
- Objects: one power-up `?` block at (59,10) (`BlockKind::QuestionPower`, no
  bricks/hidden blocks/warps); 23 coins at the MarioWiki/SMB1 positions
  (37,2),(38,2),(27..29,4),(60..63,4),(93,94,4),(97,98,4),(85,86,5),(120,121,5),
  (50,51,6),(33,11),(113..115,12). Spawn col 6 on the start ground.
- Enemies (SMB1 `E_GroundArea7`; 3 Goombas, 3 red Koopas, 2 red Paratroopas):
  Goombas (44,4),(46,4) on the tall island and (80,5) one tile above its island;
  red Koopas (30,5),(110,7),(133,13); red Paratroopas (74,5),(114,6). The
  hard-mode-only `$17` frenzy entries are not loaded.
- Moving platforms: vertical lift A at col 55 (3 tiles wide, starts row 6,
  rows 1..13 wrap, moves down) and horizontal lifts B/C/D at cols 86/94/131
  (row 8/9/6, 3 tiles wide, constant 0.5 px/tick, `Horizontal` wrap over the
  3-tile window `x-3..x`, moving left) -- the SMB1 `XMovingPlatform` 52.5 px
  left/right sweep approximated by the port's wrap model; drawn by the scene.
- Checkpoint: `checkpointX = 65` (SMB1 page 4; the island under the `CHECK
  POINT` label, because col 64 is a one-tile gap). `flagRoom=0`,
  `flagpoleX=152`, `flagpoleTopY=2`, `flagpoleBaseY=12`, `castleX=157` (door
  centre col 159), `castleY=8`. Time limit 300 s (`LevelDef::timeLimit`).
  Music: Overworld theme, Athletic sky backdrop.

## World 1-4 (160x15 castle level, MarioWiki NES map + SMB1 L_CastleArea1 / E_CastleArea1)

- Map: `_ref/NES - Super Mario Bros - Stages - World 1-4.png` (MarioWiki NES
  map, 2560x240 = 160x15 tiles) decoded by `_ref/tools/gen_tilemap_1_4.py` into
  the `level_1_4` ToolSuite scene (one 160x15 room) and `level_data.h`
  namespace `level_1_4`; HUD glyphs, fire-bar flames, hidden-block dashes, the
  lift, bridge, axe/chain, Bowser, Toad and lava are stripped from the tilemap
  (the scene draws them). Flat style reuses the shared tileset by content:
  gray castle bricks -> the flat gray `castle_brick_tile()` (index 71, gray
  mid `#868686` faces on cloud-gray `#4D4C4C` mortar, appended once after
  1-3 and shared with 2-4; overworld bricks stay maroon/crimson), brown
  EmptyBlocks -> `hard_block_tile()` (kept maroon/crimson as the flat special
  block), `?` -> `question_tile()`.
- Layout: ceiling row 2 full width; start stairs rows 7..9 (cols 0..2, 0..3,
  0..4); floors rows 10..12 cols 0..12, 15..25, pillar 29..31, raised corridor
  35..103, pillars 116..119, 123..127 and 141..143; base rows 13..14 cols 0..12,
  15..25, 29..31, 35..127 and 141..159; hanging columns at cols 80 and 88 (brick
  rows 3..4, hard block row 4). Spawn col 2 on the start stairs. No flagpole
  (`flagRoom=-1`), no checkpoint (`checkpointX=-1`; SMB1 halfway page is 0).
- Blocks: one power-up `?` at (30,6) (`BlockKind::QuestionPower`); 11 SMB1
  EmptyBlocks are permanent hard terrain at (23,6), (30,10), (37,6), (49,6),
  (60,6), (67,6), (76,9), (80,4), (84,9), (88,4), (92,9); six hidden coin blocks
  at (106,9), (107,5), (109,9), (110,5), (112,9), (113,5)
  (`BlockKind::HiddenCoin`: invisible and solid from the start, first bump gives
  one coin / 200 points / `Sfx::Coin` and turns into a used block).
- Hazards: four lava pools (room 0): (13,12,2x3), (26,13,3x2), (32,13,3x2),
  (128,13,13x2) (top row kills like a pit); seven short (6 balls) slow fire
  bars: ccw at (30,10), (49,6), (60,6), (67,6), (76,9), (84,9) and cw at
  (88,4) -- the hard-mode-only bars at (23,6), (37,6), (80,4), (92,9) and
  Podoboos at (27,11), (33,11) are not loaded (same convention as 1-3).
- Standalone Bowser's Flame stream (SMB1 `E_CastleArea1` enemy object `$15` at
  col 104): once the screen right edge + 48 px reaches col 104 (camera ~col 86)
  and until Bowser is on screen, flames spawn 32 px past the right edge at one
  of `FlameYPosData` {144,128,112,144} (deterministic cycle) with no vertical
  drift, paced by `FlameTimerData` {0xbf,0x40,0xbf,0xbf,0xbf,0x40,0x40,0xbf} +
  0x20 ticks (Hard Mode -0x10). The stream stops when Bowser wakes.
- Moving lift: one 2-tile horizontal lift above the bridge (col 138, row 6,
  window `[135..138]`, starts left at 0.5 px/tick, SMB1 `InitHoriPlatform $28`).
- Boss room: single room 0, `world=1` (fake Bowser, Little Goomba), Bowser at
  col 135 feet row 10 on the 13-tile bridge cols 128..140 row 10 over the lava,
  axe at (141,8) on the pillar (cols 141..143 rows 9..12), chain decorative.
  Bowser sleeps (no patrol, jump, breath or contact) until the screen right edge
  + 48 px reaches his column (camera ~col 117), then behaves as the existing
  boss. Touching the axe collapses the bridge one tile every 4 ticks from the
  right end, drops Bowser into the lava, then the retainer message (`THANK YOU
  MARIO!`, `BUT OUR PRINCESS IS IN`, `ANOTHER CASTLE!`, 48 ticks each) returns
  to the title resetting lives/score/coins (the session Hard Mode unlock /
  world select state is kept). Castle theme/BGM, 300-second time limit.

## World 2-1 (309x15 SMB1 map: main 213x15 + Coin Heaven 80x15 + underground 16x15)

- Map: `_ref/NES - Super Mario Bros - Stages - World 2-1.png` (SMB1
  `L_GroundArea9`/`E_GroundArea9` main, `L_GroundArea12` Coin Heaven,
  `L_UndergroundArea3` page 0 bonus) decoded by `_ref/tools/gen_tilemap_2_1.py`
  into the `level_2_1` scene (213x30: room 0 main at (0,0) 213x15, room 1 cloud
  at (0,15) 80x15, room 2 underground at (80,15) 16x15) and by
  `gen_level_data.py` into `level_data::level_2_1`. The shared tileset gains
  only six flat 2-1 tiles appended after 1-4: fence, tall-tree crown top/bottom,
  short-tree crown, tree trunk and cloud block (used by Coin Heaven's floor);
  the 1-1..1-4 exports stay byte-identical.
- Main room (room 0, Overworld, 400 s): ground rows 13..14 except holes
  cols 92..95, 106..108, 139..141 and 152..153; background scenery trees and
  fences (3-page block, flat tree/fence/cloud art); tall start castle cols 0..4
  rows 2..12 and end castle cols 204..208 rows 8..12 (decorative/non-solid
  brick-art cells); flagpole col 200 (ball row 2, pole rows 4..11, solid hard
  base block at row 12); staircase cols 20..24 heights 1..5; hard-block columns
  col 34 rows 9..12, col 35 rows 11..12, col 154 rows 10..12 and cols 190..191
  rows 3..12; eight 2-tile vertical pipes at (46,9 h4), (74,9 h4), (103,9 h4
  warp), (115,11 h2 return), (122,9 h4), (126,10 h3), (130,8 h5), (176,10 h3)
  with a Piranha Plant on each; jumping board at (188,11)
  (`TrampolineDef`, scene-drawn, cells blank/non-solid in the tilemap); spawn
  col 2, checkpoint page 6 (`checkpointX = 96`), `coinHeavenRoom = 1`,
  `coinHeavenExitX = 160`.
- Blocks/solids: 33 bricks (27 plain; item bricks: power-up at (16,9), (125,5)
  and (172,5), Starman at (69,5), beanstalk at (83,5), ten-coin at (161,9)),
  18 `?` blocks (17 coin + the power-up `?` at (53,9)), 2 hidden coin blocks at
  (28,9) and (186,5), and the hidden 1-Up block at (28,5).
- Enemies (33 entries in room 0): 16 Goombas (singles at (24,7), (103,9),
  (116,11), (120,13); pairs keyed at cols 45, 62 and 165; triples at cols 71
  and 90, all row 13), 6 green Koopas ((32,13), (33,13), (55,9), (66,13),
  (137,13), (185,13)), 3 green Paratroopas ((151,13), (169,13), (171,13)) and
  the 8 Piranha Plants on the pipe tops. `World::kMaxEnemies` raised 24 -> 36
  and `World::kMaxCoins` 48 -> 64 (60 coins: 41 cloud + 19 underground).
- Warps: main pipe (103,9) `DownOnPipe` drops into the underground bonus
  (room 2) at col 2; the underground exit mouth (local col 13, rows 11..12)
  `RightIntoMouth` emerges standing on the main return pipe (cols 115..116,
  top row 11; SMB1 world-2 bonus entry `$2e $28 $27` lands on page 7 = col 112
  + pipe offset); the beanstalk at (83,5) `VineTop` enters Coin Heaven (room 1)
  at col 2.
- Coin Heaven (room 1, Athletic, exported sub-room that scrolls): cloud floor
  row 13 cols 0..3 and 5..61 only (hole col 4; SMB1 alter at col 61 clears
  cols 62..79 for the exit), 41 coins (row 6 cols 15..30, row 4 cols 32..34,
  row 5 cols 36..51, row 4 cols 53..55, row 12 cols 69..71) and the SMB1
  `RightPlatform` `$2a` cloud lift at col 16 row 10, 3 tiles wide
  (`PlatformKind::Right`: motionless until stood on, then 1 px/tick right
  carrying the rider, stops at `maxX` 80 tiles without wrapping). `updateCamera`
  fixes the camera only for sub-rooms no wider than 16 tiles, so the 80-column
  cloud room scrolls. Falling below y > 256 uses `coinHeavenExitX = 160`:
  back in the main room at col 160 + 40 px, camera at col 160.
- Underground bonus (room 2, Underground, fixed camera): 39 breakable bricks
  (left wall col 0 rows 2..12, ceiling row 2 cols 4..10, block rows 10..12
  cols 4..10) and 19 coins (row 5 cols 5..9, row 7 cols 4..10, row 9
  cols 4..10); exit pipe cols 13..15 rows 11..12 with the solid vertical shaft
  col 15 rows 2..12.
- Flow: clearing 1-4 after the retainer message advances to World 2-1 behind
  the `WORLD 2-1` card keeping the hero's power form; clearing 2-1 advances to
  World 2-2 behind the `WORLD 2-2` card; clearing 2-2 advances to World 2-3
  behind the `WORLD 2-3` card; clearing 2-3 advances to World 2-4 behind the
  `WORLD 2-4` card; clearing 2-4 (the last implemented level) returns to the
  title resetting lives/score/coins, session Hard Mode / world
  selection kept). Selecting world 2 on the title starts at 2-1;
  Game Over in 2-1 saves 2-1 as the continue target. Scenes with SMB1's
  `RightPlatform` use the new `PlatformKind::Right`.

## World 2-2 (240x15 SMB1 map: intro 16x15 + water 192x15 + ending 32x15)

- Map: `_ref/NES - Super Mario Bros - Stages - World 2-2.png` (MarioWiki map:
  start intro 16 columns, underwater `L_WaterArea2`/`E_WaterArea2` 192 columns,
  ending 1-1 cols 176..207 = SMB1 area `$25` page 11 32 columns) decoded by
  `_ref/tools/gen_tilemap_2_2.py` into the `level_2_2` scene (192x30: room 0
  start at (0,15) 16x15, room 1 water at (0,0) 192x15, room 2 ending at
  (16,15) 32x15) and by `gen_level_data.py` into `level_data::level_2_2`. The
  shared tileset gains only three flat tiles appended after 2-1:
  `water_wave` (non-solid white wave crest on the water surface row 2),
  `water_block` (solid green rock) and `coral` (solid red coral); the exit
  water pipe reuses the shared horizontal mouth art (indices 50/55, owner
  feedback), and the old wide castle doorway tiles and old vertical pipe art
  were retired from the shared tileset (82 cells). The owner's ToolSuite
  visual edits to 1-1/1-2/2-2 are encoded in the generators and preserved.
- Start intro (room 0, Overworld): same pipe-intro layout as 1-2 (decorative
  castle cols 0..4, side pipe cols 10..13 rows 9..12, `autoIntro` walks the
  hero right into the pipe mouth local col 10 rows 11..12) -> room 1
  `DropFromTop` col 2. Spawn col 6, 400-second timer.
- Water room (room 1, Underwater, 400 s): terrain control 1 (green floor rows
  13..14) with the SMB1 alters after their columns: col 77 -> ceiling rows
  2..4 + floor rows 10..14 (cols 78..79), col 79 -> back to 1, col 187 ->
  ceiling rows 2..5 + row 9 + floor rows 10..14 (cols 188..189), col 189 ->
  solid cols 190..191 rows 2..14. Three `hole_empty` pits clear rows 10..14 at
  cols 66..70, 131..139 and 157..163. 11 solid red coral columns (x11 rows
  10..12, x33 rows 8..12, x42 rows 7..8, x50 rows 9..12, x83 rows 3..4,
  x89 rows 10..12, x102 rows 5..8, x120 rows 9..12, x147 rows 11..12,
  x149 rows 10..12, x173 rows 3..4) and solid green `water_block` runs:
  (18,9,w3), (42,9,w2), (82,5,w3), (102,9,w2), (115,8,w2), (132,4,w8),
  (157,5,w2), (162,5,w2), (172,5,w5), (172,9,w5), (180,5,w4), (180,9,w4),
  (185,12,w1) plus vertical columns x64 rows10..12, x65 rows8..12, x71
  rows8..12, x72 rows10..12, x129 rows9..12, x130 rows11..12, x131 rows2..4,
  x140 rows11..12, x141 rows9..12, x156 rows5..12, x164 rows5..12, x186
  rows11..12 and x187 rows10..12. 28 coins across the 11 SMB1 row_coins
  objects; horizontal exit water pipe (shared horizontal mouth facing left,
  1 tile wide x 2 tall) at local col 189 rows 7..8 (`RightIntoMouth`) ->
  room 2 `EmergeStanding` on the pipe (toX 4, feet row 11). Checkpoint page 5
  (`checkpointX = 80`).
- Enemies/currents: 6 Bloopers at local (22,13), (46,11), (55,12), (83,10),
  (94,5), (105,13) (the 7th non-hard SMB1 entry at (71,8) sits inside the
  x71 green column and never spawns; hard-mode `$4x` entries skipped, like
  earlier levels); 1 Piranha Plant on the ending room's exit pipe at (room 2,
  x=3, top row 11); three whirlpool currents from the holes: `CurrentDef
  {1, 65, 6}`, `{1, 130, 10}`, `{1, 156, 8}`. Water Cheep-cheep frenzy
  (SMB1 `BulletBillCheepCheep`): once the water camera reaches col 80 and
  before col 192, a swimming Cheep-cheep spawns every 32 ticks at
  `cameraX + 240 + 32` px, alternating gray/red (deterministic stand-in for
  the LFSR pick), Y from `Enemy17YPosData` (`$40,$30,$90,$50,$20,$60,$a0,$70`
  + 8 px) cycled in table order, capped at 3 active (`kMaxEnemies` kept).
- Ending (room 2, Overworld sub-room, 1-1 cols 176..207): ground rows 13..14,
  arrival pipe cols 3..4 rows 11..12 with the Piranha Plant, staircase local
  cols 7..13, flagpole local col 22 (base solid at row 12), castle local
  cols 26..30, hill/cloud decorative. Sub-room so a death in the ending room
  returns to the water checkpoint. Flagpole clear + Start returns to the title
  (run reset, session Hard Mode unlock / world selection kept). The viewer
  foreground layer holds the start intro pipe, the water pipe and the end-room
  pipe cells.

## World 2-3 (237x15 athletic sky level, MarioWiki NES map + SMB1 L_GroundArea8)

- Map: `_ref/NES - Super Mario Bros - Stages - World 2-3.png` (237x15,
  one room) and SMB1 `L_GroundArea8` / `E_GroundArea8` (area `$27`, header
  `$90 $11`: TerrainControl 1, BackgroundScenery 1 clouds, 300-second timer)
  decoded by `_ref/tools/gen_tilemap_2_3.py` into scene `level_2_3` and by
  `gen_level_data.py` into `level_data::level_2_3`. The shared tileset reuses
  cloud, ground, hard-block, `?`, coin, 1-3 tree-ledge top/shaft, flagpole
  and castle art, and appends only two flat tiles after 2-2: `bridge_rail`
  (non-solid green posts/rail, SMB1 `$0b`) and `bridge_deck` (solid maroon
  deck with crimson strips/planks, SMB1 `$63`). Scene `level_2_3` has no
  foreground layer; scene width support in the adapter is now 237 (was 213).
- Terrain/objects: start ground cols 0..6 and end ground cols 207..236 (rows
  13..14), open sky cols 7..206 between the col 6 and col 206 `alter`s; SMB1
  cloud scenery painted as flat two-row clouds (page mod 3) underneath. Three
  tree ledges (x8 len 8, x112 len 8, x192 len 13): solid green top row 13,
  non-solid brown shaft row 14 under the middle columns. Thirteen bridges
  (non-solid rail row above the solid deck row one tile below): `bridge_high`
  x100 len 5 (rail row 8/deck 9); `bridge_mid` x15 len16, x32 len15, x48
  len16, x69 len10, x85 len10, x122 len3, x128 len15, x160 len8, x171 len2,
  x175 len2, x179 len2, x184 len9 (rail 9/deck 10); `bridge_low` x147 len8
  (rail 11/deck 12). Hard-block pillars/steps: cols x13/x14 rows 10..12,
  x31, x47, x63, x68, x79, x84, x95, x127, x143, x159, x168, x183 rows
  10..14, x99/x105 rows 9..14, x146/x155 rows 12..14, x193/x194 rows
  10..11, x195 row 11, row 193..196 row 12; 9-step staircase x208..216
  (heights 1..9). Start short castle x0 (cols 0..4 rows 8..12), end tall
  castle x230 (cols 230..234 rows 2..12), both decorative non-solid;
  flagpole x225 (ball row 2, flag row 3, pole rows 4..11, solid hard-block
  base at row 12). Spawn col 2 feet row 13; checkpoint page 7 col 112 =
  left edge of the second tree ledge (`checkpointX = 112`).
- Objects/enemies: one power-up `?` block at (102,5); 35 open coins from 13
  SMB1 `row_coins` objects: row 5 cols 36..39, row 6 col 56, row 5 col 57,
  row 6 col 58, row 5 col 59, row 5 col 72, row 4 cols 73..74, row 5 col 75,
  row 5 cols 97..99, row 5 cols 108..110, row 5 cols 133..138, row 8 cols
  149..152, row 6 cols 173..178. `E_GroundArea8` contains only Hard-Mode-only
  `$4x` entries, so normal 2-3 has **zero placed enemies** (same convention as
  earlier levels; hard-mode-only entries are not modeled).
- Airborne Cheep-cheep frenzy (MarioWiki: endlessly spawned red Cheep-cheeps
  until the stone steps; SMB1 `$14` FlyCheepCheepFrenzy at cols 26/137,
  `$18` Stop_Frenzy at col 197): in room 0 while `cameraX` is in
  `[26*16, 197*16)`, spawn airborne `CheepRed` enemies from below the screen
  (`Y=$F8`, vy `-5`, gravity `0x0D/256`, max fall 5, X speed 1 px/tick, no
  tile collision), first spawn immediately when the camera reaches col 26,
  then cycling SMB1 `FlyCCTimerData` `{0x10,0x60,0x20,0x48}` and the 16
  `FlyCCXPositionData` offsets `{0x80,0x30,0x40,0x80,0x30,0x50,0x50,0x70,
  0x20,0x40,0x80,0xA0,0x70,0x40,0x90,0x68}` deterministically (alternating
  side, player-relative), capped at 3 active (4 in Hard Mode), slot reuse from
  Dead; past col 197 no new Cheeps spawn, and level/room re-entry resets the
  spawner. Cheeps despawn after falling below y > 260.
- Flow: clearing 2-3 (flagpole col 225) advances to World 2-4 behind the
  `WORLD 2-4` card keeping the hero's power form. The native/tool `--level`
  flag accepts `2-3`/`23`; viewer Enter cycles through 2-3 -> 2-4 -> 1-1.
- Owner tile edits: visual edits made in the ToolSuite editor are encoded in
  `gen_tilemap.py` and `gen_tilemap_2_2.py` (1-1 (63,27)=54; 1-2 (111,41)=37
  (111,42)=54; 2-2 (189,7)=50 (189,8)=55 (12,26)=37 (12,27)=37 on background
  and foreground, with per-cell solidity preserved where tile 37 is a repainted
  solid pipe cell); the 2-2 exit pipe now reuses the shared horizontal mouth
  art (indices 50/55), the custom ribbed water-pipe tiles are retired, and
  re-exported scenes 1-1..2-2 match the owner's `.pr32scene.bin` scenes.

## World 2-4 (160x15 castle level, MarioWiki NES map + SMB1 L_CastleArea3 / E_CastleArea3)

- Map: `_ref/NES - Super Mario Bros - Stages - World 2-4.png` (MarioWiki NES
  map, 2560x240 = 160x15 tiles) decoded by `_ref/tools/gen_tilemap_2_4.py` into
  scene `level_2_4` and by `gen_level_data.py` into `level_data::level_2_4`;
  cross-checked against SMB1 `L_CastleArea3` / `E_CastleArea3` (shared 2-4/5-4
  castle, area `$62`, header `$9b $07`: foreground 3 "castle over water"
  lava foreground, terrain control 7, background scenery 0, 300-second timer).
  One 160x15 Castle room, black backdrop, Castle BGM, no foreground layer.
  The shared tileset uses the flat gray `castle_brick` art (index 71, shared
  with 1-4), hard block (13), `?` (11) and coin (47), and appends one flat
  tile after 2-3: `rope` (index 83, non-solid 2 px white vertical line at
  x 7..8); tileset 84 cells. All owner ToolSuite visual edits and the earlier
  scenes are preserved: scenes 1-1..1-3 match the previous `.pr32scene.bin`
  scenes exactly, and 2-1..2-3 are visually identical (their appended tile
  indices shifted +1 after the new castle brick tile at 71; their generated
  cpp files stay byte-identical).
- Terrain: full castle shell decoded cell-for-cell from the reference sheet
  (0 diffs vs SMB1): 3-row ceiling (rows 2..4) across cols 0..15, 34..82,
  93..98 and 115..159 with hanging pieces, start stairs (cols 0..2 rows 7..9,
  floor rows 10..15 cols 0..15), first lava pool gap cols 16..31 with 2-tile
  brick stepping stones at cols 18..19 and 27..28 row 9, corridor floor rows 9
  and ceiling mass cols 34..82, hanging fire-bar block (55,5), wall blocks
  rows 10..12 at cols 80..83 and 92..98, black pit cols 84..91 rows 13..14
  (ForegroundScenery 0 via alter x83 `$40`, restored at x91 `$43`), coin
  chamber floor row 13 cols 92..108 with pillars at cols 108 and 111..112,
  shallow lava pits cols 109..110 and 113..114, bridge wall blocks at cols
  115..127 rows 10..12 and recessed floor row 13, boss bridge cols 128..140
  row 10 (blank in the tilemap, drawn by the scene) over the lava pool cols
  128..140 rows 13..14, axe pillar cols 141..143 rows 9..14 with hanging
  ledge rows 3..5, retainer floor brick at (153,13). Spawn col 2 feet row 7;
  no checkpoint/flagpole/castle.
- Objects: one power-up `?` block at (23,3) (the only block); 6 open-air coins
  from two SMB1 `row_coins` objects (cols 102..104 rows 8 and 12); 11 SMB1
  EmptyBlocks as permanent hard terrain (not block entries): (23,7), (43,13),
  (49,9), (55,5), (55,13), (61,9), (67,13), (73,9), (82,6), (92,10),
  (103,11); no hidden blocks, enemies or trampolines.
- Hazards: 4 lava pools `(16,13,16x2)`, `(109,13,2x2)`, `(113,13,2x2)`,
  `(128,13,13x2)` (top row kills like a pit); 2 Podoboos over the first pool at
  cols 16 and 30 (lava surface row 13); 6 short slow fire bars from
  `E_CastleArea3`: five `$1d` counter-clockwise at (49,9), (55,5), (61,9),
  (73,9), (82,6) and one `$1b` clockwise at (92,10). Hard-mode-only `$4x`/
  bit-`$40` entries are not loaded (same convention as 1-4): long fire bar at
  (23,9) raw row 7 on the map block, short bars at (43,13), (55,13), (67,13),
  (103,11) and Podoboos at cols 20, 109, 113, 131.
- Lifts: two small vertical lifts on the ropes at cols 86 and 89
  (`$2b` PlatLiftUp at (85,10) moving up, `$2c` PlatLiftDown at (88,10) moving
  down; 2 tiles / 32 px wide, wrap rows 1..13 at 0.5 px/tick) and one 2-tile
  horizontal lift above the bridge (`$28` InitHoriPlatform at (138,6), window
  `[135..138]`, starts left at 0.5 px/tick) — same wrap model as 1-3/1-4.
  `PlatformDef::xOffsetPx` (0 for every other lift) adds 8 px to the two
  vertical lifts (x = 85*16+8 and 88*16+8) so each 32 px platform is centred
  on its rope line (rope pixels 1383..1384 / 1431..1432, platform spans
  1368..1399 / 1416..1447), matching the NES map's rope-centred lifts.
- Boss room: single room 0, `world=2` (fake Bowser, Green Koopa; flames only,
  no hammers), Bowser at col 135 feet row 10 on the 13-tile bridge cols
  128..140 row 10 over the lava, axe at (141,8) on the pillar, retainer at
  col 153; standalone Bowser's Flame stream (`E_CastleArea3` `$15` at col 98):
  once the screen right edge + 48 px reaches col 98 (camera col 80) and until
  Bowser is on screen (camera col 117), flames spawn 32 px past the right edge
  at `FlameYPosData` {144,128,112,144} (deterministic cycle) with no vertical
  drift. Touching the axe collapses the bridge one tile every 4 ticks from
  the right, drops Bowser, plays the 3-line retainer message and returns to
  the title (run reset, session Hard Mode / world selection kept).
- Flow: clearing 2-3 advances to 2-4 behind the `WORLD 2-4` card keeping the
  hero's power form; the native/tool `--level` flag accepts `2-4`/`24`;
  viewer Enter cycles 2-3 -> 2-4 -> 1-1. Bench scenario `w24` stages the
  start room, first pool (Podoboos, `?` block), corridor fire bars, rope pit
  with both lifts, coin chamber, bridge wall, bridge Bowser + axe capture,
  bridge collapse, retainer message and title return.

## World 3-1 (210x30 scene: main 210x15 + Coin Heaven 96x15 + underground bonus 16x15)

- Map: `_ref/NES - Super Mario Bros - Stages - World 3-1.png` decoded by
  `_ref/tools/gen_tilemap_3_1.py` into scene `level_3_1` and by
  `gen_level_data.py` into `level_data::level_3_1`; cross-checked against
  SMB1 `L_GroundArea5`/`E_GroundArea5` (main), `L_GroundArea21` Coin Heaven
  (page 6) and the shared `L_UndergroundArea3` page 4 bonus room. Header
  `$52 $31`: terrain control 1, background scenery 3 (trees/fences), 400-second
  timer. Three Rooms: main `(0,0,210,15)` Overworld, Coin Heaven
  `(0,15,96,15)` Athletic sub-room rendered with the Night theme (black
  backdrop), underground bonus `(96,15,16,15)` Underground sub-room. No new
  tiles are appended; the scene reuses the 2-1 trees/fences/cloud floor/cloud
  blocks, 2-2 wave/crest water, 2-3 bridge rail/deck, pipe, hard block, `?`,
  coin, brick, flagpole and castle art.
- Terrain: ground rows 13..14 across cols 0..209 except the holes at cols
  45..47, 128..131, 142..143 and 177..179; water pools cols 77..84 and 86..87
  (non-solid rows 13..14, flat crest row 12); bridge over the first pool
  (non-solid rail row 8, solid deck row 9, cols 77..84); hard pillars col 85
  rows 9..12, col 88 rows 9..12, col 89 rows 11..12, col 174 rows 10..12,
  col 175 rows 7..12; staircases cols 73..76 (heights 1..4), cols 136..141
  (1..6) and cols 183..191 capped at 8 (cols 190,191 row 5); five vertical
  pipes at (32,10) h3, (38,9) h4 warp, (57,10) h3, (67,11) h2 and (103,9) h4
  (all in the foreground layer with the bonus exit pipe mouth); flagpole col
  200 (ball row 2, base row 12), tall start castle col 0, short end castle col
  204. Spawn col 2 feet row 13; checkpoint page 6 col 96.
- Blocks/coins: 89 block entries (54 in the main room): 6 coin `?` blocks at
  (16,9), (19,8), (113,5), (151,5), (156,5), (151,9) and 3 power `?` blocks at
  (22,8), (117,5), (156,9); 45 main bricks (42 plain + StarBrick (90,5) +
  VineBrick (131,5) + TenCoinBrick (167,9)); one hidden 1-Up block at (82,5)
  (not in the solid grid); 35 bonus-room bricks (34 plain + PowerBrick at
  (5,5)); no main-room open coins. 64 coins: 12 in the bonus room
  ((7,3),(8,3),(6,4)..(9,4),(6,6),(9,6),(5,7),(10,7),(4,8),(11,8)) and 52 in
  Coin Heaven (row 6 cols 15..30 and 34..49, row 5 cols 53..59 and 71..80, row
  11 cols 85..87). Jumping board at (126,11).
- Sub-rooms: Coin Heaven (room 1) is 96x15, solid cloud floor row 13 cols
  0..3 and 5..82 (hole at col 4, no row 14), 12 solid cloud blocks at (32,8),
  (51,7), (51,8), (61,7), (61,8), (67,6), (68,6), (71,6), (73,6), (75,6),
  (77,6), (79,6), the room-1 RightPlatform `$2a` at (16,10) (3 tiles, 1
  px/tick, stops at col 96), no enemies. Underground bonus (room 2) is 16x15,
  floor rows 13..14, wall col 0 rows 2..12, 35 bricks + 12 coins in the SMB1
  brick cluster layout, exit pipe cells local cols 13..15 rows 11..12 with
  shaft col 15 rows 2..10.
- Enemies: 33 entries in the main room: 14 Goombas (singles 37,139,140; group
  triples at 56, 85 row 9, 157; pair at 97), 7 green Koopas (65, 101, 149,
  152, 170, 188, 191), 5 green Paratroopas (25, 28, 165, 168, 171), 2 Hammer
  Bros at (113,9) and (116,13), 5 Piranha Plants on pipes (32,10), (38,9),
  (57,10), (67,11), (103,9).
- Warps/flow: pipe (38,9) DownOnPipe -> bonus room 2 DropFromTop col 2; bonus
  exit (13,11) RightIntoMouth -> main room 0 EmergeStanding at col 68 feet row
  11; VineBrick (131,5) -> Coin Heaven room 1 DropFromTop col 2; falling off
  the Coin Heaven cloud returns to the main room at page 10 (col 160 + 40 px,
  `coinHeavenExitX=160`, `coinHeavenRoom=1`). Clearing 3-1 (flagpole col 200)
  advances to World 3-2 behind the `WORLD 3-2` card keeping the hero's power
  form; `--level 3-1`/`31`; viewer Enter cycles 2-4 -> 3-1 -> 3-2; bench `w31`
  stages start blocks, staircase+bridge, water pillar, brick rows + Hammer
  Bros, spring/vine, block columns, ten-coin brick + pillars, end staircase,
  flagpole/castle, then the bonus room and Coin Heaven.

## World 3-2 (219x15 night ground level, MarioWiki NES map + SMB1 L_GroundArea22)

- Map: `_ref/NES - Super Mario Bros - Stages - World 3-2.png` decoded by
  `_ref/tools/gen_tilemap_3_2.py` into scene `level_3_2` and by
  `gen_level_data.py` into `level_data::level_3_2`; SMB1 `L_GroundArea22` /
  `E_GroundArea22`, header `$96 $31`: 300-second timer, background scenery 3
  (trees/fences), background colour control 6 = black backdrop
  (`RoomTheme::Night`), Overworld BGM. One 219x15 room; no tiles appended.
- Terrain: ground rows 13..14 with 2-tile pits at cols 80..81, 123..124 and
  128..129; hard pillars (49,12), (60,10..12), (75,11..12), (79,11..12),
  (126,11..12); staircase cols 192..200 capped at 8 (cols 199,200 row 5);
  flagpole col 209 (ball row 2, base row 12); short start castle col 0 and
  short end castle col 213. Spawn col 2 feet row 13; checkpoint page 6
  col 96.
- Blocks/coins: 4 blocks — power `?` at (60,6), StarBrick (77,5), TenCoinBrick
  (77,9), plain brick (126,6); 7 coins at (55..57,9) and (168..171,6); one
  pipe at (169,10) h3 with a Piranha Plant; no hidden blocks or trampolines.
- Enemies (36 entries = `kMaxEnemies`): 15 Goombas (triples at 27, 74, 122,
  182, 191), 19 green Koopas (singles 17, 66, 78, 111, 134, 175; triples 36,
  143, 165; pairs 46, 153), 1 green Paratroopa at 92, 1 Piranha Plant at
  (169,10).
- Flow: flagpole col 209 -> `WORLD 3-3` card; `--level 3-2`/`32`; bench `w32`
  stages the stone post + `?` block, star/ten-coin bricks, the two pits +
  brick stack, the coins + Piranha pipe and the end staircase/flagpole/castle.

## World 3-3 (163x15 night athletic level, MarioWiki NES map + SMB1 L_GroundArea1)

- Map: `_ref/NES - Super Mario Bros - Stages - World 3-3.png` decoded by
  `_ref/tools/gen_tilemap_3_3.py` into scene `level_3_3` and by
  `gen_level_data.py` into `level_data::level_3_3`; SMB1 `L_GroundArea1` /
  `E_GroundArea1`, header `$94 $11`: 300-second timer, background scenery 1
  clouds, background colour control 4 = black backdrop (`RoomTheme::Night`),
  Overworld BGM. One 163x15 room. The shared tileset appends its last two
  flat tiles: `pulley_bar` (index 84, non-solid pulley bar line) and
  `pulley_wheel` (index 85, non-solid pulley wheel dot); tileset 86 cells.
- Terrain: start ground cols 0..15 and end ground cols 144..162 (rows
  13..14), open sky between; 20 tree ledges with a solid green cap row and
  non-solid tall shafts down to row 14: (18,10,5), (22,7,6), (30,13,3),
  (36,12,7), (43,9,4), (46,11,10), (47,7,6), (55,3,4), (65,7,3), (65,13,16),
  (69,7,3), (73,7,3), (77,4,3), (84,11,4), (97,9,3), (104,5,4), (107,11,5),
  (108,7,3), (116,13,3), (119,10,12); one power-up `?` block at (49,3); 22
  open coins; start short castle col 0, end tall castle col 156, flagpole col
  151 (ball row 2, base row 12). Spawn col 2 feet row 13; checkpoint page 4
  col 65.
- Lifts (11 = `kMaxPlatforms` 12): six `$28` horizontal lifts (3 tiles wide,
  3-tile left window, 0.5 px/tick, start left): (30,4), (33,8), (94,9),
  (96,5), (103,11), (132,6); one `$29` flimsy lift at (60,6) (3 tiles, falls
  once stood on); two `$24` balance pairs linked by platform index: A (81,6)
  <-> B (88,8) with travel rows 5..9, and A (136,5) <-> B (140,8) with travel
  rows 5..8. Pulley tiles at row 2 over cols 82..89 and 137..141; the scene
  draws the 2 px white vertical ropes dynamically in `drawPlatforms` from the
  pulley bar to each balance platform top (the rope tile 83 stays in the
  generator meta only).
- Enemies: 7 entries — Goomba (26,7), red Koopas (52,7), (54,11), (73,13),
  (124,10), (126,10), red Paratroopa (114,6). No hidden blocks.
- Flow: flagpole col 151 -> `WORLD 3-4` card; `--level 3-3`/`33`; bench `w33`
  stages the first ledge, high `?`-block ledge, long ledge + towers, the first
  pulley with the balance pair (hero rides the left platform), the high coin
  ledge, the right end of the Koopa ledge, the end-ground pulley/flagpole and
  the flagpole/castle view.

## World 3-4 (160x15 castle level, MarioWiki NES map + SMB1 L_CastleArea4 / E_CastleArea4)

- Map: `_ref/NES - Super Mario Bros - Stages - World 3-4.png` decoded by
  `_ref/tools/gen_tilemap_3_4.py` into scene `level_3_4` and by
  `gen_level_data.py` into `level_data::level_3_4`; SMB1 `L_CastleArea4` /
  `E_CastleArea4`, area `$63`, header `$9b $07`: 300-second timer, Castle
  room (black backdrop, Castle BGM), no foreground layer. One 160x15 room;
  734 brick cells; the reference sheet matches the SMB1 solid prediction
  exactly (0 diffs). The shared gray `castle_brick` tile (index 71) is reused;
  no tiles appended.
- Terrain/objects: 3-row brick ceiling rows 2..4; start stairs (cols 0..2 rows
  7..9); 4 opening pits (cols 16..17, 21..22, 26..27, 31..32 rows 13..14,
  blank non-lava); 6 lava pools rows 13..14 at cols 46..47, 88..89, 96..98,
  102..104, 108..110 and 128..140; 9 SMB1 EmptyBlocks as permanent hard
  terrain at (19,11), (24,11), (29,11), (54,5), (54,11), (64,5), (64,11),
  (80,5), (80,11); 3 `?` blocks at (42..44,9) with the middle one a power-up
  (outer two are coins); 3 open coins at (81..83,6); bridge wall blocks
  cols 53..55 / 63..65 / 79..81 row 12 and the long wall cols 118..127;
  bridge span cols 128..140 row 10 over the lava; axe pillar col 141 rows
  9..12 with the axe at (141,8); hanging ledge cols 142..143 rows 3..5;
  col-bricks cols 132..133 rows 3..5; retainer at col 153. Spawn col 2 feet
  row 7; no checkpoint/flagpole/castles.
- Hazards/lifts: 9 short slow fire bars: six `$1d` counter-clockwise at
  (19,11), (24,11), (29,11), (54,5), (64,5), (80,11) and three `$1b` clockwise
  at (54,11), (64,11), (80,5); 6 Podoboos at cols 16, 26 (over the opening
  pits) and 88, 97, 103, 109 (lava surface row 13); one 2-tile horizontal lift
  `$28` at (138,6) with window cols 135..138 (0.5 px/tick, starts left);
  standalone Bowser's Flame stream from col 103 (`flameSpawnX=103`).
- Boss/flow: boss room `world=3` (fake Bowser = Buzzy Beetle, `fakeKind=3`)
  at col 135 feet row 10 on the 13-tile bridge cols 128..140 row 10; axe at
  (141,8); retainer col 153. Touching the axe collapses the bridge, drops
  Bowser, plays the 3-line retainer message and returns to the title with the
  run reset (3-4 is the last implemented level); `--level 3-4`/`34`; bench
  `w34` stages the opening pits + fire bars, the `?` row + first lava pool,
  the double fire-bar pillars, the coins + pillar, the Podoboo platforms, the
  triple lava pools, the bridge wall, the bridge + Buzzy Bowser + axe and the
  axe grab/bridge collapse/retainer message/title return.

## World 4-1 (240x30 scene: main 240x15 + underground bonus 16x15)

- Map: `_ref/NES - Super Mario Bros - Stages - World 4-1.png` decoded by
  `_ref/tools/gen_tilemap_4_1.py` into scene `level_4_1` and by
  `gen_level_data.py` into `level_data::level_4_1`; SMB1 `L_GroundArea3` /
  `E_GroundArea3` main (header `$52 $21`: 400 s, foregound 2 castle wall) and
  `L_UndergroundArea3` page 6 bonus (header `$48 $01`). Rooms `(0,0,240,15)`
  Overworld and `(0,15,16,15)` Underground sub-room; no tiles appended.
- Main room: ground rows 13-14 except 6 holes (cols 32..33, 78..81, 149..150,
  174..176, 180..181, 190..191); hard pillars cols 103 and 189 rows 10..12;
  staircase cols 208..216 capped at 8; tall start castle col 0 and short end
  castle col 229; foreground wall cols 0..6 rows 7..12 (Alter2 at col 6; the
  start castle overwrites 0..4 leaving 5..6, drawn as `castle_batt` row 7 and
  `castle_wall` rows 8..12 in the background layer, non-solid); 4 pipes
  (21,10,h3), (116,9,h4), warp (132,9,h4), return (163,11,h2); flagpole col 225
  (ball row 2, base 12); spawn (2,13); checkpoint page 6 col 96. Blocks: 18
  coin `?` ((25,5),(64,5),(64,9),(66,5),(66,9), 90..93@9, 146..147@9,
  148..151@5, 151..153@9), 2 power `?` ((25,9),(148,9)), 2 plain bricks
  ((149,9),(150,9)), TenCoinBrick (220,9), hidden 1-Up (92,5); 16 main coins
  ((41..44 at rows 9/8/8/9), 105..108@6, 119..122@6, 135..138@6). 7 enemies:
  3 Lakitu at cols 14, 112, 193 (feet row 4) and 4 Piranha Plants on the
  pipes (21,10),(116,9),(132,9),(163,11).
- Bonus room: ceiling bricks row 2 cols 3..14, left wall col 0 rows 2..12,
  col 3 rows 9..11, row 9 cols 4..9, col 10 rows 9..11, exit pipe cols
  13..15 rows 11..12 + shaft col 15 rows 2..10; 35 plain bricks + PowerBrick
  (13,9); 18 coins (row 8 cols 3..10, row 12 cols 3..12).
- Warps/flow: pipe (132,9) DownOnPipe -> bonus DropFromTop col 2; bonus exit
  (13,11) RightIntoMouth -> main EmergeStanding col 164 feet row 11; flagpole
  clear -> `WORLD 4-2` card. `--level 4-1`/`41`; bench `w41`.

## World 4-2 (224x30 scene, five rooms)

- Map: `_ref/NES - Super Mario Bros - Stages - World 4-2.png` decoded by
  `_ref/tools/gen_tilemap_4_2.py` into scene `level_4_2` and by
  `gen_level_data.py` into `level_data::level_4_2`; SMB1 `L_GroundArea10`
  start intro, `L_UndergroundArea2`/`E_UndergroundArea2` main (header
  `$48 $0f`: 400 s), `L_GroundArea16` warp zone (header `$10 $51`, area
  style 1 mushroom ledges), `L_UndergroundArea3` page 8 bonus and the shared
  `L_GroundArea6` page 11 ending room. Rooms `(0,15,16,15)` Overworld start,
  `(0,0,224,15)` Underground main, `(16,15,64,15)` Athletic warp zone,
  `(80,15,16,15)` Underground bonus, `(96,15,32,15)` Overworld ending;
  `autoIntro` start, spawn (6,13); checkpoint page 6 col 96 in the main room.
  Appended tiles: `mushroom_cap_left/mid/right` (86..88, solid orange caps),
  `mushroom_stem_top/body` (89..90, non-solid skin), beanstalk `bean_top`,
  `bean_a`, `bean_b` (91..93, non-solid) -> tileset 94 cells.
- Main underground: floor tiles `floor_top/body/body_accent`; floor gaps
  cols 11..12, 15..16, 18..20, 57..62, 105..106, 109..110, 113..118,
  123..128, 144..145, 155..159, 183..184; staircases 152..154 (1..3) and
  173..176 (1..4); 10 pipes (deco 72, 78, 89, 107, 131, 138, 142, 180; warp
  84; exit 214); sideways exit pipe elbow at cols 185..190 rows 8..10 + shaft
  189..190 rows 2..7 over the raised floor row 10; 60 blocks = 7 `?` (six
  coin: (50,5),(51,5),(50,9),(51,9),(54,9),(56,9); power (55,9)) + 49 bricks
  (42 plain; PowerBrick (28,9),(120,5),(161,9); VineBrick (64,5); StarBrick
  (81,9); TenCoinBrick (43,4),(77,9)) + 4 hidden coin blocks (63,8),(64,7),
  (65,8),(66,9); 13 coins; 7 large vertical lifts (width 4, rows 1..13,
  0.5 px/tick, down at (58,5),(114,5),(114,12),(155,5),(155,12), up at
  (123,2),(123,9)); 23 enemies (Goomba triple at 46 feet row 9, 6 green
  Koopas (77, 103 pair, 137, 171 pair), 4 Buzzy (83, 88, 154, 179), 10
  Piranha on the pipes).
- Warp zone: ground rows 13-14 with hole col 4; 8 mushroom ledges (caps
  (12,9,3),(16,5,3),(18,11,3),(22,5,3),(22,11,5),(26,7,3),(30,4,5),(31,10,7),
  non-solid stems); staircase cols 40..48 capped at 8; row_solid row 4 cols
  48..59; wall cols 62..63 rows 2..12; 3 warp pipes (50,10,h3),(54,10,h3),
  (58,10,h3); beanstalk decor col 4 rows 7..14; 19 coins. Bonus room: 25 plain
  bricks + TenCoinBrick (14,7), ceiling row 2 cols 4..10, col 0 rows 2..12,
  10 coins, exit pipe cols 13..15 rows 11..12 + shaft col 15 rows 2..10.
  Ending room: arrival pipe cols 3..4 rows 11..12
  with one Piranha, staircase cols 6..13, flagpole col 22, castle col 26.
- Warps/flow (5): start mouth (10,11,2) RightIntoMouth -> main DropFromTop
  col 2; VineBrick (64,5) -> warp zone DropFromTop col 2; main pipe (84,10)
  DownOnPipe -> bonus DropFromTop col 2; bonus exit (13,11,2) RightIntoMouth
  -> main EmergeStanding col 186 feet row 10; main pipe (214,10) DownOnPipe
  -> ending EmergeStanding col 4 feet row 11. 42 coins (13 main + 19 warp
  zone + 10 bonus), 24 enemies with the ending Piranha. Ending flagpole ->
  `WORLD 4-3` card. `--level 4-2`/`42`; bench `w42`.

## World 4-3 (159x15 athletic mushroom level, MarioWiki NES map + SMB1 L_GroundArea13)

- Map: `_ref/NES - Super Mario Bros - Stages - World 4-3.png` decoded by
  `_ref/tools/gen_tilemap_4_3.py` into scene `level_4_3` and by
  `gen_level_data.py` into `level_data::level_4_3`; SMB1 `L_GroundArea13` /
  `E_GroundArea13`, header `$90 $51`: 300 s, Athletic theme, clouds; no tiles
  appended.
- Terrain/objects: ground rows 13-14 cols 0..14 and 141..158; 20 mushroom
  ledges with solid caps and non-solid stems: (16,13,5),(19,5,5),(23,9,7),
  (32,4,3),(36,12,7),(39,5,5),(44,9,3),(51,8,3),(65,13,5),(67,7,3),(70,3,3),
  (72,9,3),(74,5,5),(84,9,3),(99,11,3),(105,10,3),(113,9,5),(117,6,3),
  (121,13,7),(130,10,5); 4 pulleys row 2 (cols 49..56, 81..89, 92..97,
  103..109; `pulley_bar` 84 / `pulley_wheel` 85, non-solid) with scene-drawn
  ropes; 1 power `?` block (43,2); 27 coins; short start castle col 0, tall
  end castle cols 152..156, foreground wall cols 150..158 rows 7..12 (Alter2
  at col 149, castle overwrites 152..156), flagpole col 147 (ball row 2, base
  12); spawn (2,13); checkpoint page 4 col 65.
- Enemies/platforms: 6 enemies (5 RedKoopa at cols 28, 29, 39, 68, 78 feet
  rows 9, 9, 12, 13, 5; RedParatroopa (36,4)); 11 platforms: 4 linked Balance
  pairs (48,5)<->(55,8) rows 5..8, (80,5)<->(88,9), (91,5)<->(96,9),
  (102,5)<->(108,9) rows 5..9 and 3 vertical lifts (58,6),(62,4),(136,5)
  rows 1..13.
- Flow: flagpole clear -> `WORLD 4-4` card; `--level 4-3`/`43`; bench `w43`.

## World 4-4 (192x15 castle maze, MarioWiki NES map + SMB1 L_CastleArea2 / E_CastleArea2)

- Map: `_ref/NES - Super Mario Bros - Stages - World 4-4.png` decoded by
  `_ref/tools/gen_tilemap_4_4.py` into scene `level_4_4` and by
  `gen_level_data.py` into `level_data::level_4_4`; SMB1 `L_CastleArea2` /
  `E_CastleArea2`, area `$61`, header `$5b $07`: 400 s, Castle room/BGM, no
  foreground layer; reference sheet matches the SMB1 solid prediction exactly
  (0 diffs), 944 brick cells, shared gray `castle_brick` tile (71).
- Terrain/hazards: ceiling row 2; start stairs rows 7..9 cols 0..4; spawn
  (2,7); no checkpoint/flagpole/blocks/coins; 1 decorative pipe (40,10,h3)
  with an auto Piranha Plant; 5 lava pools rows 13-14 at 7..8, 11..12, 88..89,
  91..94 and 160..172; 4 short slow clockwise fire bars `$1b` at (53,6),
  (60,9), (115,6), (122,10); Bowser's Flame stream from col 132
  (`flameSpawnX=132`); 1 Podoboo col 165.
- Route: start stairs -> pits 7..8 / 11..12 via pillars 9..10 and block
  13..15 -> climb 13..15 to row 10 and 18..23 to row 6 -> plateau 44..74 row 6
  -> hanging pillar 77..79 -> ground 80..87 -> platform 90..94 row 10 ->
  tunnel rows 11..12 under the row-10 walkway cols 96..143 (end wall col 144
  rows 5..9) -> open 144..151 -> block 152..155 row 10 -> ground 156..157 ->
  block 158..159 row 10 -> bridge 160..172 -> axe 173 -> retainer 185.
- Loops: 2 SMB1 row-13 `$4b` objects (cols 76 and 140) -> `LevelDef::loops`
  (`LoopDef{room, triggerTileX, reqFeetRow, destTileX, destFeetRow}`): loop 1
  at col 74 requires feet row 6 on the plateau, fails back to the marker A
  block (col 14, feet row 10); loop 2 at col 142 requires feet row 13 on the
  tunnel floor, fails back to marker B ground (col 81, feet row 13).
  `World::handleLoops` runs after the camera update: pass = grounded with feet
  within 1.5 px of `reqFeetRow*16`; fail = teleport to the marker, rewind the
  camera, rebuild blocks/enemies/fire bars/Podoboos/boss and play `Sfx::Pipe`
  (SMB1 `ExecGameLoopback`); the trigger re-arms 8 px left of its column.
- Boss/flow: fake Bowser world 4 = Spiny at col 167 feet row 10 on the
  13-tile bridge cols 160..172 row 10; axe (173,8); retainer col 185.
  Touching the axe collapses the bridge, drops Bowser, plays the 3-line
  retainer message and returns to the title with the run reset (4-4 is the
  last implemented level); `--level 4-4`/`44`; bench `w44`.

## World 5-1 (208x30 scene: main 208x15 + underground bonus 16x15)

- Map: `_ref/NES - Super Mario Bros - Stages - World 5-1.png` decoded by
  `_ref/tools/gen_tilemap_5_1.py` into scene `level_5_1` and by
  `gen_level_data.py` into `level_data::level_5_1`; SMB1 `L_GroundArea11` /
  `E_GroundArea11` main (header `$52 $21`: 300 s, clouds/trees/fences, area
  style 2 Turtle Cannons) and `L_UndergroundArea3` page 8 bonus (shared with
  4-2). Rooms `(0,0,208,15)` Overworld and `(0,15,16,15)` Underground
  sub-room; no tiles appended.
- Main room: ground rows 13-14 except holes 49..50, 92..95, 114..115 and
  152..154; hard structures (row 89..93 @9 with column 89, column 116, column
  147, shelf 156..157 @9, staircase 182..186 heights 1..5, pillar 189..190
  rows 5..10, flagpole base 199,12); short start castle col 0 and short end
  castle 203..207; 4 pipes with Piranha Plants (44,10),(51,10),(156,7),
  (163,11); 3 Turtle Cannons (111,11,h2),(159,11,h2),(170,11,h2); flagpole
  col 199 (ball row 2, base 12); spawn (2,13); checkpoint 96. Blocks: 5 in the
  main room (bricks (90,5),(92,5),(149,9),(150,9); StarBrick (91,5)), no `?`
  blocks; hidden 1-Up (148,9); 0 main coins; 35 enemies (21 Goomba in seven
  triples keyed at cols 22, 33, 68, 79, 106, 124, 138; 6 green Koopas (16, 127,
  pairs at 44 and 147); 4 green Paratroopas (61,13),(87,13),(178,13),(182,9);
  4 Piranha on the four pipes).
- Bonus room: ceiling bricks row 2 cols 4..10, left wall col 0 rows 2..12,
  (4,6),(4,7), row 7 cols 5..9, col 10 rows 3..7, (11,6),(12,6) = 25 plain
  bricks + TenCoinBrick (14,7); 10 coins (rows 5-6 cols 5..9); exit pipe cols
  13..15 rows 11..12 + shaft col 15 rows 2..10; no enemies.
- Warps/flow: pipe (156,7) DownOnPipe -> bonus DropFromTop col 2; bonus exit
  (13,11) RightIntoMouth -> main EmergeStanding col 164 feet row 11; flagpole
  clear -> `WORLD 5-2` card. Foreground pipe layer (main 4 pipes + bonus
  exit). `--level 5-1`/`51`; bench `w51`.

## World 5-2 (213x30 scene, three rooms: main + water + Coin Heaven)

- Map: `_ref/NES - Super Mario Bros - Stages - World 5-2.png` decoded by
  `_ref/tools/gen_tilemap_5_2.py` into scene `level_5_2` and by
  `gen_level_data.py` into `level_data::level_5_2`; SMB1 `L_GroundArea18` /
  `E_GroundArea18` main (header `$55 $b1`: 400 s, trees/fences + clouds, Area
  style 2 cannons, BackgroundColorCtrl 5 day-snow), `L_WaterArea1` /
  `E_WaterArea1` water sub-room (64x15) and `L_GroundArea12` /
  `E_GroundArea12` Coin Heaven (80x15, shared with 2-1). Rooms
  `(0,0,213,15)` Overworld, `(0,15,64,15)` Underwater, `(64,15,80,15)`
  Athletic; spawn (2,13); checkpoint 96; flagpole col 200 (base 12); short end
  castle 204..208; no tiles appended. The main room ships as
  `RoomTheme::Overworld` (the SMB1 day-snow palette is not modeled).
- Main room: ground rows 13-14 except holes 26..28, 66..67, 92..95, 127..128,
  144..150, 170..172, 175..176, 185 and 188; staircases 12..15, 44..47,
  62..65, 183..184; hard rows/columns (16..18@9, columns 48, 49, 68..70, 129,
  186, 187, 189, 190, 191); 3 pipes with Piranhas (55,10) warp, (115,11)
  return, (173,11); 2 Turtle Cannons (17,7,h2),(107,11,h2); jumpspring
  trampoline (25,11). Blocks 55: 5 coin `?` (78..82@9); 43 plain bricks; item
  bricks PowerBrick (34,5),(142,11),(168,9), StarBrick (125,5), VineBrick
  (85,5), TenCoinBrick (141,11); HiddenCoin (84,9). Main coins 12. Enemies =
  18 stream entries (4 Goomba, 1 green Koopa, 1 red Koopa, 5 green Paratroopa,
  3 Buzzy, 4 Hammer Bro) + 3 Piranha. Water room: 2 LargeLiftDown lifts (width
  4) at (22,6) and (28,12); Coin Heaven: RightPlatform (16,10), rest at
  col 80.
- Water room 64x15: floor rows 13-14 with terrain-control columns (tc7 ceilings
  rows 2..4 + floor 10..14; tc11 rows 2..5,9 + floor 10..14; tc15 solid
  2..14); 4 whirlpool holes/currents (21,5),(27,5),(37,3),(41,3); coral and
  water-block columns; 20 coins; horizontal exit pipe (62,7..8); 3 Blooper;
  2 LargeLiftDown lifts; swimming Cheep-cheep frenzy from col 32
  (`waterFrenzyRoom 1`, start 32, unreached stop).
- Coin Heaven 80x15: cloud-block floor row 13 cols 0..61, hole col 4
  (beanstalk entry), 41 coins; exit drops back to the main room at
  `coinHeavenExitX 128` (just right of pillar 129).
- Warps/flow: main pipe (55,10) DownOnPipe -> water DropFromTop col 2; water
  pipe (62,7) RightIntoMouth -> main EmergeStanding col 116 feet row 11;
  VineBrick (85,5) -> Coin Heaven DropFromTop col 2; flagpole clear ->
  `WORLD 5-3` card. 73 open coins decoded (12 + 20 + 41; MarioWiki lists 71
  open-air). Foreground seeds main (55,10),(115,11),(173,11) + water (62,22).
  `--level 5-2`/`52`; bench `w52`.

## World 5-3 (164x15 athletic level, SMB1 L_GroundArea7 / E_GroundArea7)

- Map: `_ref/NES - Super Mario Bros - Stages - World 5-3.png` decoded by
  `_ref/tools/gen_tilemap_5_3.py` into scene `level_5_3` and by
  `gen_level_data.py` into `level_data::level_5_3`; SMB1 `L_GroundArea7` /
  `E_GroundArea7` (the same stream as 1-3), header `$90 $11`: 300 s, Athletic
  theme, clouds and TreeLedge islands; no tiles appended. Spawn (2,13) (SMB1
  entrance 2; the port's 1-3 keeps (6,13)); checkpoint 65; flagpole col 152
  (base 12); tall end castle 157; foreground-style wall cols 155..163.
- Terrain/objects: start ground 0..15 and end ground 129..163; 17 tree-ledge
  islands (non-solid shafts) identical to 1-3; 1 power `?` block (59,10);
  23 coins (same set as 1-3); 8 enemies (3 Goomba, 3 red Koopa, 2 red
  Paratroopa). 4 platforms, all 32 px wide because SMB1 SecondaryHardMode is
  on for world 5 level >= 3: vertical lift (55,6) rows 1..13 and horizontal
  lifts (86,8), (94,9), (131,6) over the 1-3 windows.
- Bullet Bill frenzy: the two `$17` entries at cols 18 and 82 are loaded (1-3
  skips them): `bulletFrenzyRoom 0`, start 18, stop 141; one frenzy Bullet
  Bill at a time, 32-tick cadence, spawn 32 px past the right edge, Y from
  `$40,$30,$90,$50,$20,$60,$A0,$70` + 8 px cycling without immediate repeat,
  1.5 px/tick left.
- Flow: flagpole clear -> `WORLD 5-4` card. No warps/foreground layer.
  `--level 5-3`/`53`; bench `w53`.

## World 5-4 (160x15 castle level, SMB1 L_CastleArea3 / E_CastleArea3)

- Map: `_ref/NES - Super Mario Bros - Stages - World 5-4.png` decoded by
  `_ref/tools/gen_tilemap_5_4.py` into scene `level_5_4` and by
  `gen_level_data.py` into `level_data::level_5_4`; SMB1 `L_CastleArea3` /
  `E_CastleArea3` (the shared 2-4/5-4 castle), area `$62`, header `$9b $07`:
  300 s, Castle room/BGM, no foreground layer; reference sheet matches the
  SMB1 solid prediction (765 gray brick cells, tile 71; 11 EmptyBlock hard
  pivots; 1 power `?`; 6 coins; 0 enemy entries).
- SMB1 sets SecondaryHardMode on for world 5 level >= 3, so 5-4 loads all 23
  `E_CastleArea3` entries: 11 fire bars (6 normal + 5 `$4x`, incl. the long
  slow clockwise bar at (23,7) and the fast clockwise bar at (103,11)) and 6
  Podoboos (cols 16, 20, 30, 109, 113, 131 at row 13); the 2-4 Normal scale
  keeps the 6 normal bars and 2 Podoboos. 4 lava pools (16,13,16x2),
  (109,13,2x2), (113,13,2x2), (128,13,13x2); 3 lifts: vertical up (85,10) and
  down (88,10) with 8 px x-offset centred on rope cols 86/89, horizontal
  (138,6) window 135..138 (all 2 tiles wide); Bowser's Flame stream
  from col 98 with the secondary-hard timer cut and `$60` move force (also
  applied to Bowser's breath); fake Bowser world 5 = Lakitu at (135,10) on the
  13-tile bridge (128,10), axe (141,8), chain (140,9) and retainer col 153
  left blank like 2-4/4-4; power `?` at (23,3); 6 coins (102..104 rows 8, 12).
- Flow: touching the axe collapses the bridge, drops Bowser, plays the 3-line
  retainer message and returns to the title with the run reset (5-4 is the
  last implemented level; session hard-mode unlock / world select kept);
  `--level 5-4`/`54`; bench `w54`.

## World 6-1 (199x15 Night level, SMB1 L_GroundArea15 / E_GroundArea15)

- Map: `_ref/NES - Super Mario Bros - Stages - World 6-1.png` decoded by
  `_ref/tools/gen_tilemap_6_1.py` into scene `level_6_1` and by
  `gen_level_data.py` into `level_data::level_6_1`; SMB1 `L_GroundArea15` /
  `E_GroundArea15` (area `$2e`), header `$52 $21`: 400 s, Night backdrop
  (black, Ground BGM), clouds + hills/bushes (BackgroundScenery 2, 4-1 art),
  1 deco pipe (102,10,h3) with a Piranha; no tiles appended.
- Terrain/objects: one 199x15 room; ground 324 cells with 9 holes + 2
  terrain-control gaps; 121 hard cells (staircase 26..37 and block rows);
  tall start castle col 0, short end castle 192..; flagpole col 186 (ball row
  2, base 12); spawn (2,13); checkpoint 96. Blocks 31: 3 coin `?`
  ((16,9),(17,9),(131,8)), 1 power `?` (130,8), 22 plain bricks, PowerBrick
  (36,5), TenCoinBrick (43,9),(152,9), HiddenCoin (113,5),(113,9); hidden
  1-Up (90,8); 8 open coins. Enemies 3: Lakitu (32,4),(112,4) + Piranha
  (102,10); `lakituStopX = 184` (the SMB1 row-13 Stop_Frenzy ends Lakitu
  respawns near the end). No platforms/warps; foreground seed (102,10).
- Flow: flagpole clear -> `WORLD 6-2` card. `--level 6-1`/`61`; bench `w61`.

## World 6-2 (227x30 scene, five rooms: main + bonus + water + Coin Heaven + bonus)

- Map: `_ref/NES - Super Mario Bros - Stages - World 6-2.png` decoded by
  `_ref/tools/gen_tilemap_6_2.py` into scene `level_6_2` and by
  `gen_level_data.py` into `level_data::level_6_2`; SMB1 `L_GroundArea4` /
  `E_GroundArea4` main (area `$23`, 227x15 Night), `L_UndergroundArea3` page 8
  bonus1, `L_WaterArea1` water, `L_GroundArea21` Coin Heaven,
  `L_UndergroundArea3` page 6 bonus2. Rooms `(0,0,227,15)` main Night,
  `(0,15,16,15)` bonus1 Underground, `(16,15,64,15)` water Underwater,
  `(80,15,94,15)` Coin Heaven Night, `(174,15,16,15)` bonus2 Underground;
  spawn (2,13); checkpoint 96; flagpole col 216 (base 12); short end castle
  220..; 400 s; no tiles appended.
- Main room: ground rows 13-14 with the 6-2 holes; staircases; hard rows and
  columns; short start castle + end castle; 28 pipes each with a Piranha
  (all 28 loaded via `kMaxEnemies` 40); 11 other enemies (4 Goomba, 1 green
  Koopa, 2 green Paratroopa, 4 Buzzy); 47 blocks (plain bricks, item bricks
  and hidden coin blocks at (24,9),(82,9)).
- Bonus1 (page 8): 25 plain bricks + TenCoinBrick (14,7); 10 coins; ceiling
  row 2 cols 4..10 terrain; exit pipe cols 13..15 rows 11..12 + shaft col 15.
  Water room 64x15: identical stream to 5-2's water room — tc columns, 4
  whirlpool holes/currents (21,5),(27,5),(37,3),(41,3), coral/water blocks,
  20 coins, 3 Blooper, two LargeLiftDown 32 px lifts at (22,6),(28,12),
  exit pipe (62,7..8), swimming Cheep frenzy from col 32 (`waterFrenzyRoom 2`,
  start 32, stop -1).
- Coin Heaven 94x15 (`L_GroundArea21`): CloudTypeOverride floor row 13
  cols 0..82 (alter at col 82 -> sky), hole col 4 (beanstalk entry), 12
  cloud blocks, 52 coins, RightPlatform (16,10) 32 px resting at col 94;
  falling off drops back to main at `coinHeavenExitX 160`. Bonus2 (page 6):
  23 object bricks + 12 ceiling-row bricks (counted as blocks like 4-1) +
  PowerBrick (13,9) = 36 blocks; 18 coins; exit pipe + shaft.
- Warps 7: main pipe (19,9) -> bonus1 drop col 2; bonus1 exit mouth (13,11) ->
  main pipe 35 (emerge centre 36); main pipe (56,8) -> water drop col 2;
  water exit pipe (62,7) -> main pipe 115 (emerge 116); VineBrick (81,5) ->
  Coin Heaven drop col 2; main pipe (153,10) -> bonus2 drop col 2; bonus2
  exit mouth (13,11) -> main pipe 179 (emerge 180). Totals: 109 blocks, 100
  coins, 42 enemies, 3 platforms (water lifts + RightPlatform, all 32 px), 4
  currents. `secondaryHardMode` on. Foreground seeds: 31 (28 main pipes +
  water (78,22) + bonus1 (13,26) + bonus2 (187,26)). `--level 6-2`/`62`;
  bench `w62`.

## World 6-3 (179x15 athletic level, SMB1 L_GroundArea14 / E_GroundArea14)

- Map: `_ref/NES - Super Mario Bros - Stages - World 6-3.png` decoded by
  `_ref/tools/gen_tilemap_6_3.py` into scene `level_6_3` and by
  `gen_level_data.py` into `level_data::level_6_3`; SMB1 `L_GroundArea14` /
  `E_GroundArea14` (area `$2d`), header `$97 $11`: 300 s, black backdrop +
  Ground BGM (Night theme), clouds, TreeLedge islands; no tiles appended.
- Terrain/objects: one 179x15 room; spawn (2,13); `checkpointX = 97` (SMB1
  page col 96 is open sky, so the respawn lands on the (97,13) ledge);
  flagpole col 167 (base 12); tall end castle 172..; 21 tree-ledge islands
  with non-solid shafts; foreground-style wall; 1 power `?` (55,3); 24 coins;
  0 placed enemies; 2 trampolines (38,11),(116,11); 3 pulleys with
  scene-drawn balance ropes.
- Platforms (16, all 32 px under SecondaryHardMode): 2 vertical lifts
  (28,13) and (60,12) with `dir = -1` (start up); 4 horizontal lifts (43,5),
  (48,7), (55,6), (121,5) over 3-tile windows; 6 balance platforms in 3
  linked pairs (70,5)<->(74,9), (78,5)<->(81,9), (126,6)<->(129,9) with
  `xOffsetPx 8`; 4 flimsy lifts (141,7),(145,6),(149,8),(153,7). Row-13
  Bullet Bill frenzy cols 104..137 (`bulletFrenzyRoom 0`, start 104, stop
  137). `kMaxPlatforms` 16. No warps, no foreground layer.
- Flow: flagpole clear -> `WORLD 6-4` card. `--level 6-3`/`63`; bench `w63`.

## World 6-4 (160x15 castle level, SMB1 L_CastleArea1 / E_CastleArea1)

- Map: `_ref/NES - Super Mario Bros - Stages - World 6-4.png` decoded by
  `_ref/tools/gen_tilemap_6_4.py` into scene `level_6_4` and by
  `gen_level_data.py` into `level_data::level_6_4`; SMB1 `L_CastleArea1` /
  `E_CastleArea1` (area `$60`, the same castle stream as 1-4), header
  `$9b $07`: 300 s, Castle room/BGM, spawn (2,7), no checkpoint/flagpole/
  castle/warps/pipes; no tiles appended.
- Terrain/hazards: 999 gray brick cells (tile 71, scene cell-identical to
  `level_1_4`), 11 hard EmptyBlock pivots (tile 13), 1 power `?` (30,6), 6
  hidden coin blocks ((106,9),(107,5),(109,9),(110,5),(112,9),(113,5)) ->
  `kBlocks` 7, 0 open coins, 0 EnemyDefs. `secondaryHardMode` loads all 18
  E entries: 11 short slow fire bars (9 ccw; cw at (80,4),(88,4)), 3
  Podoboos (27,13),(33,13),(131,13), 1 horizontal lift (138,6) window
  135..138; 4 lava pools (13,12,2,3),(26,13,3,2),(32,13,3,2),(128,13,13,2);
  Bowser's Flame stream col 104; fake Bowser world 6 = Bloober (throws
  hammers, no flame breath) at (135,10) on the 13-tile bridge (128,10),
  axe (141,8), chain (140,9) and retainer col 153 blank/meta only.
- Flow: touching the axe collapses the bridge, drops Bowser, plays the
  3-line retainer message and advances to World 7-1 behind the WORLD 7-1 card
  (keeping the hero's power form). `--level 6-4`/`64`; bench `w64`.

## World 7-1 (192x30 scene: main 192x15 + underground bonus 16x15)

- Map: `_ref/NES - Super Mario Bros - Stages - World 7-1.png` decoded by
  `_ref/tools/gen_tilemap_7_1.py` into scene `level_7_1` and by
  `gen_level_data.py` into `level_data::level_7_1`; SMB1 `L_GroundArea20` /
  `E_GroundArea20` main (area `$33`, header `$52 $b1`: 400 s, Overworld,
  trees/fences + clouds, AreaStyle 2 cannons) and `L_UndergroundArea3` page 0
  bonus 16x15 Underground (origin (0,15)); no tiles appended.
- Main room: ground rows 13-14 with holes and 2 staircases; tall start
  castle col 0 and short end castle 183..187; 5 pipes with Piranha Plants;
  **13 Turtle Cannons** (cols incl. double stacks at 28, 56 and 146; the
  SMB1 6-slot cannon ring only limits which cannons fire, so `kMaxCannons`
  is 16); 51 blocks (40 main + 11 bonus; see the notes' §3 table) plus
  hidden 1-Up (93,5); trampoline
  (151,11); 15 enemies (10 stream entries incl. 4 `$4x` Paratroopas/Hammer
  Bro + 5 Piranha); flagpole col 179 (base 12); spawn (2,13); checkpoint 96.
- Bonus room: 11 object bricks (left wall col 0 rows 2..12) as BlockDefs;
  ceiling row 2 cols 4..10 (7) and raised floor (21) stay terrain bricks;
  19 coins; exit pipe cols 13..15 rows 11..12 + shaft col 15. Warps 2: main
  pipe -> bonus DropFromTop col 2; bonus exit mouth (13,11) -> main
  EmergeStanding col 116 feet row 11. 6 foreground pipe seeds.
  `secondaryHardMode` on. Flagpole clear -> `WORLD 7-2` card.
  `--level 7-1`/`71`; bench `w71`.

## World 7-2 (same SMB1 streams as 2-2; reuses the level_2_2 scene)

- Map: `_ref/NES - Super Mario Bros - Stages - World 7-2.png` decoded by
  `_ref/world7_analysis/decode_72.py`; SMB1 `L_GroundArea10` pipe intro 16x15
  (auto-walk), `L_WaterArea2` 192x15 Underwater (area `$01`, header `$41 $01`:
  400 s, water wave row 2) and `L_GroundArea6` cols 176..207 ending 32x15.
  `gen_level_data.py` emits `level_data::level_7_2`; `kLevelVisuals[World72]`
  reuses the existing `level_2_2` scene symbols (identical streams; no
  `level_7_2` scene, 0 extra flash; `level_2_2` untouched).
- Level: 3 rooms like 2-2, `autoIntro` true, 400 s, checkpoint page 5 col 80;
  14 EnemyDefs (13 effective Bloopers + ending Piranha; the never-spawning
  raw `(1,71,10)` Blooper is omitted like 2-2); 28 coins; 3 whirlpool
  currents; 2 warps (intro mouth -> water drop; water exit pipe -> ending);
  water Cheep frenzy room 1 start 80 stop 192; `secondaryHardMode` on gives
  the 16-tick Blooper steering cadence and the 4-Cheep water cap. No lifts.
  `--level 7-2`/`72`; bench `w72`.

## World 7-3 (237x15 TreeLedge level, SMB1 L_GroundArea8 / E_GroundArea8)

- Map: `_ref/NES - Super Mario Bros - Stages - World 7-3.png` decoded by
  `_ref/tools/gen_tilemap_7_3.py` into scene `level_7_3` and by
  `gen_level_data.py` into `level_data::level_7_3`; SMB1 `L_GroundArea8` /
  `E_GroundArea8` (area `$27`, the same stream as 2-3), header `$90 $11`:
  300 s, Overworld day + Ground BGM, clouds, AreaStyle TreeLedge; no tiles
  appended. Spawn (2,13); checkpoint 112; flagpole col 225 (base 12); tall
  end castle 230; foreground wall cols 228..236 (Alter2 `$42`); 1 power `?`
  block (102,5); 35 coins; 7 enemies — all seven `$4x` stream entries load
  under SecondaryHardMode: 1 green Koopa, 3 red Koopas, 2 flying `$10`
  Paratroopas and 1 `$0e` jumping green Paratroopa. Flying Cheep-cheep
  frenzy cols 26..197 (`flyingFrenzyRoom 0`, start 26, stop 197).
- `ParatroopaGreenFly` (new enemy type, level_data code 13): SMB1 `$10`
  horizontal flight at fixed altitude with a +/-1 px wavy sway and
  horizontal-counter reversal (no gravity, no floor dependency).
- The 7-3 generator fixes two 2-3 scene defects in its own scene: the
  staircase tops out at 8 cells (no solid `(216,4)`) and the Alter2 `$42`
  foreground wall is painted after the clouds (862 non-zero cells). The
  existing `level_2_3` scene is left untouched (recorded deviation).
  Flagpole clear -> `WORLD 7-4` card. `--level 7-3`/`73`; bench `w73`.

## World 7-4 (224x15 castle with two 3-check loop puzzles, SMB1 L_CastleArea5 / E_CastleArea5)

- Map: `_ref/NES - Super Mario Bros - Stages - World 7-4.png` decoded by
  `_ref/tools/gen_tilemap_7_4.py` into scene `level_7_4` and by
  `gen_level_data.py` into `level_data::level_7_4`; SMB1 `L_CastleArea5` /
  `E_CastleArea5` (area `$64`), header `$5b $07`: 400 s, Castle room/BGM,
  spawn (2,7), no checkpoint/flagpole/castle/warps/pipes; no tiles appended.
- Terrain/hazards: 1113 gray brick cells (71) + 1 hard EmptyBlock pivot
  (103,7); 0 blocks/coins/hidden/enemies; 1 short slow clockwise fire bar
  (103,7); 2 Podoboos (20,13),(196,13); 2 flimsy lifts `(18,7)` and `(22,8)`
  (2 tiles, kind 2); 4 lava pools (16,13,11,2),(100,13,3,2),(104,13,3,2),
  (192,13,13,2); Bowser's Flame stream col 182 (secondary-hard timers/force);
  fake Bowser world 7 = Hammer Bro (`fakeKind 7`: throws hammers, no flame
  breath) at (199,10) on the 13-tile bridge (192,10); axe (205,8), chain
  (204,9) and retainer col 217 blank/meta only.
- Loops (6, two puzzles of 3 checks; `LoopDef::puzzle` 1/1/1 and 2/2/2):
  puzzle 1 checks feet rows 13/10/6 at columns 47/63/79 -> marker A dest
  (28,10); puzzle 2 checks rows 6/10/6 at columns 111/127/143 -> marker B
  dest (96,13). Each check records pass/fail (grounded with feet within
  1.5 px of the required row); only the 3rd check of a puzzle acts: all
  three passed -> reset and continue; any missed -> ONE loopback to the
  marker (teleport, camera rewind, rebuild blocks/enemies/fire bars/
  Podoboos/boss, `Sfx::Pipe`) and reset. Legacy `puzzle == 0` loops (4-4)
  keep the immediate per-entry behavior. `kMaxLoops` 6.
- Flow: axe -> bridge collapse -> Bowser falls -> 3-line retainer message
  -> WORLD 8-1 card keeping power. `--level 7-4`/`74`; bench `w74`.

## World 8-1 (389x30 scene: main 389x15 + underground bonus 16x15)

- Map: `_ref/NES - Super Mario Bros - Stages - World 8-1.png` (405x15: main
  389 + bonus 16) decoded by `_ref/tools/gen_tilemap_8_1.py` into scene
  `level_8_1` and by `gen_level_data.py` into `level_data::level_8_1`; SMB1
  `L_GroundArea17` / `E_GroundArea17` main (area `$30`, header `$92 $31`:
  300 s, Overworld day, trees/fences + clouds) and `L_UndergroundArea3` page 2
  bonus 16x15 Underground at origin (0,15); 0 tiles appended. Main room is
  **389 columns** (PNG/decode-exact, D1) — wider than 255, so it relies on the
  1.18.0 uint16 tilemap width and the scene's room-layer width sync (the
  generated `MAP_WIDTH` stays `uint8_t` from the ToolSuite exporter).
- Main: spawn (2,13); ground rows 13-14 with 25 holes (43 columns), hard
  pillars/staircases, 12 vertical pipes with Piranha Plants, tall start castle
  col 0 and short end castle 380..384, flagpole col 376 (base 12); 17 blocks
  (14 plain bricks, TenCoinBrick (158,5), StarBrick (186,8), HiddenCoin kind 8
  (158,9)) + hidden 1-Up (80,8); 15 open coins; 62 enemies (26 Goomba, 17
  green Koopa, 3 green Paratroopa, 4 Buzzy, 12 Piranha). No checkpoint
  (`checkpointX -1`), no cannons/platforms/trampolines/lava.
- Bonus room: 21 blocks (11 left-wall bricks col 0 rows 2..12 + 9 row-9 plain +
  TenCoinBrick (12,9)); 17 coins; floor, shaft col 15 and exit pipe cols
  13..15. Warps 2: main pipe 104 -> bonus DropFromTop col 2; bonus exit mouth
  (13,11) -> main EmergeStanding col 116 feet row 11. 13 foreground pipe
  seeds (12 main pipes + bonus exit mouth). `secondaryHardMode` on. Flagpole
  clear -> `WORLD 8-2` card. `--level 8-1`/`81`; bench `w81`.

## World 8-2 (227x30 scene: main 227x15 + underground bonus 16x15)

- Map: `_ref/NES - Super Mario Bros - Stages - World 8-2.png` decoded by
  `_ref/tools/gen_tilemap_8_2.py` into scene `level_8_2` and by
  `gen_level_data.py` into `level_data::level_8_2`; SMB1 `L_GroundArea19` /
  `E_GroundArea19` main (area `$32`, header `$50 $b1`: 400 s, Overworld,
  AreaStyle 2 cannons) and `L_UndergroundArea3` page 8 bonus 16x15 Underground
  at origin (0,15); 0 tiles appended.
- Main: spawn (2,13); 3 staircases, 8 solid columns, 18 holes (27 columns),
  4 vertical pipes with Piranha Plants, trampoline (44,11), 45 blocks
  (4 QuestionCoin (29..32,9), 38 plain bricks, OneUpBrick (44,5), PowerBrick
  (100,9), TenCoinBrick (120,9)), 10 Turtle Cannons; 23 enemies (12 green
  Paratroopa, 1 Lakitu with `lakituStopX 62`, 4 Buzzy, 2 Goomba at
  (184,10)/(186,8), 4 Piranha); flagpole col 216 (base 12), short end castle
  220..224; no checkpoint (`checkpointX -1`).
- Bonus room: 26 blocks (25 plain + TenCoinBrick (14,7)); the page-8 ceiling
  row 2 cols 4..10 stays terrain-only (D3, the 6-2 convention, 71 BlockDefs
  total); 10 coins (`(5..9, rows 5 and 6)`); exit pipe rows 11..12. Warps 2:
  pipe 156 -> bonus DropFromTop col 2; bonus exit (13,11) -> main
  EmergeStanding col 164 feet row 11. 5 foreground seeds.
  `secondaryHardMode` on. Flagpole clear -> `WORLD 8-3` card.
  `--level 8-2`/`82`; bench `w82`.

## World 8-3 (229x15 Overworld, SMB1 L_GroundArea2 / E_GroundArea2)

- Map: `_ref/NES - Super Mario Bros - Stages - World 8-3.png` decoded by
  `_ref/tools/gen_tilemap_8_3.py` into scene `level_8_3` and by
  `gen_level_data.py` into `level_data::level_8_3`; SMB1 `L_GroundArea2` /
  `E_GroundArea2` (area `$21`, header `$90 $b1`: 300 s, Overworld day); 0
  tiles appended; 1401 non-zero cells / 504 solid.
- Spawn (2,13); no checkpoint (`checkpointX -1`); 33 blocks (30 plain bricks,
  PowerBrick (66,5)/(116,5), TenCoinBrick (190,9)); 0 hidden/coins; 14 enemies
  (8 Hammer Bros, 1 green Koopa, 2 green `$0e` Paratroopas, 3 Piranha on pipes
  53/126/168); 3 Turtle Cannons `(18,11,h2),(34,10,h3),(86,11,h2)`; 107-column
  foreground wall (Alter2 `$42`, 611 non-solid cells painted after the
  background and before objects so the tall castle and TenCoinBrick overwrite
  it) + 3 foreground pipe seeds; flagpole col 214 (base 12), tall end castle
  col 222; no warps/platforms/trampolines. `secondaryHardMode` on. Flagpole
  clear -> `WORLD 8-4` card. `--level 8-3`/`83`; bench `w83`.

## World 8-4 (392x15 scene: castle 320x15 + water 72x15, SMB1 L_CastleArea6 / L_WaterArea3)

- Map: `_ref/NES - Super Mario Bros - Stages - World 8-4.png` decoded by
  `_ref/tools/gen_tilemap_8_4.py` into scene `level_8_4` and by
  `gen_level_data.py` into `level_data::level_8_4`; main area `$65` ->
  `L_CastleArea6`/`E_CastleArea6` (header `$5b $06`: 400 s, Castle room/BGM,
  spawn (2,7)) and water area `$02` -> `L_WaterArea3`/`E_WaterArea3` (header
  `$49 $0f`: 400 s, Underwater room at origin (320,0)); both rooms non-sub; 0
  tiles appended — main 1117 + water 364 gray `castle_brick` cells (71, D4)
  and shared pipe art in the water room (palette deviation from the NES water
  palette).
- Main: 1 HiddenCoin block at (150,9) (kind 8, blank in the tilemap); 6 lava
  pools `(6,13,5,2),(66,13,9,2),(144,13,3,2),(220,13,4,2),(277,13,5,2),
  (288,13,13,2)`; Podoboo `(279,13)`; HoriPlatform `(70, row 13, width 2,
  minCol 67, maxCol 70, dir -1, speed16 8, kind Horizontal)` over pool 66..74
  — a rider on the lift survives the lava below (D7); flying Cheep-cheep
  frenzy room 0 cols 221..234 (cap 4 under `secondaryHard()`); 29 EnemyDefs
  (10 stream: Goomba group of 3 at 59, Buzzy 128/130, 4 green Paratroopas
  139/141/155/157, Hammer Bro 273; 3 water Bloopers (28,13),(51,12),(53,8);
  16 Piranhas = 15 main vertical pipes + the water vertical pipe local x=3,
  D2; the PNG draws 14, omitting main x=90 and the water one under the guide
  overlay); Bowser's Flame stream col 293; real Bowser at (295,10) on the
  13-tile bridge (288,10), axe (301,8), chain (300,9) and retainer col 313
  blank/meta only.
- Water room: 5 short slow fire bars `(20,7 cw),(31,10 ccw),(40,6 cw),(56,8
  cw),(64,7 ccw)` pivoted in open water; 3 Bloopers (16-tick secondary-hard
  steering); vertical deco pipe local x=3; side exit pipe local x=68 rows 7..8.
- Warps 8: main `DownOnPipe` 51/132/212/266 -> exit A col 20 row 11, 81 -> C
  col 116, 152 -> E col 196, 228 -> water pipe B (local col 4 row 11); water
  `RightIntoMouth` 68 rows 7..8 -> exit H col 260. Loop commands 3 immediate
  (`puzzle 0`, `reqFeetRow 17` unreachable): triggers cols **96/176/256** ->
  fixed guide-floor destinations (33,13)/(113,13)/(193,13); `performLoopback`
  reloads blocks/enemies/fire bars/Podoboos/boss and re-inits platforms (D5);
  arriving by a forward pipe disarms loop triggers already behind the arrival
  (D12) so pipes 81/152/228 and exits C/E/H stay usable.
- Flow: real Bowser (hammers, breath, flame stream under `secondaryHard()`);
  axe -> 13-step bridge collapse -> Bowser falls -> `castleEnding()` true ->
  5-line Princess ending -> B sets the hard-mode unlock and returns to the
  title with world select 1..8; no `advanceLevel`/world card. No checkpoint.
  Dying in the water room respawns on pipe B with Underwater music (D8).
  `secondaryHardMode` on. `--level 8-4`/`84`; bench `w84`.

Places: `src/rules/` is an engine-free simulation (SMB physics constants, world
state, scoring, progression) covered by the host tests; level tables live in
`src/rules/Levels.{h,cpp}` (`LevelDef`: ordered rooms with theme, size, solid
grid, sub-room flag, blocks, hidden blocks, enemies, coins, moving platforms,
jumping boards, lava pools, fire bars, podoboos, water currents, coral reefs,
warps, decorative texts, boss room (world, Bowser/axe/bridge), flagpole/castle,
next level) and the
generated data in
`src/assets/level_data.h`; `src/scenes/` adapts it to the engine (physics
actors, moving-platform actors, renderer, HUD, music/SFX playback). Adding a
level is one generated `level_data` namespace, one `LevelDef` entry, one scene
entry in `kLevelVisuals`, and one scene in the Tilemap Editor project.

## ToolSuite asset workflow

All assets are authored as ToolSuite projects under `assets_src/` and exported
into `src/generated/` **from the PixelRoot32 ToolSuite desktop app**
(`feature/visual-redesign` branch): every file under `src/generated/` is a
ToolSuite export, never a script output.

| Module | Project files | Exported output |
|---|---|---|
| Tilemap Editor | `assets_src/tilemap/superpixelroot/superpixelroot.pr32scene.bin` (+ `superpixelroot.spec.json`, `tileset.png`, `level_1_2_meta.json`, `level_1_3_meta.json`, `level_1_4_meta.json`, `level_2_1_meta.json`, `level_2_2_meta.json`, `level_2_3_meta.json`, `level_2_4_meta.json`, `level_3_1_meta.json`, `level_3_2_meta.json`, `level_3_3_meta.json`, `level_3_4_meta.json`; one project, one scene per level, one shared tileset) | `src/generated/tilemaps/superpixelroot_level_1_1.{h,cpp}`, `superpixelroot_level_1_2.{h,cpp}`, `superpixelroot_level_1_3.{h,cpp}`, `superpixelroot_level_1_4.{h,cpp}`, `superpixelroot_level_2_1.{h,cpp}`, `superpixelroot_level_2_2.{h,cpp}`, `superpixelroot_level_2_3.{h,cpp}`, `superpixelroot_level_2_4.{h,cpp}`, `superpixelroot_level_3_1.{h,cpp}`, `superpixelroot_level_3_2.{h,cpp}`, `superpixelroot_level_3_3.{h,cpp}`, `superpixelroot_level_3_4.{h,cpp}` |
| Sprite Compiler | `assets_src/sprites/{mario_small,mario_big,enemies,items,tiles_extra}/*.pr32sprite` (+ sheet PNG) | `src/generated/sprites/*_sprites.h` |
| Music Editor | `assets_src/music/*.pr32music` (overworld, underground, star, castle, underwater, clear, death, gameover; `Nes` profile) | `src/generated/audio/smb_*.h` (+ sidecars) |
| SFX Editor | `assets_src/sfx/smb_sfx.pr32sfx` (16 effects) | `src/generated/audio/smb_sfx.h` (+ sidecar) |

Export settings used in the app:

- **Tilemap Editor** (open the `.pr32scene.bin`, File → Export As):
  C++ Namespace `superpixelroot`, Store data in Flash on, Install palette in
  `init()` = `Background`, output folder `src/generated/tilemaps`. Export As
  exports every scene of the project; the namespace of each scene is
  `<base>::<scene name>`, so scenes `level_1_1` and `level_1_2` come out as
  `superpixelroot_level_1_1` / `superpixelroot::level_1_1` and
  `superpixelroot_level_1_2` / `superpixelroot::level_1_2`. `level_1_1` is a
  211×30 scene with Room 0 `(0,0,211,15)` (overworld) and Room 1
  `(48,15,16,15)` (bonus room below it, as painted in the reference sheet);
  `level_1_2` is a 192×45 scene with Room 0 `(0,0,16,15)` Start, Room 1
  `(0,15,192,15)` Underground, Room 2 `(96,30,16,15)` Coin room and Room 3
  `(157,0,35,15)` End, placed as in the 1-2 reference sheet. Each exports
  `SUPERPIXELROOT_LEVEL_*_ROOMS` / `_ROOM_LAYER` under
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
the tilemaps: per-room solid grids, question/brick blocks, hidden blocks,
enemy spawns, coin cells, moving platforms, decorative texts).

The authoring scripts and owner references live in the local, git-ignored
`_ref/` folder. `_ref/tools/build_assets.py` only authors the inputs
(`assets_src/` project files + the three `src/assets/` headers) through Python
generators (`gen_tilemap.py` + `gen_tilemap_1_2.py` + `gen_tilemap_1_3.py`, `hero_art.py`,
`enemy_item_art.py`, `gen_sprites.py`, `gen_font.py`, `gen_music.py`,
`gen_sfx.py`, `gen_level_data.py`) and `pr32-assetgen tilemap-save`
(spec → `.pr32scene.bin`);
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
  carry 574 (1-1 overworld) and 86 (1-1 bonus room) solid cells, and 1,160 across
  the four 1-2 rooms, matching the rules-layer grids. Marking the layer as a
  collision layer makes the whole map solid. The exporter also emits per-cell
  `TileAttribute` tables for every solid cell; the runtime uses the dense
  behavior layer instead.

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
| Level tiles | 16×16, screen 15×15 tiles |

Player animation frames are selected through `src/assets/PlayerSprites.{h,cpp}`
(the wrapper pattern from the iso tilemap demo's `player_sprites`):
`frameFor(pose, big, facingRight, frame)` returns
`PlayerFrame{ sprite, flipX, footY }` from per-pose tables (`Dead` forces the
small bank, `Crouch` the big one; `footY` is the pose block's feet baseline,
16/32 px, so the lifted run frames keep their 1-2 px bounce). `drawPlayer`
resolves the SMB1 state to a `PlayerPose`. Walk/run frames are indexed by
`PlayerState::animDistance` (ground pixels travelled, 8 px per frame in
`player_sprites::kFrameDistancePx`), so the cycle is locked to the ground
covered at crawl, walk and run speed alike; idle, climb, flag slide/walk, pipe
warp, jump (`vy`), skid, crouch, death and grow/shrink stay time/velocity
based.

Sprites are 4bpp and use the toolchain's sorted-RGB palette slot order
(`src/assets/SpritePalette.h`); tilemap background colours use the 4bpp tilemap
palette exported with each scene (shared by the 1-1..3-4 art), installed
once by each level's `init()`.

## Verification and known limitations

Verified:

- Level viewer (`--viewer` / `--inspect`, plus bench scenario `viewer`):
  `SuperPixelrootScene::updateViewer` freezes the world and reads Left/Right
  (pan 2 px/frame, 8 px with B), Up/Down (room) and Start (next level);
  `World::debugRevealEnemies` positions every enemy of the room at its spawn
  spot (Piranha Plants fully emerged). `pio test -e host_test`: 95/95 PASS;
  `pio run -e native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS (ESP32
  RAM 62,292 B = 19.0 %, Flash 592,665 B / 593,029 B = 45.2/45.2 %); all 30
  bench scenarios zero frames over 16.7 ms and the 29 existing final states
  unchanged; bench `viewer` scenario captures inspected: `viewer_11_pan.png` (1-1 panned to col
  25, Goomba at col 40 visible, overlay `R1/3 COL 25/211`),
  `viewer_11_bonus.png` (room 2/3, bonus room), `viewer_12_start.png` (1-2
  room 1/5 after Enter), `viewer_12_under.png` (underground room 2/5 col 5,
  ? row + Goombas visible), `viewer_13_pan.png` (`--level 1-3`, col 15, islands
  + red Koopa at col 30 visible).
- Foreground pipe layers (`level_1_1`, `level_1_2`): `gen_tilemap.py` /
  `gen_tilemap_1_2.py` append a `foreground` ToolSuite layer with the full art
  of the interactive pipes (1-1: 23 cells in 2 pipes; 1-2: 69 cells in 7 pipes;
  decorative pipes excluded), and `SuperPixelrootScene::draw` redraws that layer
  after `drawPlayer` (before the HUD). `pio test -e host_test`: 95/95 PASS;
  `pio run -e native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS (ESP32
  RAM 62,284 B = 19.0 %, Flash 591,533 B / 591,893 B = 45.1/45.2 %); all 29
  bench scenarios (28 existing + new `pipe`) zero frames over 16.7 ms and the 28
  existing final states unchanged. Captures inspected: `pipe_f10.png` (hero on
  the 1-1 pipe top) vs `pipe_f16.png` (only his cap above the rim while
  sinking; body clipped behind the foreground pipe); `w12_f63.png` (hero half
  entered into the 1-2 start pipe mouth, right half clipped behind the pipe
  art); `piranha_f88.png` / `piranha_f92.png` (Piranha Plants on pipes B and
  (109,9) peeking above the rim, stems clipped behind the pipe top).
- World 1-3: `_ref/NES - Super Mario Bros - Stages - World 1-3.png` decoded by
  `_ref/tools/gen_tilemap_1_3.py` into the 164x15 `level_1_3` scene and by
  `gen_level_data.py` into `level_1_3` (1 power-up `?` at (59,10), 23 coins,
  8 enemies, 4 platforms, 300 s limit, checkpoint col 65). `pio test -e
  host_test`: 95/95 PASS (`test_world13_layout_blocks_and_coins`,
  `test_world13_enemy_table_matches_original`,
  `test_world13_platforms_move_and_wrap`,
  `test_world13_checkpoint_flagpole_and_title`, plus
  `test_level_spawns_are_clear` and the 1-2 -> 1-3 card test); `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS (ESP32 RAM 62,220 B
  = 19.0 %, Flash 561,429 B / 561,805 B = 42.8/42.9 %); all 28 bench scenarios
  (27 existing + `w13`) ran with zero frames over 16.7 ms; the 27 existing final
  states are unchanged; `w13` ends at level=2 room=0 px=410.55 py=280.75 (dies
  on the sky islands, soak). Bench captures inspected
  (`%TEMP%\opencode\w13_f150.png`: start castle, ground and first island;
  `w13_qblock.png`: `?` block, 4-coin island, vertical lift; `w13_lifts.png`:
  hero carried left on a horizontal lift; `w13_end.png`: flagpole, base block
  and end castle; `w13_shaft.png`: hero standing on the lower island under a
  shaft, proving the supports are non-solid).
- World 1-4: `_ref/NES - Super Mario Bros - Stages - World 1-4.png` decoded by
  `_ref/tools/gen_tilemap_1_4.py` into the 160x15 `level_1_4` scene (no new
  tiles appended; `tileset.png` unchanged) and by `gen_level_data.py` into
  `level_1_4` (1 power-up `?` at (30,6), 6 hidden coin blocks at (106,9),
  (107,5), (109,9), (110,5), (112,9), (113,5) as `kBlockHiddenCoin=8`, 4 lava
  pools, 7 slow short fire bars, 1 two-tile horizontal lift, 13-tile bridge,
  fake Bowser world 1, 300 s limit, no flagpole/checkpoint/enemies/coins; plus
  `flameSpawnX=104` for the standalone Bowser's Flame stream and a screen gate
  on the authored boss room). `pio test -e host_test`: 100/100 PASS
  (`test_world13_checkpoint_flagpole_and_world14_card`,
  `test_world14_layout_blocks_and_hazards`, `test_world14_hidden_coin_blocks`,
  `test_world14_lift_moves_wraps_and_carries`,
  `test_world14_axe_message_returns_to_title`,
  `test_world14_flame_stream_and_boss_gate`, plus World 14 in
  `test_level_spawns_are_clear`); `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS (ESP32 RAM 62,324 B
  = 19.0 %, Flash 601,665 B / 602,041 B = 45.9/45.9 %); all 31 bench scenarios
  (30 existing + `w14`) ran with zero frames over 16.7 ms and the 30 existing
  final states are identical to the baseline; `w14` ends at level=3 room=0
  px=452.00 py=280.25 (falls into a lava pit, soak). Bench captures inspected
  (`%TEMP%\opencode\w14_shots\start.png`: start stairs, lava, 300 HUD;
  `pit.png`: first lava pool, `?` block and fire bar on the pillar;
  `hang.png`: hanging columns and corridor fire bars; `hidden.png`: gap before
  the invisible hidden blocks; `bridge.png`: bridge over lava, fake Bowser,
  lift and axe pillar; `viewer14.png`: `VIEW 1-4 R1/1 COL 1/160`).
- World 2-1: `_ref/tools/gen_tilemap_2_1.py` decodes the three SMB1 areas
  into the 213x30 `level_2_1` scene (appending six flat tree/fence/cloud-block
  tiles after 1-4; the exported 1-1..1-4 headers stay byte-identical) and
  `gen_level_data.py` emits `level_data::level_2_1` (54 main blocks incl. 2
  hidden coins + 1 hidden 1-Up, 39 underground bricks, 33 enemies, 60 coins,
  1 Right lift, 1 trampoline). `pio test -e host_test`: 109/109 PASS (new
  `test_world21_layout_blocks_and_coins`,
  `test_world21_enemy_table_matches_original`,
  `test_world21_warps_underground_and_return_pipe`,
  `test_world21_beanstalk_cloud_heaven_lift_and_exit`,
  `test_world21_checkpoint_respawn`,
  `test_world21_flagpole_clear_advances_to_world22`, plus 1-4 retainer ->
  WORLD 2-1 card, world-select 2 -> 2-1 and World 21 in
  `test_level_spawns_are_clear`). `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS (ESP32 RAM
  64,092 B = 19.6 %, Flash 639,397 B / 639,773 B = 48.8/48.8 %, up from
  62,332 B RAM / 601,697-602,057 B Flash); bench `w21` covers start/staircase,
  pipe 103 view, underground bonus + exit mouth + emerge on pipe 115, pipes
  115/122, Coin Heaven jump over col 4 + coins/lift + cloud exit, ending
  level=4 room=0 px=2776.10 py=192.99 h=15 score=0 coins=0 with zero frames
  over 16.7 ms (`over_16_7ms=0`, World size 12,088 B, SceneTotal 24,096 B);
  existing bench finals (`w14` 452.00/280.25, `title`, `pipe`, `vine`
  199.43/192.99 s1400 c7, `w12` 324.00/192.99, `w13` 410.55/280.75,
  `trampoline` 162.00/172.99) are unchanged with zero slow frames. Bench
  captures inspected (`%TEMP%\opencode\w21_final_f52.png`: tall castle, spawn,
  cloud; `w21_final_f200.png`: staircase + first Goomba; `w21_final_f270.png`:
  pipe 103; `w21_final_f340.png`: underground room layout/coins/exit pipe;
  `w21_final_f405.png`: hero entering exit mouth; `w21_final_f440.png`:
  standing on main pipe 115; `w21_final_f480.png`: pipes 115/122 + Goomba;
  `w21_final_f620.png`: Coin Heaven landing col 2; `w21_final_f740.png` /
  `w21_final_f790.png`: cloud coins + Right lift; `w21_final_f940.png`:
  main page 10 after cloud exit; viewer captures `v21_final_f2.png`
  (`VIEW 2-1 R1/3 COL 1/213`), `v21_final_f35.png` (staircase, Goomba,
  cloud, brick row) and `v21_final_f66.png` (`VIEW 2-1 R2/3 COL 3/80` cloud
  room with coins/lift)). Verification is bench captures + host tests only;
  no human playthrough of 2-1 yet.
- World 2-2: `_ref/tools/gen_tilemap_2_2.py` decodes the intro/water/ending
  SMB1 areas into the 192x30 `level_2_2` scene (appending five flat
  water/coral/pipe tiles after 2-1; the exported 1-1..2-1 headers stay
  byte-identical) and `gen_level_data.py` emits `level_data::level_2_2`
  (0 blocks, 7 enemies, 28 coins, 3 currents). `pio test -e host_test`:
  113/113 PASS (new `test_world22_layout_rooms_terrain_enemies_and_coins`,
  `test_world22_intro_water_exit_and_flagpole`,
  `test_world22_checkpoint_ending_respawn_and_hole_death`,
  `test_world22_water_cheep_frenzy`, plus 2-1 clear -> WORLD 2-2 card and
  World 22 in `test_level_spawns_are_clear`). `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS (ESP32 RAM
  64,164 B = 19.6 %, Flash 673,293 B / 673,653 B = 51.4/51.4 %, up from
  64,092 B RAM / 639,397-639,773 B Flash); bench `w22` covers the intro
  auto-walk into the water drop, start coral/block/Blooper, first whirlpool
  + pillars, page 5 Cheep frenzy, exit water pipe, ending pipe arrival and
  flagpole clear, ending level=5 room=2 px=450.00 py=193.00 h=15 score=8300
  coins=0 with zero frames over 16.7 ms (`over_16_7ms=0`, World size
  12,088 B, SceneTotal 24,096 B). Bench captures inspected
  (`%TEMP%\opencode\w22cap\f120.png`: water drop under the wave row;
  `f260.png`: start coral, green block, Blooper and coins; `f420.png`:
  first whirlpool pit with dashed current and pillar pairs; `f520.png`:
  page 5 coral/block; `f700.png`: gray/red Cheep-cheeps from the frenzy;
  `f790.png`: ending-room pipe arrival with staircase; `f830.png`: hero at
  the pipe/staircase; `f870.png`: flagpole grab; `f930.png`: flagpole base,
  castle and 400 popup; viewer `v0.png` `VIEW 2-2 R1/3 COL 1/16` and
  `v1.png` `VIEW 2-2 R2/3 COL 1/192`). Water-pipe/tileset fix: the exit pipe
  is the horizontal ribbed mouth art (`p765_pipe.png` inspected: top light
  half with dark ribs, bottom shade half with light strip) and the retired
  wide castle doorway tiles are gone from `tileset.png` (82 cells; 1-1..2-1
  exports still byte-identical); host 113/113 PASS, all four builds SUCCESS
  with unchanged ESP32 size, bench `w22` over_16_7ms=0 final
  px=450.00 py=193.00 score=8300. Verification is bench captures + host tests
  only; no human playthrough of 2-2 yet.
- World 2-3: `_ref/tools/gen_tilemap_2_3.py` decodes SMB1 `L_GroundArea8`
  into the 237x15 one-room scene (clouds, ground alters, 3 tree ledges, 13
  bridges, pillars/staircase, ?/coins/flagpole/castle; appended tiles 80/81
  bridge_rail/bridge_deck, tileset 82 cells) and `gen_level_data.py` emits
  `level_data::level_2_3` (1 block, 0 enemies, 35 coins). The owner's
  ToolSuite visual edits and the 2-2 exit-pipe horizontal-mouth reuse are now
  encoded in the generators; re-exported scenes 1-1..2-2 match the owner's
  `.pr32scene.bin` scenes exactly (verified programmatically over data,
  solidCells, solidTiles and rooms). `pio test -e host_test`: 116/116 PASS
  (3 new World 2-3 tests, updated 2-2 test to expect the WORLD 2-3 card, and
  World 23 in spawn guard). `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS (ESP32 RAM
  64,236 B = 19.6 %, Flash 689,009 B / 689,369 B = 52.6/52.6 %); bench `w23`
  covers the start/castle/tree ledge, first bridges, high bridge + power-up
  `?` block, airborne red Cheep-cheep frenzy around bridge 128..142, end tree
  ledge/stop steps and staircase/flagpole, ending level=6 room=0 px=3714.80
  py=193.00 h=15 score=11000 coins=0 with zero frames over 16.7 ms
  (`over_16_7ms=0`, World size 12,088 B, SceneTotal 24,136 B). Bench captures
  inspected (`%TEMP%\opencode\w23_sheet.png`: frames 60 start/castle,
  170 first bridge, 250 mid bridge, 320 high bridge + ? block + coins, 400/500
  airborne red Cheep-cheeps over bridge/coins, 590 end tree ledge/steps, 700
  end ground/staircase + flagpole/castle, 860/980 flagpole slide/walk + score
  popups). Verification is bench captures + host tests only; no human
  playthrough of 2-3 yet.
- World 2-4: `_ref/tools/gen_tilemap_2_4.py` decodes the reference map into
  the 160x15 one-room scene (gray castle bricks/hard/`?`/6 coins; shared
  `castle_brick` tile 71 + appended `rope` tile 83, tileset 84 cells; 1-1..1-3
  scenes unchanged, 2-1..2-3 visually identical with +1 appended indices and
  byte-identical generated cpps) and `gen_level_data.py` emits
  `level_data::level_2_4` (1 power `?` block, 6 coins, 3 lifts, 4 lava pools,
  6 fire bars, 2 Podoboos, 0 enemies/hidden blocks). `pio test -e host_test`:
  119/119 PASS (3 new World 2-4 tests: layout/blocks/hazards,
  lift wrap/carry, flame stream/boss/axe/retainer/title; updated 2-3 flow test
  to expect the WORLD 2-4 card, nextLevel 2-3 -> 2-4 -> 1-1, World 24 in the
  spawn guard). `pio run -e native|bench|esp32dev_ST7789|esp32dev_ILI9341` all
  SUCCESS (ESP32 RAM 64,268 B = 19.6 %, Flash 697,905 B / 698,265 B =
  53.2/53.3 %). Castle brick palette fix (1-4 + 2-4): new flat gray
  `castle_brick_tile()` (gray mid faces on cloud-gray mortar, existing palette
  colors) replaces `brick_tile()` in both castle scenes; per-scene exports
  embed only used tiles, so unique tile counts are unchanged (1-4: 5, 2-4: 7)
  and each scene palette gains just 2 entries: ESP32 flash +16 B on ST7789 /
  +0 B on ILI9341, RAM unchanged; captured `viewer 1-4` and `viewer 2-4`
  (`%TEMP%\opencode\castle_viewers.png`) plus `w24_sheet.png` show gray
  bricks with brown special blocks. Lift centering fix: `PlatformDef::xOffsetPx`
  (0 for all
  existing lifts) offsets the two 2-4 rope lifts by 8 px so they are centred
  on the rope line; host tests assert the platform centre equals
  86*16+8 / 89*16+8, and the re-captured frame 580 shows rope columns 151/152
  inside platform 136..167 and 199/200 inside 184..215. Bench `w24` 1050
  frames: over_16_7ms=0, final level=7 room=0
  px=2114.00 py=145.00 h=15 big=0 score=0 coins=0 (title after the retainer
  message), World size 12,088 B, SceneTotal 24,136 B; regressions `w14`
  (452.00/280.25), `w23` (3714.80/193.00 score 11000) and `idle`
  (34.00/192.99) unchanged with zero slow frames. Captures inspected
  (`%TEMP%\opencode\w24_sheet.png`: frames 40 start room, 125 Podoboo + first
  pool/stone, 210 `?` block + second Podoboo, 330 corridor fire bar, 420 two
  fire bars, 500 hanging fire bar, 580 two rope lifts + pit + fire bar 92,
  660 coin chamber 6 coins, 720 bridge wall, 744 bridge + Bowser + axe, 770
  bridge collapsing, 830 Bowser falling, 980 retainer message, 1020 title;
  viewer `--level 2-4` capture `VIEW 2-4 R1/1 COL 2/160`). Verification is
  bench captures + host tests only; no human playthrough of 2-4 yet.
- World 3 (3-1, 3-2, 3-3, 3-4): `_ref/tools/gen_tilemap_3_1.py`..`_3_4.py`
  decode the SMB1 areas into scenes `level_3_1` (210x30, three rooms)..
  `level_3_4` (160x15) and `gen_level_data.py` emits `level_data::level_3_1`..
  `level_3_4`; the shared tileset grows from 84 to **86 cells** (last two
  tiles appended by 3-3: `pulley_bar` 84, `pulley_wheel` 85; 3-1/3-2/3-4
  append none; the earlier generated scene files stay byte-identical).
  Engine additions: `RoomTheme::Night` (black backdrop, Overworld BGM, not a
  sky theme), `kMaxPlatforms` 8->12, `kMaxFireBars` 8->12, `LevelId`
  World31..World34 (`Count = 12`), `nextLevel`/`advanceLevel` 2-4 -> 3-1 ->
  3-2 -> 3-3 -> 3-4 -> title, world-select 3 -> 3-1, scene `LevelVisuals`
  entries, dynamic Balance-rope drawing in `drawPlatforms`, native/bench
  `--level 3-1..3-4`/`31..34` and bench scenarios `w31`..`w34`.
  `pio test -e host_test`: **125/125 PASS** (6 new tests:
  `test_world31_layout_blocks_and_rooms`,
  `test_world31_warps_beanstalk_and_checkpoint`,
  `test_world31_flagpole_advances_to_world32`,
  `test_world32_layout_enemies_and_flow`,
  `test_world33_layout_enemies_and_platforms`,
  `test_world34_layout_hazards_and_boss_flow`; updated 2-4 retainer flow to
  the WORLD 3-1 card and nextLevel 2-4 -> 3-1). `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS: ESP32 RAM
  64,732 B = 19.8 % (+464 B), Flash 778,501 B ST7789 / 778,865 B ILI9341 =
  59.4 % (+80,596 B over 2-4). Bench (zero frames over 16.7 ms in all):
  `w31` 1100 frames mean 257 us max 428 us, final level=8 room=1 px=34.00
  py=193.00 (Coin Heaven) after the start blocks, staircase+bridge, water
  pillar, brick rows + Hammer Bros, spring/vine, block columns, ten-coin +
  pillars, end staircase, flagpole/castle, bonus room and Coin Heaven;
  `w32` 760 frames mean 253 max 474, final level=9 room=0 px=3042.00
  py=192.99 (end staircase); `w33` 1000 frames mean 189 max 335, final
  level=10 room=0 px=2370.00 py=192.99 score=400 coins=2 (flagpole/castle
  view); `w34` 1100 frames mean 214 max 662, final level=11 room=0
  px=2114.00 py=145.00 (title after the retainer message). Regressions `w24`
  (2114.00/145.00), `w23` (3714.80/193.00 score 11000), `w14`
  (452.00/280.25) and `idle` (34.00/192.99) unchanged with zero slow frames;
  bench RAM World=12,344 B, SceneTotal=24,424 B. Bench captures inspected
  (`%TEMP%\opencode\w3shots5\w31.png`: 130 start blocks, 210 staircase +
  bridge, 300 pillar/bridge/Goombas, 390 brick rows + Hammer Bros, 480
  jumping board + steps/vine brick, 580 block columns, 680 ten-coin brick +
  pillars, 760 end staircase, 880 flagpole/castle, 1000 underground bonus,
  1090 Coin Heaven; `w3shots6\w32.png`: 140 post + `?` + coins, 250 bricks
  + posts, 360 pit + brick stack, 480 coins + Piranha pipe, 630/750 end
  staircase/castle; `w3shots4\w33.png`: 130 first ledge + Goomba, 230 high
  `?`/coin ledge, 330 long ledge + towers + pulley, 430 first pulley +
  balance pair with hero riding, 530 high coin ledge, 630 Koopa ledge +
  second pulley, 730 end pulley + flagpole, 830/990 flagpole/castle;
  `w3shots2\w34.png`: 130 opening pits/fire bars, 230 `?` row + lava, 330
  double fire-bar pillars, 430 coins + pillar, 530 Podoboo platforms, 630
  triple lava pools, 730 bridge wall, 830 bridge + Buzzy Bowser + lift +
  axe, 900 bridge collapsing/Bowser falling). The staged bench scenarios
  clear the room's walkers at the first teleport so the teleports stay
  deterministic (the enemy tables are covered by the host tests and the
  first 100 scripted frames). Verification is bench captures + host tests
  only; no human playthrough of World 3 yet.
- World 4 (4-1, 4-2, 4-3, 4-4): `_ref/tools/gen_tilemap_4_1.py`..`_4_4.py`
  decode the SMB1/MarioWiki maps into scenes `level_4_1` (240x30, two
  rooms)..`level_4_4` (192x15) and `gen_level_data.py` emits
  `level_data::level_4_1`..`level_4_4`; the shared tileset grows from 86 to
  **94 cells** (4-2 appends mushroom caps/stems 86..90 and the warp-zone
  beanstalk 91..93; 4-1/4-3/4-4 append none; earlier generated scene files
  stay byte-identical). Engine additions: `LoopDef` +
  `LevelDef::loops/loopCount` and `World::handleLoops` (2 loops in 4-4, SMB1
  `ExecGameLoopback`: feet-row pass check, marker teleport, camera rewind,
  block/enemy/fire-bar/Podoboo/boss reload, `Sfx::Pipe`, re-arm 8 px left of
  the trigger), `LevelId` World41..World44 (`Count = 16`), `nextLevel`/
  `advanceLevel` 3-4 -> 4-1 -> 4-2 -> 4-3 -> 4-4 -> title, world-select 4 ->
  4-1, scene `LevelVisuals` entries, native/bench `--level 4-1..4-4`/`41..44`
  and bench scenarios `w41`..`w44`. Three engine fixes surfaced during the
  work: the merged tile-body builder rejected rooms wider than 237 (4-1 is
  240 wide -> the hero fell through the floor; guard, `coverEnd[]` and
  `kMaxBrokenBytes` raised to 240, `kMaxTileBodies` stays 128 since each room
  needs at most 66 bodies); `handleFlagpole` required the hero's right edge
  within 4 px of the pole centre while the solid flagpole base blocks him
  8 px short, so the threshold is now `poleX - 8.5f` (touching the base
  triggers the flagpole on every level); 4-2's solidTiles union inherited tile
  37 (hill fill) from 1-2's pipe patch, blocking the ending room's hill, so
  37 is discarded there. `pio test -e host_test`: **129/129 PASS** (4 new
  tests: `test_world41_layout_blocks_and_warps`,
  `test_world42_layout_rooms_warps_and_enemies`,
  `test_world43_layout_enemies_and_platforms`,
  `test_world44_layout_loops_and_boss_flow`; updated 3-4 retainer flow to the
  WORLD 4-1 card and nextLevel 3-4 -> 4-1; Worlds 3 and 4 added to the spawn
  guard). `pio run -e native|bench|esp32dev_ST7789|esp32dev_ILI9341` all
  SUCCESS: ESP32 RAM 64,940 B = 19.8 % (+208 B), Flash 881,701 B ST7789 /
  882,085 B ILI9341 = 67.3 % (+103,200 B over 3-4). Bench (zero frames over
  16.7 ms in all): `w41` 1320 frames final level=12 room=0 px=3672.80
  py=193.00 score=100 (flagpole/castle), `w42` 1900 frames final level=13
  room=4 px=450.00 py=193.00 score=8950 (ending castle time bonus), `w43`
  1200 frames final level=14 room=0 px=2466.80 py=193.00 score=950 coins=3,
  `w44` 1000 frames final level=15 room=0 px=2530.00 py=145.00 (title after
  the retainer message); regressions `w14`, `w23`, `w24`, `w31`..`w34`,
  `idle`, `walk`, `boss`, `ending` zero slow frames. Captures inspected
  (local `_ref/w4shots/sheet_w41.png`..`sheet_w44.png` and zoomed frames):
  4-1 start castle + wall, ? blocks, pipes, holes/coins, bonus room,
  staircase/flagpole/castle; 4-2 intro drop, underground start, ? blocks,
  pipes, gaps/lifts, exit elbow, warp zone mushroom ledges + beanstalk,
  bonus room, ending hill/staircase/flagpole/castle and the time bonus; 4-3
  mushroom ledges, pulleys + balance pairs, vertical lifts, `?` block,
  coins, flagpole/end wall/castle; 4-4 gray brick maze, lava, loop markers A
  and B, boss bridge + Bowser, bridge collapse, retainer lines and title.
  Verification is bench captures + host tests only; no human playthrough of
  World 4 yet.
- World 5 (5-1, 5-2, 5-3, 5-4): `_ref/tools/gen_tilemap_5_1.py`..`_5_4.py`
  decode the SMB1/MarioWiki maps into scenes `level_5_1` (208x30, main +
  bonus)..`level_5_4` (160x15) and `gen_level_data.py` emits
  `level_data::level_5_1`..`level_5_4`; the shared tileset stays **94 cells**
  (0 new tiles; earlier scene files and the tileset stay byte-identical).
  Engine additions: `LevelDef` tail fields `bulletFrenzyRoom/StartX/StopX` and
  `secondaryHardMode`; `World::stepBulletBillFrenzy` (5-3's two `$17` entries:
  one bill at a time, 32-tick cadence, 8-row SMB1 Y table, stop col 141);
  effective secondary hard (`secondaryHardMode || hardMode_`, SMB1
  `InitArea`) cuts the flame stream and Bowser breath timers by `$10` and uses
  `$60` flame move force; underwater platform carry
  (`standingOnPlatform`/`applyPlatformCarry`) so the 5-2 water lifts carry the
  swimming hero while land lifts still require `onGround`; `kMaxCoins`
  64 -> 80 (5-2 has 73 coins). `LevelId` World51..World54 (`Count = 20`),
  `nextLevel`/`advanceLevel` 4-4 -> 5-1 -> 5-2 -> 5-3 -> 5-4 -> title (5-4's
  retainer message resets the run, keeps session unlock/world select),
  world-select 5 -> 5-1, scene `kLevelVisuals` entries (5-1/5-2 foreground
  layers), viewer Enter cycle, native/bench `--level 5-1..5-4`/`51..54` and
  bench scenarios `w51`..`w54`. One stale 4-2 collision cell
  (`level_4_2::kRoomSolid4` local (18,12), tile 37 hill fill) regenerated from
  1 to 0, matching the documented 4-2 rule. `pio test -e host_test`:
  **143/143 PASS** (14 new World 5 tests + updated 4-4 retainer -> WORLD 5-1
  card and spawn guard). `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS: ESP32 RAM 65,196
  B = 19.9 %, Flash 975,789 B ST7789 / 976,153 B ILI9341 = 74.4/74.5 %. Bench
  (zero frames over 16.7 ms): `w51` 1240 frames final level=16 room=0
  px=3283.20 py=193.00 score=11250, `w52` 1500 frames final level=17 room=0
  px=2103.36 py=67.56 score=0, `w53` 1200 frames final level=18 room=0
  px=2546.80 py=193.00 score=900 coins=1, `w54` 1100 frames final level=19
  room=0 px=2130.00 py=145.00 score=0; regressions `idle`, `walk`, `w14`,
  `w23`, `w24`, `w31`..`w34`, `w41`..`w43` identical, `w44` same final with
  the WORLD 5-1 card at frame 995. Captures inspected (local `_ref/w5shots/`,
  62 frames + `w44_card_995.png`): 5-1 pipes/hole/StarBrick/hard row, cannons,
  warp pipe + bonus coins/TenCoinBrick/exit pipe, return pipe, stairs/pillar,
  flagpole/castle; 5-2 jumpspring/bricks, staircases/pillars, checkpoint +
  cannon, water room coral/whirlpool arrows/lifts/exit pipe (Cheep frenzy),
  Coin Heaven cloud floor/coins/RightPlatform/CloudExit drop; 5-3 ledges/coins/
  `?` block/2-tile lifts/Bullet Bills/flag/tall castle; 5-4 lava stepping
  stones/long fire bar/fast bar/coins/Podoboos/bridge + Lakitu Bowser + axe/
  lift, bridge collapse, retainer message and title. Verification is bench
  captures + host tests only; no human playthrough of World 5 yet and ESP32
  was built but not flashed with this build.
- World 6 (6-1, 6-2, 6-3, 6-4): `_ref/tools/gen_tilemap_6_1.py`..`_6_4.py`
  decode the SMB1/MarioWiki maps into scenes `level_6_1` (199x15 Night)..
  `level_6_4` (160x15 castle) and `gen_level_data.py` emits
  `level_data::level_6_1`..`level_6_4`; the shared tileset stays **94 cells**
  (0 new tiles; earlier scene files and the tileset byte-identical). Engine
  changes: `LevelDef` tail `lakituStopX = -1` (6-1 = 184: SMB1 row-13
  Stop_Frenzy ends Lakitu spawns/respawns near the end); `secondaryHardMode =
  true` on all four levels (SMB1 forces it for world > 5) and the remaining
  secondary branches (`initPlatforms` shrink, `stepBlooper` cadence, flying/
  water frenzy caps, red-Cheep spawn cap) now read `secondaryHard()`;
  capacities `kMaxPlatforms` 12 -> 16 (6-3 has 16), `kMaxEnemies` 36 -> 40
  (6-2 main has 39 entries with 28 Piranhas), `kMaxCoins` 80 -> 100 (6-2 has
  100 coins); `RoomGraph<5>` for 6-2's five rooms; `LevelId` World61..World64
  (`Count = 24`), `nextLevel`/`advanceLevel` 5-4 -> 6-1 -> 6-2 -> 6-3 -> 6-4
  -> title (6-4 retainer message resets the run, keeps session unlock/world
  select; SMB1 would show the WORLD 7-1 card, World 7 not implemented),
  world-select 6 -> 6-1, scene `kLevelVisuals` entries (6-1/6-2 foreground
  layers), viewer Enter cycle, native/bench `--level 6-1..6-4`/`61..64` and
  bench scenarios `w61`..`w64` (w64 bridge staging at (129,10) to avoid the
  col-131 Podoboo). `pio test -e host_test`: **157/157 PASS** (14 new World 6
  tests + updated 5-4 retainer -> WORLD 6-1 card and spawn guard). `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS: ESP32 RAM 66,300
  B = 20.2 %, Flash 1,059,777 B ST7789 / 1,060,145 B ILI9341 = 80.9 %. Bench
  (zero frames over 16.7 ms): `w61` final level=20 room=0 px=3106.39 py=193.00
  score=2100, `w62` level=21 room=0 px=3513.20 py=193.00 score=100, `w63`
  level=22 room=0 px=2729.20 py=193.00 score=100, `w64` level=23 room=0
  px=2066.00 py=145.00 score=0; regressions `idle`, `walk`, `w14`, `w23`,
  `w24`, `w31`..`w34`, `w41`..`w44`, `w51`..`w53` identical, `w54` same final
  with the WORLD 6-1 card at frame 1100. Captures inspected (local
  `_ref/w6shots/`, 67 PNGs + 4 contact sheets): 6-1 Night castle/hills/bushes/
  clouds, brick structures, Piranha pipe, staircase, Lakitus, flagpole/
  castle; 6-2 main pipes/bricks/staircases/checkpoint/flagpole/castle, bonus
  rooms, water room coral/whirlpools/lifts/exit pipe, Coin Heaven cloud floor/
  coins/RightPlatform/CloudExit drop; 6-3 ledges/2-tile lifts/pulleys/balance
  pairs/flimsy lifts/trampolines/Bullet Bills/flagpole/tall castle; 6-4 gray
  brick castle, lava/Bloober Bowser hammers, bridge collapse, retainer lines
  and title. Verification is bench captures + host tests only; no human
  playthrough of World 6 yet and ESP32 was built but not flashed with this
  build.
- World 7 (7-1, 7-2, 7-3, 7-4): `_ref/tools/gen_tilemap_7_1.py`, `_7_3.py`,
  `_7_4.py` decode the SMB1/MarioWiki maps into scenes `level_7_1` (192x30),
  `level_7_3` (237x15) and `level_7_4` (224x15); 7-2 reuses `level_2_2` (same
  SMB1 streams, 0 extra flash); `gen_level_data.py` emits
  `level_data::level_7_1`..`level_7_4`; the shared tileset stays **94 cells**
  (0 new tiles; earlier scene files and the tileset byte-identical). Engine
  changes: `LoopDef` tail `puzzle` + world-7 grouped loop tally in
  `World::handleLoops` (3 checks per puzzle, one loopback to the marker on
  the 3rd check when any missed, all-pass resets; legacy `puzzle == 0` keeps
  the immediate 4-4 behavior); `kMaxLoops` 4 -> 6 (7-4 has 6 loops);
  `kMaxCannons` 6 -> 16 (7-1 has 13 cannons incl. double stacks); new enemy
  `ParatroopaGreenFly` (SMB1 `$10`, level_data code 13) with wavy horizontal
  flight; `LevelId` World71..World74 (`Count = 28`), `nextLevel`/`advanceLevel`
  6-4 -> 7-1 -> 7-2 -> 7-3 -> 7-4 -> title (6-4's retainer message now shows
  the WORLD 7-1 card keeping power; 7-4's retainer message resets the run and
  keeps session unlock/world select; SMB1 would show the WORLD 8-1 card,
  World 8 not implemented), world-select 7 -> 7-1, `kLevelVisuals` entries
  (`World72` points at the `level_2_2` symbols), viewer Enter cycle,
  native/bench `--level 7-1..7-4`/`71..74` and bench scenarios `w71`..`w74`.
  `pio test -e host_test`: **170/170 PASS** (13 new World 7 tests + updated
  6-4 -> 7-1 flow and spawn guard). `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS: ESP32 RAM 66,516
  B = 20.3 %, Flash 1,124,037 B ST7789 / 1,124,413 B ILI9341 = 85.8 %. Bench
  (zero frames over 16.7 ms): `w71` 1240 frames final level=24 room=0
  px=2963.20 py=193.00 score=11250, `w72` 1150 level=25 room=2 px=450.00
  py=193.00 score=8450, `w73` 1260 level=26 room=0 px=3666.80 py=193.00
  score=100, `w74` 1400 level=27 room=0 px=3122.00 py=145.00 score=0;
  regressions `idle`, `walk`, `w14`, `w23`, `w24`, `w31`..`w34`, `w41`..`w44`,
  `w51`..`w54`, `w61`..`w63` identical, `w64` same numeric final with the
  WORLD 7-1 card at frames 1000/1060/1099. Captures inspected (local
  `_ref/w7shots/`, 95 PNGs/sheets): 7-1 cannons/pipes/bonus coins/trampoline/
  flagpole; 7-2 water wave/coral/Cheep/Blooper/ending flagpole-castle; 7-3
  bridges/coins/Koopas/flying green Paratroopa/tall castle; 7-4 gray castle/
  lava/Podoboos/lifts/fire-bar pit/Hammer Bro Bowser bridge/retainer lines/
  title. Verification is bench captures + host tests only; no human
  playthrough of World 7 yet and ESP32 was built but not flashed with this
  build.
- World 8 (8-1, 8-2, 8-3, 8-4): `_ref/tools/gen_tilemap_8_1.py`..`_8_4.py`
  decode the SMB1/MarioWiki maps into scenes `level_8_1` (389x30), `level_8_2`
  (227x30), `level_8_3` (229x15) and `level_8_4` (392x15); `gen_level_data.py`
  emits `level_data::level_8_1`..`level_8_4`; the shared tileset stays **94
  cells** (0 new tiles; earlier scene files and the tileset byte-identical).
  Engine changes: `TileMapGeneric::width/height` widened `uint8_t` ->
  `uint16_t` in PixelRoot32-Game-Engine (branch `feat/tilemap-16bit-dimensions`,
  commit `604313d`, engine `native_test` 1907 succeeded / 8 skipped; the 1.18.0
  release is pending publish and `@^1.17.0` resolves to it once published).
  Game-side: `rebuildForLevel()` syncs the tilemap/foreground width/height from
  the exported RoomLayer after `initTilemap()` (the generated `MAP_WIDTH`
  remains `uint8_t`), `buildTileBodies` guard raised to 392 with
  `coverEnd[392]`, masks `kMaxMaskBytes` 1459 / `kMaxBrokenBytes` 730,
  `kMaxEnemies` 40 -> 64, level-data x fields and runtime tile columns
  (`Block.tx`, `Coin.tx`, `Enemy.spawnX`, `Trampoline/Lava/FireBar/Podoboo/
  Current/Coral/Cannon.tx`, `Bridge.x/width`, `Axe.tx`) -> `uint16_t`,
  `enterRoom` `toX` -> `uint16_t`; `LevelId` World81..World84 (`Count = 32`),
  `nextLevel` 7-4 -> 8-1 -> 8-2 -> 8-3 -> 8-4 -> 1-1, `advanceLevel` cards
  7-4 -> WORLD 8-1, 8-1 -> 8-2, 8-2 -> 8-3, 8-3 -> 8-4 (power kept), world-select
  8 -> 8-1; D5 `initPlatforms()` in `performLoopback`; D6 `secondaryHard()`
  for cannon cadence and Hammer Bro walk/throw/air timers (Goomba->Buzzy stays
  primary `hardMode_`); D7 `touchesLava()` platform exemption (8-4 lift over
  lava); D8 non-sub other-room death respawns at that room's warp arrival with
  `roomMusic()` (8-4 water: pipe B, Underwater); D12 `enterRoom` disarms loop
  triggers behind the arrival column. `kLevelVisuals` entries, viewer cycle
  `... 7-4 -> 8-1 -> 8-2 -> 8-3 -> 8-4 -> 1-1`, native/bench
  `--level 8-1..8-4`/`81..84`, bench scenarios `w81`..`w84`. `pio test -e
  host_test`: **182/182 PASS** (12 new World 8 tests + updated World 5/6/7
  progression/spawn/loop/timing tests). `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS: ESP32 RAM 72,764
  B = 22.2 %, Flash 1,283,133 B ST7789 / 1,283,509 B ILI9341 = 97.9 % (27 KB
  free, tight). Bench (zero frames over 16.7 ms): `w81` 2500 frames final
  level=28 room=0 px=6114.02 py=193.00 score=12700, `w82` 1300 level=29
  px=3555.20 py=193.00 score=5450, `w83` 1300 level=30 px=3586.79 py=193.00
  score=5150, `w84` 1500 level=31 px=4642.00 py=144.99 score=0 (bridge collapse
  + 5-line Princess ending); regressions `idle`, `walk`, `w14`, `w53`, `w73`
  identical, `w74` now lands on the WORLD 8-1 card/level 28. Captures
  inspected (local `_ref/w8shots/final/`): 8-1 bricks/pipes/bonus rooms/emerge/
  pillars/flagpole and the wide col-368 check; 8-2 cannons/trampoline/ten-coin/
  bonus/emerge/stairs/flagpole; 8-3 cannons/wall/Piranhas/Hammer Bros/end pit/
  tall castle; 8-4 lift/pipes/exits/water fire bars + Bloopers/side exit/flame
  window/bridge + real Bowser/axe/5-line ending and the wide checks beyond
  column 255. Verification is bench captures + host tests only; no human
  playthrough of World 8 yet, ESP32 built but not flashed with this build, and
  publishing engine 1.18.0 remains.
- Player animation adoption (iso tilemap demo pattern): `assets/PlayerSprites.{h,cpp}`
  wraps the Mario banks into `PlayerFrame{ sprite, flipX, footY }` tables and
  `drawPlayer` resolves poses instead of the old duplicated small/big
  `if/else`; walk/run frames use `PlayerState::animDistance` (rules accumulate
  `|vx|` while grounded and not skidding, reset on grow/shrink/flag/axe/level
  start). `pio test -e host_test`: 101/101 PASS (new
  `test_player_animation_distance_tracks_ground_travel`); `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS (ESP32 RAM 62,332 B
  = 19.0 %, Flash 601,697 B / 602,057 B = 45.9/45.9 %); all 31 bench scenarios
  (30 existing + `w14`) zero frames over 16.7 ms and all 31 final states
  identical to the pre-change baseline. Captures inspected
  (`%TEMP%\opencode\player_anim\zoom_walk.png`, `zoom_run.png`, `zoom_misc.png`):
  walk frames advance by distance (hero at 32..80 px), run/jump poses in air
  and on ground, idle and big-hero slide start render with the same feet
  baseline as before.
- Player pose verification and host coverage: `assets/PlayerPoses.h` holds the
  engine-free pose enum, small/big bank frame enums and frame counts, the
  `kFrameDistancePx` distance index and `resolvePoseFrame` ->
  `PoseFrameSelection{ big, spriteIndex, flipX, footY }`, so the new
  `test/test_player_pose` suite pins selected bank/index, foot baseline,
  mirroring, Dead/Crouch bank forcing and distance wrapping without pulling
  the engine or renderer headers; `PlayerSprites.{h,cpp}` only binds the
  selected index to `kMarioSmall`/`kMarioBig`. New bench scenarios cover the
  previously code-only poses: `anim` runs small and big reversals (skid
  frames) then adds lava under the big hero for the dying pose, and `climb`
  replays the vine script switching to the big hero on the block before
  holding Up. `pio test -e host_test`: 103/103 PASS (`test_player_pose` adds
  2 tests); `pio run -e native|bench|esp32dev_ST7789|esp32dev_ILI9341` all
  SUCCESS (ESP32 RAM 62,332 B = 19.0 %, Flash 601,649 B / 602,009 B =
  45.9/45.9 %); 31 existing bench scenarios keep their final states and
  `anim` (238.28/115.74 h=31 big=1) / `climb` (130.00/-18.00 h=31 big=1) show
  zero frames over 16.7 ms. Captures inspected: small and big skid frames
  (frames 88/188, mirrored left), small-bank Dead frame on the ground and
  mid-air even while `big=1` (frames 230/255), and big climb frames
  (frames 300/340, alternating).
- `pio run -e native` builds; the native window runs (`--level 1-2` / `--level
  1-3` starts World 1-2 / 1-3) and screen captures show the HUD, tilemap, hero
  and sprites rendering with the expected palette.
- `pio test -e host_test`: 95/95 cases pass (including World 1-3 layout/objects/
  enemy table/platforms/checkpoint/flagpole/title, World 1-2 pipe A/B/C/D
  warps, coin-room round trip, moving platforms move/wrap/carry, brick break
  revision, 1-2 flagpole/clear, 1-1 -> 1-2 -> 1-3 progression and 1-3 -> title,
  crouch-slide physics and blocked stand-up under the 1-2 overhang; the 1-1
  block contents, enemy table/pair spawn, Starman brick/invincibility, bonus
  room bricks and fireworks; the 1-2 fidelity batch: ? row and item bricks
  (B-coins/B-power/B-star/B-1up, ceiling 1-Up), coin-room 17 coins + ten-coin
  brick, exact 1-2 enemy table/groups/end room, red Koopa ledge turn, Piranha
  Plant emerge/sink cycle, pipe-presence rule, no-stomp hurt and fireball /
  Starman kills; the 1-2 pipe intro: input ignored, auto-walk into the
  pipe A mouth with no input, slide/hide, control returned underground; and
  the single-player flow: title, WORLD card, Game Over -> title, A+Start
  continue/new game reset and the halfway checkpoint respawn on 1-1 col 80
  and 1-2 col 96; athletic platform kinds horizontal/flimsy/balance with
  rider carry; Paratroopa green hop, red hover, wing loss -> green Koopa;
  jumping-board landing cycle (16-tick compress/rebound, sunk 16 px with the
  plate, horizontal speed frozen, launch -7 px/tick, fresh A press on stages
  2-4 -> -12 px/tick, A held from before the landing does not boost, two-tile
  solidity and the 16 px landing window); castle hazards: lava surface kill
  (also beside/above the pool safe), fire-bar 0x28 spin state clockwise /
  counter-clockwise, 6/12 ball counts and long-vs-short outer contact,
  Podoboo -7 leap with ~224 px apex and hide/re-leap, Bowser flame 1.25 px/tick
  left travel + row drift/stop + off-screen deactivation, Starman ignoring
  fire bars, Podoboos and flames); boss room: patrol clamp, jump phase and
  landing reload, 64-tick flame breath (targets 144/128/112/144), five
  fireball hits with 5000-point award and fake/real identity per world,
  contact hurt/Starman, axe start, bridge one-tile-per-4-ticks right-to-left
  collapse, boss fall to Y >= 224 -> CastleMessage, fireball-defeated boss
  skipping the collapse, hammers in worlds 6-8 with no breath in 6-7, world 8
  real Bowser using both); castle clear / ending: Retainer three-line message
  with 48-tick line timing -> next level card, world-8 Princess five-line
  ending waiting on the last line, B unlock of Hard Mode + title B world
  selector 1..8 (wrap), Start with world select + Hard Mode flag, locked
  title ignoring B; underwater: stroke -2 with 0x20 timer and 0x0D/0x0A
  rising/falling forces, timer-expired-while-rising blocks a new stroke,
  surface stroke zeroed at y < 20, 1.5 px/tick swim cap with walk accel,
  Goomba stomp hurts underwater / still squashes on dry land / Starman kills,
  current 1 px pull every other tick toward the centre (oscillates there, none
  outside the extent), current stroke -1 with 0x04/0x09 forces + 0x10 pull
  and +-1 clamp, coral rectangle solid inside and open outside; Cheep-cheeps
  and Blooper: leaping red fish spawn y=248/vy=-5/gravity 0x0D/256/max fall 5,
  side+offset by spawn column parity and offset table, 3-in-air cap with a
  deferred fourth spawn, stomp squashes + scores, gray/red swim speeds
  0.25/0.5 px/tick and +-15 px wave at 0.125 px/tick, Blooper 8-tick speed
  ramp 0->1->2->1->0, float-down to 16 px above the hero, steer toward the
  hero every 64 ticks, top clamp at y=0x20; Buzzy Beetle / Hard Mode: stomp
  to shell (14 px), kick speed 3 px/tick, stomp stops a moving shell,
  fireball spent with a bump and Buzzy alive while the same fireball kills a
  Goomba, Hard Mode loads all 16 1-1 Goombas (singles and groups) as Buzzy
  Beetles with the 1 Koopa unchanged, 0.75 px/tick walk speed, 1-2 room 1
  lifts narrowed 64 -> 32 px from the same left edge, flying Cheep cap 4
  with a deferred fifth, Blooper steering within 16 ticks; Hammer Bro: first
  tick hop from the ground at -6 px/tick (gravity `0x3D/256`, air lock 32
  ticks, jump timer `$C0`+), throw timer `$30` with a 14-tick hold then launch
  at vx -1 (facing the hero) and vy -2, gravity `0x10/256`, hammer hurts and
  bounces off the hero / Starman bounces with no damage, landing back on the
  ground, shimmy +-0.25 px/tick then -0.5 charge left after the 2688-frame
  walk timer, Hard Mode `$1C` throw timer / 1680-frame walk timer / `$37` air
  lock with spawn col/row bits and both members of a pair firing, stomp
  tumbles it off-screen and fireballs kill it; Lakitu/Spiny: spawn 32 px past
  the right edge at `$20`, idle `(0x15-16)/16` drift, walking hero speed 2.0
  px/tick, egg skipped while the hero is above `$2C`, egg spawn at the cloud
  - 8 px with `$FD` launch / `$20/256` gravity / reloaded `$80` timer, squashed
  Lakitu -> Inactive -> respawn at the right extent, flagpole phase freezes
  position and egg timer; egg rises then falls and hatches on the 1-1 floor
  into a 0.5 px/tick Spiny walking toward the hero, stomping hurts while the
  Spiny stays in Walk, fireballs kill it, bumping the col-21 row-9 block kills
  a Goomba on top and leaves the Spiny; Bullet Bill / Turtle Cannon: cannon
  solid at (14,12), first tick launches a bill at x=224 / y=193 facing the
  hero at 1.5 px/tick with no vertical drift over the cannon, 80-tick second
  shot at x=224 while the first sits at x=104 and a Hard Mode timer of 40, a
  hero 14 px left of the barrel or standing on top suppresses the shot (no
  bill, no sound) with the timer reset, moving away fires the other way;
  fireball spent with Bump while the bill lives, stomp -> Squashed straight
  down -> Dead without horizontal drift and the hero bounces, Starman kills,
  off-screen bill erased, flagpole freezes the timer and bill position, and
  underwater skips cannons; Beanstalk/vine block + Coin Heaven: bump at
  (10,11) marks the block Used, spawns a vine at base y=176 targeting 192 px,
  grows 4 px in 8 ticks, a second bump does not add a vine, full growth
  clamps at top y=-16, pressing Up away from a vine does nothing, standing on
  the block centred on the vine and pressing Up grabs and climbs 1 px/tick
  with x snapped, Down moves back 1 px/tick and A jumps off; climbing off the
  top (`feet <= 0`) warps to 1-1 room 2 (Athletic sub-room, drop at column 2)
  and loads 10 extra coins so coinCount is 29, overlapping a room-2 coin
  awards it, falling past y=256 exits to room 0 on top of the used vine block
  (base top 176) with the vine restored; a zero-height vine cannot be
  grabbed, Down to the base dismounts onto the block, normal-room pit death
  still triggers, and 1-2 room 1 enters room 4 with 44 coins total and exits
  back onto its vine block; items: one active item at a time — a coin block
  leaves the active item in place, bumping a second power-up block removes the
  previous item (active count stays 1, the new type wins), and released
  Mushroom/1-Up/Starman always start to the right (SMB1; a wall reverses
  them) while the Fire Flower stays stationary; SMB1 hurtboxes (small hero
  10x12, big 12x24, crouch 12x12, Goomba 10x6, Koopa 12x12, Hammer Bro 8x24,
  movement boxes unchanged); combat scoring: fireball kills award Goomba 100, Koopa 100,
  Piranha Plant 200, Cheep-cheep 200, Blooper 200, Spiny/egg 200, Lakitu 200,
  Paratroopa 400, Hammer Bro 1000 while Buzzy and Bullet Bill spend the
  fireball with no score and survive, block bumps award Koopa 100 and Hammer
  Bro 1000, Starman contact awards Goomba 100 and Hammer Bro 1000 without
  advancing the stomp chain, the Goomba stomp chain awards 100 then 200 and
  resets on landing, a Paratroopa stomp awards 400 flat and demotes it to
  Koopa, and the shell bulldozer chain awards 500/800/1000/2000/4000/5000/8000
  then a 1-UP on the eighth enemy with the chain reset on a fresh kick; time
  and pause: `hurryUp()` false at 100 and true at 99 units, Time Up on a big
  hero enters Dying with the death sound/music, respawns with 2 lives and
  timeLeft 400; Start pauses on an edge with Sfx::Pause, holding Start or
  holding right+run+jump for 30 ticks freezes time, hero and enemy, releasing
  and pressing Start again unpauses (resume tick also frozen), then the timer
  counts down and the Goomba moves, and Start on the title still starts the
  game; the `pause` bench scenario (timer 99) holds px=37.01 across frames
  10..49 while inputs stay held, resumes at frame 50 (two fixed steps on that
  frame) and ends at px=76.40 with the `%TEMP%\opencode\pr32cap\t18\pause_sheet.png`
  captures inspected: frame 20 paused at TIME 099 next to the first hill,
  frame 79 running at TIME 098 further right; the 20 existing bench scenarios
  matched the T17 base commit).
- General SMB1 fidelity batch closeout (T19): `pio test -e host_test` 86/86
  PASS (`test_rules_physics`, `test_rules_world`, `test_smoke`); `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS (ESP32 RAM
  62,180 B = 19.0 %, Flash 549,201 B = 41.9 % / 549,577 B = 41.9 %); all 27
  bench scenarios ran with zero frames over 16.7 ms and final states: idle
  34.00/192.99 s0 c0; walk 296.89/268.24 s0; runjump 596.00/192.99 s300 c1;
  bonus 1282.28/192.99 s1900 c9; full 724.00/153.13 s200; auto level1/room1
  201.55/281.74 s17350 c1; w12 324.00/192.99 s100; underground 324.00/192.99
  s300; slide 1260.99/176.99 big; crawl 1291.90/181.31 big; star
  1916.93/176.99 big s1000; fireworks 3267.20/193.00 s21550; title
  34.00/192.99; trampoline 162.00/172.99; castle 34.00/193.00; boss
  914.00/161.00; ending 914.00/160.99; underwater 928.00/128.99 s200 c1;
  leaping 322.00/192.99; water 896.00/70.50; buzzy 381.61/161.29 s300 c1;
  hardmode 2386.00/117.93 s100; hammerbro 82.00/193.00; lakitu
  431.89/192.99; bulletbill 34.00/193.00; vine 199.43/192.99 s1400 c7; pause
  76.40/192.99. Closeout capture sheet
  `%TEMP%\opencode\pr32cap\t19\closeout_sheet.png` inspected (16 tiles:
  trampoline f22, castle f30, boss f170, ending f356, underwater f90, water
  f35, leaping f60, buzzy f120, hardmode f70, hammerbro f60, lakitu f180,
  bulletbill f45, vine f660, pause f20, star f90, title f5): title and HUD,
  flat overworld/castle/underwater/Coin Heaven palettes, hazards, walkers,
  items, score popups, the Princess ending and the paused frame all render as
  expected.
- Native frame pacing: `pio test -e host_test` 89/89 PASS (3 new `FixedStep`
  tests: rounded vsync jitter stays 1 tick, 1/2/3-tick catch-up, stall surplus
  dropped and reset clears error); `pio run -e native|bench|esp32dev_ST7789|
  esp32dev_ILI9341` SUCCESS (ESP32 RAM 62,188 B = 19.0 %, Flash 549,245 B =
  41.9 % / 549,621 B = 41.9 %); bench `idle` 34.00/192.99 and `walk`
  296.89/268.24 unchanged; native `[FPS]` logs from the focused 1-1
  playthrough (Right+X+Jump, `%TEMP%\opencode\fps_final_paced_play.log`):
  60.0 fps per second after the startup frame, intervals 15.0-18.7 ms,
  `long>20ms=0`, `ticks[0..5]=0/61/0/0/0/0`; before the fix: 53-58 fps,
  16-24 long frames/s, ticks ~16/14/23 across 0/1/2.
- SMB1 hurtboxes and power-up direction: `pio test -e host_test` 90/90 PASS
  (`test_item_release_direction_always_right`, `test_smb1_player_and_enemy_hurtboxes`,
  and the existing contact/stomp tests re-anchored to the compact boxes);
  `pio run -e native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS
  (ESP32 RAM 62,188 B = 19.0 %, Flash 549,813 B / 550,189 B = 41.9/42.0 %);
  all 27 bench scenarios ran with zero frames over 16.7 ms; only `walk`
  (299.89/259.25), `bonus` (1794.61/192.99 s2400 c11) and `auto` (level1/room1
  204.05/281.74 s17350 c1) changed vs T19, all other scenario end states are
  identical.
- Broken-brick corner bump fix: `pio test -e host_test` 91/91 PASS
  (`test_broken_brick_does_not_swallow_corner_bump`, RED before the
  `BlockState::Broken` skip in `handleCeilingBump`); `pio run -e
  native|bench|esp32dev_ST7789|esp32dev_ILI9341` all SUCCESS (ESP32 RAM
  62,188 B = 19.0 %, Flash 549,825 B / 550,201 B = 41.9/42.0 %); all 27 bench
  scenarios kept the same final states as the hurtbox run with zero frames
  over 16.7 ms.
- Benchmark tool (`pio run -e bench`, `src/platforms/bench.h`): deterministic
  scripted scenarios (`idle`, `walk`, `runjump`, `bonus`, `full`, `w12`,
  `underground`, `slide`, `crawl`, `star`, `fireworks`, `title`, `trampoline`, `castle`, `boss`, `ending`, `underwater`, `leaping`, `water`, `buzzy`, `hardmode`, `hammerbro`, `lakitu`, `bulletbill`, `vine`, `pause`), a closed-loop `auto` bot, `--level`/`--room`/`--teleport`
  start options and `--realtime --window` pacing probe; per-frame CSV,
  framebuffer PPM captures and per-section timings
  (`-DSUPER_PIXELROOT_PROFILE`). After the
  optimizations (measured at 256×240) the fixed-frame bench reported zero
  frames over 16.7 ms, the idle frame was pixel-identical to the
  pre-optimization capture, and every scenario ended at the same player
  position/score/coins; on the current 240×240 canvas `idle`/`runjump`/`full`
  keep the same end state, `walk` shifts with the narrower enemy activation
  window, and 240×240 overworld/bonus captures were inspected. World 1-2
  bench runs (`w12`, `underground`): zero frames over 16.7 ms, update 13-16 us,
  draw 150-158 us, 74 entities / 69 tile bodies in the underground.
- World 1-2 visuals (bench PPM captures inspected): Start room (castle,
  horizontal pipe + tall pipe, sky/clouds, `WORLD 1-2` HUD), underground
  (ceiling gap, bricks, 5 `?` blocks, pipes, floor), moving platforms drawn
  over the pits, pipe D brick platform with the two Goombas and the pipe,
  warp zone (`WELCOME TO WARP ZONE!`, digits 4/3/2, three pipes), coin room
  (bricks, 17 coins, exit pipe), End room (pipe D, hard-block staircase,
  flagpole, castle) and the flagpole slide (400 popup, score, slide pose).
  `w12` enters the underground from the start pipe in the engine-driven scene;
  `runjump` from the End room reaches `LevelComplete` via the flagpole.
- World 1-2 fidelity batch (bench PPM captures inspected from room 1 and
  room 2 starts and `--teleport`): Piranha Plant out of pipe B at col 103
  (red spotted head, white teeth, green stem/leaves over the pipe mouth, hero
  at col 97); red Koopa Troopa walking left on the floor segment at col 146
  with the four orange lifts at cols 139..142 / 154..157; staircase at cols
  133..137 with the two group Goombas on its steps; coin room with the 9
  bottom-row + 8 middle-row coins and the brick platform (ten-coin brick at
  local (12,9)); End room pipe D and floor. `underground` and `w12` bench
  runs: zero frames over 16.7 ms (underground update 12 us / draw 162 us;
  `w12` update 2 us / draw 145 us). Game-flow screens (`title` bench scenario,
  captures inspected): title at frame 5 (`SUPER PIXELROOT / 1 PLAYER GAME /
  PRESS START`), `WORLD 1-1 / MARIO X3` card at frame 20 after Start at frame
  10, and level 1-1 playing by frame 160. 1-2 pipe intro (`idle --level 1-2`, zero
  input): captures at frames 15/40/52 show the hero auto-walking right from
  the castle toward the pipe and walking into its mouth, and by frame 80 (and
  the end of the 100-frame run) the game is in the underground room — the
  intro plays without any input.
- Crouch-slide harness (`slide`, `crawl` in the bench): big hero runs at the
  1-2 low overhang (cols 54..55); `slide` crouches at x=823 and coasts under,
  releasing Down mid-gap and staying crouched until x=899 where he stands up
  again (h=31); `crawl` stops at the wall (x=852), crouches and crawls under at
  0.75 px/frame, standing at x=909. Both end past the overhang standing.
  Mid-gap bench captures inspected (crouched sprite under the bricks).
- World 1-1 fidelity batch (bench PPM captures inspected): `star` (big hero
  at the star brick (101,9)) turns the brick into a used block, the Starman
  bounces along the floor, the `1000` pickup popup shows, the hero flashes
  between the normal and fire palettes, and the scenario ends with score 1000;
  `fireworks` (timer 393 at the pole) fires three bursts around the castle
  with `500` popups and ends at score 21550 (400 flagpole + 393×50 time +
  3×500). The `auto` bot now clears 1-1 and enters 1-2 (`level=1 room=1`) in
  3600 frames.
- Single ToolSuite tilemap project `assets_src/tilemap/superpixelroot/` with
  scenes `level_1_1` and `level_1_2` sharing one tileset, saved by
  `pr32-assetgen tilemap-save` and exported from the ToolSuite app (Export As,
  namespace `superpixelroot`, palette Background, Flash on) to
  `superpixelroot_level_1_1.{h,cpp}` and `superpixelroot_level_1_2.{h,cpp}`
  (`SUPERPIXELROOT_LEVEL_1_2_ROOMS` = 4 rooms); the unused
  `superpixelroot_tilemap_palette.h` batch artifact was deleted.
- Scripted keyboard playthrough in the native window (captured frames in the
  local, not committed `_ref/tools/`): walk/run/jump cycles with the new sizes,
  camera scrolling, block bump from below (question block becomes used block,
  mushroom emerges and walks), power-up pickup (1000 popup, grow to big hero),
  Goomba spawn/walk/stomp/damage, HUD score/time updates.
- Bonus room: it is Room 1 `(48,15,16,15)` of the single 211×30 `level_1_1`
  scene tilemap, painted below the overworld where the reference sheet puts
  it (the scene draws the same tilemap shifted by the Room origin and builds
  its tile bodies from the Room rect). On the 240×240 canvas the room's
  rightmost wall column (col 15) sits off-screen; the exit pipe (cols 13..14)
  stays fully visible at the right edge. Starting the scene in the bonus room
  (temporary debug start, reverted before the final build) renders it from
  the shared tilemap with the shared 4bpp palette: maroon/crimson bricks,
  yellow coin squares, green two-tone pipes, gray/charcoal floor; the hero
  walks on its floor bodies, collects the 19 coins, enters the exit pipe and
  returns to the overworld at the return pipe (captured at the flagpole/castle
  section, score 4350, coins 19). The 240×240 bench captures show the same
  room at the right edge (`bonus` scenario).
- All `src/generated/` files were re-exported from the ToolSuite tools
  (`feature/visual-redesign`): the shared tilemap project (scenes `level_1_1`
  with 2 Rooms and `level_1_2` with 4 Rooms), the five sprite sheets (the items
  sheet now also carries the Starman `star` sprite), the six music headers
  (`smb_star` added via `pr32-assetgen music-export`) and the SFX bank.
- Asset regenerations and preview sheets were checked out of band (stored under
  the local `_ref/tools/`, not committed).

Known limitations / not verified:

- Audio (music loops and the 16-effect SFX bank with the `Nes` profile) has not
  been auditioned by ear.
- World 1-2 warp-zone pipes 4/3/2 are geometry only (no warp-zone worlds yet).
- World 1-1 fidelity batch (Starman, star brick, exact block contents/enemy
  table, SMB1 pair spawn rule, bonus-room bricks, fireworks) is covered by the
  host tests and the `star`/`fireworks` bench captures, not by a human
  playthrough; the SMB1 five-enemy-slot drop (in a full star run the pair at
  col 131 yields one Goomba) is not replicated; the `smb_star` music and the
  Firework SFX were not auditioned by ear.
- World 1-2 fidelity batch (item ? / brick contents, coin-room 17th coin and
  ten-coin brick, exact enemy table/groups/end room, red Koopa ledge turn,
  Piranha Plants) is covered by the host tests and bench captures, not by a
  human playthrough; Piranha Plants are now clipped behind the pipe art by the
  foreground pipe layer and stay hidden while the hero is on/over the pipe
  (best-effort SMB1 rule); the coin room
  has no enemies (SMB1 bonus room page 2 has none).
- World 1-3 is covered by host tests/bench captures, not a human playthrough:
  the scripted `w13` bench run dies on the sky islands (soak), and the flagpole
  completion is proven in the host tests plus the end-area teleport capture; the
  horizontal lifts use the port's constant-speed wrap model (the SMB1
  `XMovingPlatform` 52.5 px left/right sweep approximated by a 3-tile window),
  and the hard-mode-only `$17` frenzy entries are not loaded.
- World 1-4 is covered by host tests/bench captures, not a human playthrough:
  the scripted `w14` bench run dies in a lava pit (soak); the bridge/axe
  collapse, retainer message to title, hidden coin blocks, lift and flame
  stream/boss gate are covered by host tests plus the start-area/boss-room
  teleport captures; the Bowser's Flame stream uses a deterministic
  `FlameYPosData` cycle in place of SMB1's LFSR and the hard-mode-only fire
  bars at (23,6), (37,6), (80,4), (92,9) and Podoboos at (27,11), (33,11) are
  not loaded (same `$17` convention as 1-3).
- World 2-4 is covered by host tests/bench captures, not a human playthrough:
  `w24` stages each landmark and grabs the axe deterministically (no soak
  death); the bridge collapse, retainer message and title return are covered
  by host tests and captures; the Bowser's Flame stream uses the deterministic
  `FlameYPosData` cycle; the small vertical lifts use the port's 0.5 px/tick
  wrap model (rows 1..13); the hard-mode-only `$4x` fire bars and Podoboos
  are not loaded; ESP32 was built but not flashed with this build.
- World 3 (3-1..3-4) is covered by host tests/bench captures, not a human
  playthrough: `w31`..`w34` stage each landmark and clear the room walkers at
  the first teleport so the staged teleports stay deterministic (enemy tables
  and warp/flow logic are covered by the host tests and the first 100
  scripted frames); 3-3's balance ropes are drawn dynamically by the scene
  between the pulley bar and each platform top (the rope tile is only used in
  the generator meta); `kMaxEnemies` is exactly 36 in 3-2 and `kMaxPlatforms`
  is exactly 12 for 3-3's 11 lifts; 3-3's conveyor of `$28` horizontal lifts
  uses the same constant-speed 3-tile-left-window wrap model as earlier
  levels; hard-mode-only enemy entries are not loaded; ESP32 was built but
  not flashed with this build.
- World 4 (4-1..4-4) is covered by host tests/bench captures, not a human
  playthrough: `w41`..`w44` stage each landmark and clear the room walkers at
  the first teleport so the staged teleports stay deterministic (enemy tables
  and warp/flow/loop logic are covered by the host tests); the host suite does
  not run the engine mover, so the 4-4 loop tests stage the hero on the
  trigger column while `w44` walks the row-6 plateau, lower corridor, tunnel
  floor and middle walkway for real; 4-2's warp-zone pipes 8/7/6 are geometry
  only (they lead nowhere, consistent with 1-2's warp zone), the BeanStalk and
  `WarpZoneObject` are decoration (capped at the World 5 scroll warp outside
  the room); 4-2's ending room and 4-1's bonus room are copies of the shared
  1-1 ending / underground bonus rooms; the 4-1 start/end wall and 4-3 end wall
  are non-solid background-layer castle tiles matching the SMB1 maps; the
  hard-mode-only `$4x` enemy entries are not loaded; ESP32 was built but not
  flashed with this build.
- World 5 (5-1..5-4) is covered by host tests/bench captures, not a human
  playthrough: `w51`..`w54` stage each landmark and clear the room walkers at
  the first teleport so the staged teleports stay deterministic; 5-2's main
  room ships as Overworld (the SMB1 day-snow palette is not modeled) and its
  water frenzy stop lies beyond the 64-col water room (`stopX -1`); 5-2 has 73
  open coins by the SMB1 decode (MarioWiki lists 71 open-air); 5-3's Bullet
  Bill frenzy starts once the camera reaches col 18 (`cameraX >= startX*16`)
  and its lifts are 32 px wide per SMB1 SecondaryHardMode; 5-4 loads all 23
  `E_CastleArea3` entries (11 fire bars, 6 Podoboos) with the secondary-hard
  flame parameters while 2-4 Normal keeps its 6 bars/2 Podoboos (2-4 Hard Mode
  still lacks the `$4x` entries); 5-4's chain (140,9) and in-room retainer
  col 153 stay blank in the tilemap (meta only, same as 2-4/4-4); ESP32 was
  built but not flashed with this build.
- World 6 (6-1..6-4) is covered by host tests/bench captures, not a human
  playthrough: `w61`..`w64` stage each landmark and clear enemies before
  landmarks; 5-4's retainer message now advances to the WORLD 6-1 card; 6-2
  uses the 32 px SecondaryHardMode widths (water lifts, Coin Heaven
  RightPlatform maxCol 94, 94-wide heaven room) and counts its 12 page-6
  ceiling bricks as blocks (kBlocks 109, same convention as 4-1's page-6 bonus
  room with 36 blocks); its 100 coins and 28 Piranhas required the `kMaxCoins` 100 and
  `kMaxEnemies` 40 capacity bumps; 6-3 respawns at `checkpointX 97` because
  SMB1 page col 96 is open sky, uses `dir = -1` on its two `$25` vertical
  lifts (SMB1 starts them up), `xOffsetPx 8` on its balance pairs, and starts
  the row-13 Bullet Bill frenzy at column 104 (`cameraX >= 104*16`);
  6-4 loads all 18 `E_CastleArea1` entries under SecondaryHardMode with the
  Bloober fake Bowser (hammers, no flame breath) and its retainer message
  returns to the title (SMB1 would show the WORLD 7-1 card; World 7 is not
  implemented); the 6-3 balance/flimsy/vertical lifts keep the port's
  constant-speed / force stand-ins from earlier levels; ESP32 was built but
  not flashed with this build.
- World 7 (7-1..7-4) is covered by host tests/bench captures, not a human
  playthrough: `w71`..`w74` stage each landmark and clear enemies before
  landmarks; 6-4's retainer message now advances to the WORLD 7-1 card; 7-1
  loads all 13 cannons (6-slot SMB1 firing ring not modeled: every cannon
  fires on the port's cadence) and keeps the decode view of its bonus room
  (11 object bricks; ceiling and raised floor as terrain); 7-2 reuses the
  2-2 scene and omits the never-spawning raw `(1,71,10)` Blooper; 7-3 has the
  corrected 8-cell staircase and the Alter2 `$42` foreground wall in its own
  scene while the older `level_2_3` keeps its 24-cell + 1-solid deviation;
  7-3's `$10` flying Paratroopas use the new `ParatroopaGreenFly` behavior;
  7-4's grouped loops use fixed marker destinations (28,10)/(96,13) rather
  than SMB1's -64-column landing and derived trigger columns (47/63/79,
  111/127/143; not emulator-observed), its chain (204,9) and retainer col 217
  stay blank in the tilemap (meta only), and its retainer message returns to
  the title (SMB1 would show the WORLD 8-1 card; World 8 is not implemented);
  7-4's two flimsy lifts keep the port's fall profile (shared with 3-3/6-3)
  rather than SMB1's `$7f`/max-2 curve; ESP32 was built but not flashed with
  this build.
- World 8 (8-1..8-4) is covered by host tests/bench captures, not a human
  playthrough: `w81`..`w84` stage each landmark and clear enemies before
  landmarks; 7-4's retainer message now advances to the WORLD 8-1 card; 8-1's
  389-column main room and 8-4's 392-column scene need the engine 1.18.0
  (`TileMapGeneric` `uint16_t` width/height, branch
  `feat/tilemap-16bit-dimensions`, pending publish) plus the scene's room-layer
  width sync; ESP32 flash is 97.9 % (27 KB free), so World 8 leaves little
  headroom; 8-4's 16 Piranhas follow SMB1 (the reference PNG draws 14, omitting
  main x=90 and the water pipe Piranha under its guide overlay); the 8-4 water
  room reuses the shared gray `castle_brick` 71 and green pipe art (the NES
  water-palette green/magenta variants are not added); the 3 immediate loops
  use page-boundary triggers 96/176/256 and fixed guide-floor destinations
  (33,13)/(113,13)/(193,13) instead of the derived 79/159/239 and the
  -64-column landing, and a warp arrival disarms loop triggers already behind
  it so the forward pipes 81/152/228 stay usable; water-room death respawns on
  pipe B (Underwater music) rather than a checkpoint; the 8-2 bonus ceiling
  row 2 cols 4..10 stays terrain-only (6-2 page-8 convention); ESP32 was built
  but not flashed with this build.
- Not exercised end-to-end in the automated run: fire flower/fireballs, the
  overworld warp pipe into the 1-1 bonus room (rules tests cover the warp;
  bonus-room bodies/draw and the exit pipe back were verified from a direct
  bonus start), the full 1-2 pipe B -> coin room -> pipe C and pipe D -> End
  paths in the engine-driven scene (rules tests cover them; every 1-2 room was
  captured from a direct room start and the start pipe A -> underground path
  runs in the `w12` bench scenario), game over/restart; a full human
  playthrough is still recommended.
- General SMB1 fidelity batch (T1-T19): World 1-3 authors the athletic
  lift and red Koopa/Paratroopa systems; World 1-4 authors the castle hazards
  and boss room (lava pools, fire bars, hidden coin blocks, bridge/axe,
  retainer message); trampolines, underwater rooms, cannons and vine blocks
  still have no authored level data (covered by the host tests plus the
  dedicated bench scenarios/captures above); Flimsy/Balance platforms are now
  authored in 3-3 and the Right platform in 2-1/3-1. Podoboos are placed in
  2-4 (two over the first pool), 3-4 (six) and 1-4 (none)
  (hard-mode-only entries skipped). Hurry-up is a 1.5x tempo factor on the area music
  (SMB1 uses a separate short loop), pause is rules-level only in
  `Phase::Playing` with no overlay or saved state, audio (including the
  new tracks, hurry-up tempo and pause SFX) was not auditioned by ear, and
  no full human playthrough of the batch was done.
- `pio run -e esp32dev_ST7789` and `pio run -e esp32dev_ILI9341` build with
  engine 1.17.0 and the `top_down_city` display/button/I2S wiring: RAM 19.0%
  (62,284 B), Flash 45.1/45.2% (591,533 B ST7789 / 591,893 B ILI9341) on the
  default partition. Both run the 240×240 canvas 1:1 with 12-bit colour
  (`PIXELROOT32_TFT_12BIT_COLOR=1`; this game's palettes keep 14/14 sprite/HUD
  and 10/11 tilemap colours distinct under RGB332/RGB444, only the two black
  entries collapse). ILI9341 uses `DISPLAY_ROTATION=3`, `X_OFF_SET=0`,
  `Y_OFF_SET=40`: `DisplayConfig` swaps the offsets for odd rotations, so the
  effective address window is `setAddrWindow(40, 0, 240, 240)` on the 320×240
  rotated panel (1:1 centered with 40 px black bars).
- ESP32 hardware: `esp32dev_ILI9341` was built, flashed (COM10, hash verified)
  and checked on the ESP32-2432S028 panel: the 240×240 canvas is centered with
  40 px side bars, 12-bit colours render, and the HUD text is legible after the
  generated glyph rows were padded to their declared height 8 (a 7-row glyph
  read the next glyph's first row on the ESP32 flash layout). `esp32dev_ST7789`
  has not been flashed yet; audio and FPS on ESP32 hardware are not measured.
- The Tilemap Editor `collisionLayer` workaround lives in the scene specs /
  project files, not in ToolSuite itself; the floor-gap workaround lives in the
  scene. (The exporter's duplicate-black palette bug is fixed in the ToolSuite
  branch with a regression test.)
- The bonus-room coins and coin item use the owner-preferred flat 8×8 square
  design rather than the NES 8×14 oval.
- ToolSuite's tilemap export emits per-cell `TileAttribute` tables in addition
  to the dense behavior layer used at runtime; the 1-2 scene has 1,160 solid
  cells, so its generated header is ~500 KB of source (flash cost measured in
  the ESP32 build above).
