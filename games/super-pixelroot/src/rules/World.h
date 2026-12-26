#pragma once

#include <cstdint>

#include "rules/Levels.h"
#include "rules/SmbPhysics.h"

namespace superpixelroot::rules {

/**
 * @file World.h
 * @brief Engine-free Super Mario Bros. simulation (World 1-1 and World 1-2).
 *
 * `World` owns every game decision: SMB motion numbers (via SmbPhysics), blocks,
 * power-ups, enemies, shells, fireballs, coins, scoring, progress, pipe warps,
 * moving platforms, flagpole clear sequence, death/lives and the camera.
 *
 * The scene adapter runs one `World` tick per 60 Hz step. While the player is
 * controllable the adapter moves the engine `KinematicActor` with the velocity
 * from `beginTick()` (`KinematicActor::moveAndSlide` against physics bodies
 * built from the exported tilemap behavior layer) and reports the resolved
 * position and contacts through `afterPlayerMove()`. All other phases move the
 * player inside `endTick()` and the adapter mirrors the position.
 *
 * Levels are data (see `rules/Levels.h`): `level` selects the `LevelDef` and
 * `room` selects one of its rooms. Rooms flagged `subRoom` (bonus / coin
 * rooms) save and restore the main room's blocks, enemies and camera.
 */

enum class Phase : uint8_t {
    Playing = 0,
    Growing,
    Shrinking,
    Dying,
    PipeDown,
    PipeWarp,
    FlagSlide,
    FlagWalk,
    ClearCountdown,
    Fireworks,
    LevelComplete,
    GameOver,
    Title,
    WorldCard,
    CastleVictory,
    CastleMessage,
};

/// Engine-free SFX ids (the scene maps them to the generated ToolSuite bank).
enum class Sfx : uint8_t {
    JumpSmall, JumpBig, Coin, Bump, BrickBreak, Stomp, Kick,
    PowerupAppear, PowerupPickup, Fireball, Pipe, OneUp, Flagpole,
    Death, Pause, Firework,
};

struct InputState {
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool jump = false;
    bool run = false;
    bool start = false;
    bool select = false;
};

struct PlayerState {
    float x = 0.0f;   ///< Hitbox top-left (world pixels)
    float y = 0.0f;
    int width = kPlayerWidth;
    int height = kPlayerSmallHeight;
    float vx = 0.0f;  ///< px / frame
    float vy = 0.0f;
    bool onGround = false;
    bool big = false;
    bool fire = false;
    bool crouching = false;
    bool skidding = false;
    bool facingRight = true;
    bool invulnerable = false;
    uint16_t invulnTimer = 0;
    bool visible = true;
    uint32_t animTicks = 0;
    /// Ground distance (world px) travelled while moving on the ground; the
    /// scene derives the walk/run frame index from it so the cycle is locked
    /// to the ground covered (no foot-skate at any speed).
    float animDistance = 0.0f;
    /// Starman invincibility remaining (ticks); 0 = off.
    uint16_t starTicks = 0;
    /// SMB1 JumpSwimTimer: ticks until a new stroke can start while rising.
    uint8_t swimTimer = 0;
    /// On a climbable vine/beanstalk: Up/Down climb, A jumps off.
    bool climbing = false;
};

enum class BlockKind : uint8_t {
    QuestionCoin, QuestionPower, Brick, TenCoinBrick, HiddenOneUp, StarBrick,
    PowerBrick, OneUpBrick, VineBrick, HiddenCoin
};
enum class BlockState : uint8_t { Active, Used, Broken };

struct Block {
    BlockKind kind = BlockKind::QuestionCoin;
    BlockState state = BlockState::Active;
    uint16_t tx = 0;
    uint8_t ty = 0;
    uint8_t bumpTimer = 0;
    uint8_t coinsLeft = 0;
};

struct Coin {
    uint8_t room = 0;
    uint16_t tx = 0;
    uint8_t ty = 0;
    bool collected = false;
};

enum class EnemyType : uint8_t {
    Goomba, Koopa, RedKoopa, PiranhaPlant, ParatroopaGreen, ParatroopaRed,
    /// SMB1 red Cheep-cheep: leaps from the bottom of the screen in dry
    /// rooms ($14 FlyingCheepCheep), swims in water rooms ($0B).
    CheepRed,
    /// SMB1 gray Cheep-cheep: slow underwater swimmer ($0A).
    CheepGray,
    /// SMB1 Blooper ($07): erratic swimmer.
    Blooper,
    /// SMB1 Buzzy Beetle ($02): shell on stomp, kicks like a Koopa, immune to
    /// fireballs; replaces Goombas in Hard Mode.
    Buzzy,
    /// SMB1 Hammer Bro ($05): hops between rows, throws hammers, always
    /// placed in pairs.
    HammerBro,
    /// SMB1 Lakitu ($12 frenzy): cloud-riding Koopa that follows the hero,
    /// drops Spiny Eggs and respawns after being defeated.
    Lakitu,
    /// SMB1 Spiny ($03) and its Spiny Egg (state $05): un-stompable and
    /// block-bump-proof, killed by fireballs; the egg hatches on landing.
    Spiny,
    /// SMB1 Bullet Bill fired by a Turtle Cannon: straight flight, immune to
    /// fireballs; the cannon holds fire while the hero is right next to it.
    BulletBill,
    /// SMB1 `$10` GreenParatroopaFly (World 7-3 cols 140/156): horizontal
    /// flight with the XMove counter ramp/reversal and a +/-1 px vertical
    /// every-fourth-tick sway, no gravity and no floor dependency.
    ParatroopaGreenFly
};
enum class EnemyState : uint8_t {
    Inactive, Walk, Squashed, ShellIdle, ShellMoving, Piranha, Dead
};

struct Enemy {
    EnemyType type = EnemyType::Goomba;
    EnemyState state = EnemyState::Inactive;
    float x = 0.0f, y = 0.0f, vx = 0.0f, vy = 0.0f;
    int8_t dir = -1;
    int w = 14, h = 14;
    uint32_t animTicks = 0;
    uint8_t timer = 0;
    uint16_t spawnX = 0;
    uint8_t spawnFeetRow = 13;
    uint8_t spawnRoom = 0;
    /// 0 = single at its column; 1..3 = group member spawned at screen edge.
    uint8_t spawnGroup = 0;
    bool spawned = false;
    /// Piranha Plant: pixels currently out of the pipe (0 hidden, 24 out)
    /// and cycle stage (0 hidden wait, 1 rising, 2 out wait, 3 lowering).
    uint8_t emerge = 0;
    uint8_t piranhaStage = 0;
    /// Red Koopa Paratroopa hover origin (pixels) around which it patrols.
    float baseY = 0.0f;
    /// SMB1 BlooperMoveCounter (bit0 slowing swim, bit1 float down).
    uint8_t swimState = 0;
    /// SMB1 EnemyIntervalTimer duplicate (Blooper float-down countdown).
    uint8_t floatTimer = 0;
    /// SMB1 Hammer Bro: HammerBroJumpTimer (ticks until the next hop),
    /// HammerThrowingTimer, EnemyFrameTimer (landing lock while > 0) and
    /// EnemyIntervalTimer (walk-left delay, in frames). hammerJumping mirrors
    /// Enemy_State d0 (hopping/falling).
    uint8_t hammerJumpTimer = 0;
    uint8_t hammerThrowTimer = 0;
    uint8_t hammerAirTimer = 0;
    uint16_t hammerWalkTimer = 0;
    bool hammerJumping = false;
    /// SMB1 Lakitu: FrenzyEnemyTimer egg countdown (also picks the throw
    /// frame in its last 16 ticks), respawn countdown after being defeated,
    /// LakituMoveDirection (0 left / 1 right) and LakituMoveSpeed magnitude.
    uint8_t lakituEggTimer = 0;
    uint8_t lakituRespawnTimer = 0;
    uint8_t lakituDir = 0;
    float lakituSpeed = 0.0f;
    /// Spiny Egg (SMB1 Spiny in state $05): falls, then hatches into a Spiny.
    bool spinyEgg = false;
    /// SMB1 ShellChainCounter for a moving shell: enemies defeated by this
    /// kick award 500, 800, 1000, 2000, 4000, 5000, 8000, then 1-UP each.
    uint8_t shellChain = 0;
    /// SMB1 GreenParatroopaFly XMovePrimaryCounter / XMoveSecondaryCounter
    /// (secondary doubles as the 4.4 fixed horizontal speed, max $13).
    uint8_t flyPrimary = 0;
    uint8_t flySecondary = 0;
};

enum class ItemType : uint8_t { Mushroom, OneUp, FireFlower, Star };

/// A course-clear firework burst drawn by the scene (SMB1: last timer digit
/// 1, 3 or 6 fires that many bursts, 500 points each).
struct Firework {
    bool active = false;
    float x = 0.0f, y = 0.0f;
    uint8_t timer = 0;
    uint8_t variant = 0;
};

struct Item {
    ItemType type = ItemType::Mushroom;
    float x = 0.0f, y = 0.0f, vx = 0.0f, vy = 0.0f;
    int w = 12, h = 14;
    uint8_t emerge = 0;
    bool active = false;
    bool moving = false;
};

struct Fireball {
    bool active = false;
    float x = 0.0f, y = 0.0f, vx = 0.0f, vy = 0.0f;
    int w = 8, h = 8;
    uint8_t timer = 0;
    uint8_t anim = 0;
};

struct Popup {
    bool active = false;
    float x = 0.0f, y = 0.0f;
    uint16_t value = 0;
    uint8_t timer = 0;
    bool oneUp = false;
};

struct Debris {
    bool active = false;
    float x = 0.0f, y = 0.0f, vx = 0.0f, vy = 0.0f;
    uint8_t timer = 0;
};

/// Moving platform kinds (SMB1 athletic/overworld lifts).
enum class PlatformKind : uint8_t {
    Vertical = 0,    ///< climbs/descends, wraps at the ends
    Horizontal = 1,  ///< moves left/right, wraps at the ends
    Flimsy = 2,      ///< falls once the hero stands on it
    Balance = 3,     ///< seesaw pair: weight on one side lowers it, raises the partner
    Right = 4,       ///< SMB1 RightPlatform ($2a): motionless until stood on, then
                     ///< slides right at 1 px/tick and stops at maxX (no wrap)
};

/// A moving platform (room-local pixel coordinates).
struct Platform {
    float x = 0.0f;
    float y = 0.0f;
    int w = 64;
    int h = 16;
    float minY = 0.0f;   ///< vertical travel range (min/max for Balance too)
    float maxY = 0.0f;
    float minX = 0.0f;   ///< horizontal travel range (Horizontal kind)
    float maxX = 0.0f;
    int8_t dir = 1;      ///< +1 right/down, -1 left/up
    float speed = 0.5f;  ///< px / frame
    bool wrapped = false; ///< wrapped to the other end this tick (do not carry)
    PlatformKind kind = PlatformKind::Vertical;
    int8_t link = -1;    ///< Balance partner index, -1 = none
    bool triggered = false; ///< Flimsy lift stepped on
    float fallSpeed = 0.0f;
    float moveX = 0.0f;  ///< displacement applied this tick (carry)
    float moveY = 0.0f;
};

/// SMB1 jumping board ("trampoline"): a 16x32 spring object resting on the
/// ground. Landing on its top starts the SMB1 board cycle (`anim` follows the
/// NES JumpspringAnimCtrl): stages 1-2 compress the board while the hero
/// sinks 2 px/tick, stages 3-4 rebound while he rises 2 px/tick, and the last
/// tick of stage 4 launches him upward. A fresh A press during stages 2-4
/// raises the launch speed from 7 to 12 px/tick (SMB1 JumpspringForce).
struct Trampoline {
    uint16_t tx = 0;     ///< left tile column (the board is 1 tile wide)
    uint8_t ty = 0;      ///< top tile row (the board occupies ty and ty+1)
    uint8_t anim = 0;    ///< 0 idle; 1..4 SMB1 animation control
    uint8_t timer = 0;   ///< ticks elapsed in the current stage
    bool strong = false; ///< A freshly pressed during the compression: high launch
};

/// SMB1 Jumpspring_Y_PosData {8, 16, 8, 0}: vertical offset (px) of the board
/// top from its resting position for each animation stage (0 for idle).
constexpr float trampolineTopOffset(uint8_t anim) {
    return (anim == 1 || anim == 3) ? 8.0f : (anim == 2 ? 16.0f : 0.0f);
}

/// Lava pool region (room-local tiles). The top row is the surface: touching
/// it kills the hero like a pit (SMB1 water/lava metatiles, pit-equivalent).
struct Lava {
    uint16_t tx = 0;
    uint8_t ty = 0;
    uint8_t w = 0, h = 0;
};

/// SMB1 fire bar (Firebar): rotating ray of fireballs around a block centre.
/// `length` 0 = short (6 fireballs incl. the pivot), 1 = long (12); the balls
/// sit every 8 px along the ray. `spin` is the SMB1 8.8 spin state: low byte
/// fraction, high byte & 31 = angle step (32 steps per turn). `speed` is the
/// SMB1 FirebarSpinSpeed byte (0x28 slow, 0x38 fast); `dir` +1 = clockwise
/// (state increases), -1 = counter-clockwise.
struct FireBar {
    uint16_t tx = 0;
    uint8_t ty = 0;   ///< pivot tile (ball at its centre)
    uint8_t length = 0;
    uint16_t spin = 0;
    uint8_t speed = 0x28;
    int8_t dir = 1;
};

/// SMB1 Podoboo: an 8x8 lava bubble that leaps out of a lava pool.
struct Podoboo {
    uint16_t tx = 0;
    uint8_t ty = 0;  ///< column and lava surface tile row
    float y = 0.0f;          ///< bubble centre y (px)
    float vy = 0.0f;
    uint8_t wait = 0;        ///< hidden ticks left before the next leap
    bool active = false;     ///< currently leaping (visible)
};

/// SMB1 Bowser flame: 24x8 three-block flame breath that travels left and
/// drifts one px/tick toward its target row (FlameYPosData 112/128/144).
struct Flame {
    bool active = false;
    float x = 0.0f, y = 0.0f;
    int targetY = 0;
    int8_t yDir = 0;       ///< +1 down, -1 up, 0 at the target row
    uint8_t moveForce = 0; ///< SMB1 X_MoveForce accumulator (0x40 / tick)
};

/// SMB1 Bowser boss (fake in worlds 1-7, real in world 8). The hitbox is
/// 28x32 with (x, y) at its top-left; he stands on the boss-room bridge.
struct Boss {
    bool active = false;
    bool real = false;       ///< world 8: real Bowser
    bool defeated = false;   ///< falling after the fifth fireball or the axe
    bool mouthOpen = false;  ///< toggles on each flame breath
    bool onGround = true;
    uint8_t hp = 5;
    uint8_t world = 1;
    /// SMB1 BowserIdentities value revealed when a fake Bowser goes down:
    /// 1 Goomba, 2 Green Koopa, 3 Buzzy Beetle, 4 Spiny, 5 Lakitu, 6 Blooper,
    /// 7 Hammer Bro; 0 for the real Bowser.
    uint8_t fakeKind = 0;
    float x = 0.0f, y = 0.0f;
    float originX = 0.0f;
    float vy = 0.0f;
    int8_t dir = -1;         ///< -1 left, +1 right
    uint8_t frameTimer = 0x20;  ///< SMB1 EnemyFrameTimer (jump / drop cycle)
    uint8_t breathTimer = 0;    ///< ticks until the next flame breath
    uint8_t breathCount = 0;    ///< selects the SMB1 FlameYPosData row
};

/// SMB1 hammer thrown by Bowser in worlds 6-8 (8x8 around (x, y)).
struct Hammer {
    bool active = false;
    float x = 0.0f, y = 0.0f;
    float vx = 0.0f, vy = 0.0f;
    /// Hammer Bro hammers: ticks still held above the head before launch
    /// (SMB1 ProcHammerObj state 16 -> 2) and the owning enemy slot (-1 for
    /// an independent Boss hammer).
    uint8_t holdTicks = 0;
    int8_t owner = -1;
    bool touchingPlayer = false;  ///< SMB1 Misc_Collision_Flag (one bounce)
};

/// Boss-room bridge over the lava, collapsed from the right end.
struct Bridge {
    bool present = false;
    uint16_t x = 0;
    uint8_t y = 0;
    uint16_t width = 0;
    uint8_t removed = 0;  ///< tiles already collapsed from the right end
};

/// SMB1 axe at the right end of the boss bridge.
struct Axe {
    bool present = false;
    uint16_t tx = 0;
    uint8_t ty = 0;
    bool collected = false;
};

/// SMB1 whirlpool current in a water room: a horizontal extent around whose
/// centre the hero is pulled.
struct Current {
    uint16_t tx = 0;          ///< left extent tile column
    uint8_t widthTiles = 0;   ///< extent width in tiles
    float left() const { return static_cast<float>(tx) * 16.0f; }
    float right() const { return static_cast<float>(tx + widthTiles) * 16.0f; }
    float center() const { return (left() + right()) * 0.5f; }
};

/// Underwater coral reef rectangle (solid green rock, SMB1 water metatiles).
struct Coral {
    uint16_t tx = 0;
    uint8_t ty = 0;
    uint8_t w = 0, h = 0;
};

/// SMB1 Bullet Bill cannon ("Turtle Cannon"): a solid vertical stack of
/// tiles whose top (barrel) row is `ty`. It fires one Bullet Bill every
/// kCannonFireTicks (kCannonFireTicksHard under SecondaryHardMode) unless the
/// hero is horizontally within the SMB1 40 px self-destruct window of the
/// barrel.
struct Cannon {
    uint16_t tx = 0;
    uint8_t ty = 0;             ///< top (barrel) tile row
    uint8_t heightTiles = 1;    ///< stack height in tiles
    uint8_t timer = 0;          ///< ticks until the next fire attempt (0 = now)
};

/// SMB1 beanstalk/vine grown from a vine block: the stem starts at the top of
/// the block (`baseY = blockTy * 16`) and grows upward (`height` px) to
/// `targetHeight` (one tile above the room top).
struct Vine {
    bool active = false;
    uint8_t tx = 0;
    uint8_t blockTy = 0;
    float baseY = 0.0f;         ///< top of the vine block (pixel row)
    float height = 0.0f;        ///< SMB1 VineHeight (grown pixels)
    float targetHeight = 0.0f;  ///< grown height needed to clear the room top
    float topY() const { return baseY - height; }
};

class World {
public:
    static constexpr int kMaxBlocks = 320;
    static constexpr int kMaxCoins = 100;   // World 6-2: 100 open coins
    static constexpr int kMaxEnemies = 64;  // World 8-1 main: 62 entries
    static constexpr int kMaxItems = 8;
    static constexpr int kMaxFireballs = 4;
    static constexpr int kMaxPopups = 32;
    static constexpr int kMaxDebris = 32;
    static constexpr int kMaxSfxEvents = 12;
    static constexpr int kMaxPlatforms = 16;  // World 6-3: 16 platforms
    static constexpr int kMaxTrampolines = 4;
    static constexpr int kMaxLava = 8;
    static constexpr int kMaxFireBars = 12;
    static constexpr int kMaxLoops = 6;  ///< SMB1 loop commands (4-4: 2, 7-4: 6)
    static constexpr int kMaxPodoboos = 8;
    static constexpr int kMaxFlames = 4;
    static constexpr int kMaxHammers = 4;
    static constexpr int kMaxCurrents = 5;  ///< SMB1 whirlpool slots
    static constexpr int kMaxCorals = 8;
    static constexpr int kMaxCannons = 16;  ///< 7-1: 13 stacks (SMB1 ring 6 slots)
    static constexpr int kMaxVines = 4;
    static constexpr int kMaxFireworks = 6;

    static constexpr uint16_t kInitialTime = 400;
    /// S10 hurry-up: level music speeds up once the timer is below 100 units.
    static constexpr uint16_t kHurryUpTime = 100;
    /// Tempo multiplier for the hurried background music.
    static constexpr float kHurryTempoFactor = 1.5f;
    /// SMB1 Starman duration: 30 game-time units (720 ticks at 24 ticks/unit).
    static constexpr uint16_t kStarTicks = 720;
    static constexpr float kStarBounceSpeed = 3.0f;
    static constexpr uint8_t kFireworkInterval = 16;
    static constexpr uint8_t kFireworkTicks = 28;
    static constexpr uint8_t kTimeUnitTicks = 24;
    static constexpr uint8_t kGrowTicks = 48;
    static constexpr uint8_t kShrinkTicks = 48;
    static constexpr uint16_t kInvulnTicks = 120;
    static constexpr uint8_t kSquashTicks = 30;
    static constexpr uint8_t kPopupTicks = 48;
    static constexpr uint8_t kDebrisTicks = 90;
    static constexpr uint8_t kPipeTicks = 28;
    /// Piranha Plant cycle (SMB1 style): hidden wait, rise 1 px/tick, out
    /// wait, sink 1 px/tick. 24 px of plant come out of the pipe.
    static constexpr uint8_t kPiranhaHeight = 24;
    static constexpr uint8_t kPiranhaHideTicks = 80;
    static constexpr uint8_t kPiranhaOutTicks = 64;
    /// SMB1 single-player flow screens: `WORLD X-Y` card and Game Over.
    static constexpr uint8_t kWorldCardTicks = 120;
    static constexpr uint8_t kGameOverTicks = 180;
    /// SMB1 jumping board: four 4-tick stages (compress, compress, rebound,
    /// launch). The hero moves 2 px/tick with the board plate; launch speeds
    /// are SMB1 JumpspringForce $F9 (-7 px/tick) and $F4 (-12 px/tick).
    static constexpr uint8_t kTrampolineStageTicks = 4;
    static constexpr float kTrampolineStep = 2.0f;
    static constexpr float kTrampolineForce = 7.0f;
    static constexpr float kTrampolineForceHigh = 12.0f;
    /// SMB1 castle hazards (Firebar, Podoboo, Bowser flame).
    static constexpr uint8_t kFireBarSpeedSlow = 0x28;  ///< SMB1 spin speed byte
    static constexpr uint8_t kFireBarSpeedFast = 0x38;
    static constexpr float kFireBarStepPx = 8.0f;       ///< ball spacing along the ray
    static constexpr int kFireBarShortBalls = 6;        ///< pivot + 5 (SMB1 short)
    static constexpr int kFireBarLongBalls = 12;        ///< pivot + 11 (SMB1 long)
    static constexpr float kPodobooGravity = 0x1C / 256.0f;  ///< SMB1 MoveJ gravity
    static constexpr float kPodobooJumpSpeed = 7.0f;         ///< SMB1 $F9
    static constexpr float kPodobooMaxFall = 3.0f;
    /// Hidden ticks in the lava between Podoboo leaps (project timing; SMB1
    /// cycles it from the LFSR).
    static constexpr uint8_t kPodobooHideTicks = 32;
    static constexpr int kFlameWidth = 24;
    static constexpr int kFlameHeight = 8;
    /// SMB1 boss room (T7): Bowser, axe, collapsing bridge and hammers.
    static constexpr int kBossWidth = 28;
    static constexpr int kBossHeight = 32;
    static constexpr uint8_t kBossHitPoints = 5;
    static constexpr uint16_t kBossAward = 5000;        ///< 5 fireballs
    static constexpr float kBossPatrolRange = 33.0f;    ///< SMB1 PRandomRange[0]
    static constexpr float kBossMoveStep = 2.0f;        ///< 2 px every 4th tick
    static constexpr uint8_t kBossJumpPeriod = 0x20;    ///< SMB1 EnemyFrameTimer init
    static constexpr float kBossJumpSpeed = 2.0f;       ///< SMB1 $FE
    static constexpr float kBossGravity = 0x0F / 256.0f;///< SMB1 MoveEnemySlowVert
    static constexpr float kBossMaxFall = 2.0f;
    static constexpr float kBossKillY = 0xE0;           ///< SMB1 KillAllEnemies at Y >= 224
    static constexpr uint8_t kBossBreathTicks = 0x40;   ///< SMB1 short flame timer
    static constexpr uint8_t kBridgeCollapseTicks = 4;  ///< one tile per 4 ticks
    /// SMB1 standalone Bowser's Flame frenzy (enemy object $15, World 1-4 col
    /// 104): flames spawn 32 px past the right screen edge at one of the
    /// FlameYPosData heights, paced by FlameTimerData + $20 ticks (Hard Mode
    /// -$10), and stop once Bowser is on screen (InitBowserFlame SpawnFromMouth
    /// clears the frenzy and Bowser breathes through the existing boss path).
    static constexpr float kFlameEdgeOffset = 0x20;
    static constexpr int kFlameStreamY[4] = {0x90, 0x80, 0x70, 0x90};
    static constexpr uint8_t kFlameTimerData[8] = {0xbf, 0x40, 0xbf, 0xbf,
                                                   0xbf, 0x40, 0x40, 0xbf};
    static constexpr uint16_t kFlameTimerBase = 0x20;
    static constexpr uint16_t kFlameTimerHardCut = 0x10;
    static constexpr float kHammerSpeedX = 1.0f;        ///< SMB1 HammerXSpdData $10
    static constexpr float kHammerSpeedY = 2.0f;        ///< SMB1 $FE
    static constexpr float kHammerGravity = 0x10 / 256.0f;  ///< SMB1 ProcHammerObj
    static constexpr float kHammerMaxFall = 4.0f;
    /// SMB1 castle clear / Princess ending messages (VictoryMode).
    static constexpr uint8_t kRetainerMessageCount = 3;  ///< worlds 1-7
    static constexpr uint8_t kEndingMessageCount = 5;    ///< world 8
    static constexpr uint8_t kCastleMessageTicks = 48;   ///< ticks per line

    // --- SMB1 Cheep-cheeps and Blooper (T10) -------------------------------
    /// Red leaping Cheep-cheep (SMB1 FlyingCheepCheep): starts below the
    /// screen at Y $F8 with vertical speed $FB (-5 px/tick), gravity 0x0D/256
    /// (SetXMoveAmt) and a max fall of 5 px/tick.
    static constexpr float kCheepLeapSpawnY = 0xF8;
    static constexpr float kCheepLeapSpeedUp = 5.0f;
    static constexpr float kCheepLeapGravity = 0x0D / 256.0f;
    static constexpr float kCheepLeapMaxFall = 5.0f;
    static constexpr float kCheepLeapSpeedX = 1.0f;   ///< FlyCCXSpeedData $10
    static constexpr float kCheepLeapOffsets[3] = {0x80, 0x30, 0x40};
    static constexpr int kFlyingCheepMax = 3;         ///< SMB1 max in the air
    /// SMB1 dry-room airborne Cheep-cheep frenzy (World 2-3 `$14` object,
    /// InitFlyingCheepCheep / FlyCCTimerData / FlyCCXPositionData): the port
    /// cycles the four SMB1 spawn intervals and the 16 spawn offsets
    /// deterministically instead of the LFSR draws.
    static constexpr uint8_t kFlyingFrenzyTimers[4] = {0x10, 0x60, 0x20, 0x48};
    static constexpr float kFlyingFrenzyOffsets[16] = {
        0x80, 0x30, 0x40, 0x80, 0x30, 0x50, 0x50, 0x70,
        0x20, 0x40, 0x80, 0xA0, 0x70, 0x40, 0x90, 0x68};
    /// Swimming Cheep-cheep (MoveSwimmingCheepCheep): constant left swim at
    /// SwimCCXMoveData 0x40 (gray) / 0x80 (red) px/tick and a +-15 px vertical
    /// wave at 0x20/256 px/tick around the spawn row.
    static constexpr float kCheepSwimSlow = 0x40 / 256.0f;
    static constexpr float kCheepSwimFast = 0x80 / 256.0f;
    static constexpr float kCheepWaveSpeed = 0x20 / 256.0f;
    static constexpr float kCheepWaveRange = 15.0f;
    /// SMB1 water Cheep-cheep frenzy (BulletBillCheepCheep in a water area):
    /// one swimmer every 0x20 ticks at the right extent (screen right + $20),
    /// up to 3 active; Y from Enemy17YPosData (+8 px in CheckpointEnemyID);
    /// colors alternate gray/red (deterministic stand-in for the LFSR pick).
    static constexpr uint8_t kWaterFrenzyInterval = 0x20;
    static constexpr int kWaterFrenzyMaxCheeps = 3;
    /// SMB1 BulletBillCheepCheep allows 4 onscreen under SecondaryHardMode.
    static constexpr int kWaterFrenzyMaxCheepsHard = 4;
    static constexpr float kWaterFrenzyEdgeOffset = 0x20;
    static constexpr float kWaterFrenzyYPos[8] = {
        0x40, 0x30, 0x90, 0x50, 0x20, 0x60, 0xA0, 0x70};
    /// Blooper (MoveBloober / ProcSwimmingB): swims up and toward the hero;
    /// speed ramps 0 -> 2 px/tick every 8 ticks, ramps back down, then floats
    /// down 0.5 px/tick until 16 px above the hero and repeats; top limit $20.
    static constexpr float kBlooperMaxSpeed = 2.0f;
    static constexpr float kBlooperFloatTick = 0.5f;
    static constexpr float kBlooperTopY = 0x20;
    static constexpr uint8_t kBlooperFloatTicks = 2;
    static constexpr uint8_t kBlooperSteerTicks = 0x40;  ///< LFSR mask 0x3F stand-in

    // --- SMB1 Buzzy Beetle and Hard Mode (T11) -----------------------------
    /// Hard Mode walkers use SMB1 NormalXSpdData[1] = $F4 (0.75 px/tick vs
    /// the normal $F8 = 0.5).
    static constexpr float kHardModeEnemySpeed = 0.75f;
    /// Hard Mode large lifts use SMB1's narrowed bound box $20 (4 sprites,
    /// 32 px) instead of $30 / 6 sprites; wider platforms shrink to this.
    static constexpr int kHardModeLiftWidth = 0x20;
    /// SMB1 SecondaryHardMode lets up to 4 flying Cheep-cheeps stay in the air.
    static constexpr int kFlyingCheepMaxHard = 4;
    /// SMB1 Blooper steering mask 0x03 in hard mode: a 4x shorter cadence
    /// than the normal 64-tick stand-in.
    static constexpr uint8_t kBlooperSteerTicksHard = 0x10;

    // --- SMB1 Hammer Bro (T12) ---------------------------------------------
    /// SMB1 MoveD_EnemyVertically: downward force $3D, max vertical speed 3.
    static constexpr float kHammerBroGravity = 0x3D / 256.0f;
    static constexpr float kHammerBroMaxFall = 3.0f;
    /// HammerBroJumpCode launch speeds: $FD (-3) / $FA (-6) px/tick.
    static constexpr float kHammerBroJumpLow = 3.0f;
    static constexpr float kHammerBroJumpHigh = 6.0f;
    /// EnemyFrameTimer landing lock: $20 normal; $37 in SecondaryHardMode when
    /// the upper-screen bit choice lines up.
    static constexpr uint8_t kHammerBroJumpAirTicks = 0x20;
    static constexpr uint8_t kHammerBroJumpAirTicksHard = 0x37;
    /// HammerThrowTmrData: $30 (48 ticks) normal, $1C (28) SecondaryHardMode.
    static constexpr uint8_t kHammerBroThrowTicks = 0x30;
    static constexpr uint8_t kHammerBroThrowTicksHard = 0x1C;
    /// SMB1 interval timers tick every 21 frames (DecTimers); HBroWalkingTimer
    /// is EnemyIntervalTimer = $80 (normal) / $50 (SecondaryHardMode) interval
    /// ticks before the Hammer Bro walks left toward the hero (~100 time units).
    static constexpr uint16_t kIntervalTickFrames = 21;
    static constexpr uint16_t kHammerBroWalkTicks =
        static_cast<uint16_t>(0x80u * kIntervalTickFrames);
    static constexpr uint16_t kHammerBroWalkTicksHard =
        static_cast<uint16_t>(0x50u * kIntervalTickFrames);
    /// MoveHammerBroXDir: shimmy +-0.25 px/tick ($FC/$04, FrameCounter bit6)
    /// and the expired-timer left walk at $F8 (-0.5 px/tick).
    static constexpr float kHammerBroShimmySpeed = 0.25f;
    static constexpr float kHammerBroChargeSpeed = 0.5f;
    /// Initial HammerBroJumpTimer keeps the LFSR's top bits ($C0) over a
    /// deterministic low 6-bit pattern.
    static constexpr uint8_t kHammerBroJumpTimerBase = 0xC0;
    /// ProcHammerObj: the hammer stays above the Hammer Bro from state $10
    /// down to 2 (14 frames) before SetHSpd launches it (vy -2, vx +-1).
    static constexpr uint8_t kHammerHoldTicks = 14;

    // --- SMB1 Lakitu, Spiny and Spiny Egg (T13) ----------------------------
    /// FrenzyEnemyTimer cadence between Spiny Egg drops, and the window that
    /// draws Lakitu's raised-arm alternate frame.
    static constexpr uint8_t kLakituEggTicks = 0x80;
    static constexpr uint8_t kLakituThrowPoseTicks = 0x10;
    /// Deterministic stand-in for SMB1's LakituReappearTimer >= 7 checks.
    static constexpr uint8_t kLakituRespawnTicks = 0x80;
    /// PutAtRightExtent: 32 px beyond the right screen edge at Y = $20.
    static constexpr float kLakituTopY = 0x20;
    static constexpr float kLakituEdgeOffset = 0x20;
    /// CreateSpiny skips the drop while the hero is above Y = $2C.
    static constexpr float kLakituMinPlayerY = 0x2C;
    /// LakituDiffAdj: $15 standing / $30 walking / $40 running (1/16 px).
    static constexpr int kLakituAdjSlow = 0x15;
    static constexpr int kLakituAdjWalk = 0x30;
    static constexpr int kLakituAdjRun = 0x40;
    /// PRDiffAdjustData middle row entry used for Spiny Egg horizontal speed.
    static constexpr int kSpinyEggAdj = 0x20;
    /// PlayerLakituDiff clamps the horizontal difference to $3C (60 px).
    static constexpr float kLakituMaxDiff = 0x3C;
    /// SMB1 run threshold for Player_X_Speed ($19 = 1.5625 px/tick).
    static constexpr float kLakituRunSpeed = 0x19 / 16.0f;
    /// Spiny walk speed Enemy_X_Speed $08 (0.5 px/tick).
    static constexpr float kSpinySpeed = 0.5f;
    /// Spiny Egg: MoveD_EnemyVertically state $05 uses gravity $20/256,
    /// max fall 3; CreateSpiny launches it upward at $FD (-3 px/tick).
    static constexpr float kSpinyEggGravity = 0x20 / 256.0f;
    static constexpr float kSpinyEggMaxFall = 3.0f;
    static constexpr float kSpinyEggSpeedUp = 3.0f;

    // --- SMB1 Bullet Bills and Turtle Cannons (T14) -------------------------
    /// ProcessCannons cadence: SMB1's LFSR picks one of three slots per frame
    /// (1/16 chance per cannon in $0e decrement ticks, 1/8 under
    /// SecondaryHardMode), so 15 picks average about 80 frames normally and 40
    /// under SecondaryHardMode. The port uses that deterministic interval
    /// directly.
    static constexpr uint8_t kCannonFireTicks = 80;
    static constexpr uint8_t kCannonFireTicksHard = 40;
    /// BulletBillXSpdData $18/$E8: 24/16 px per tick straight flight.
    static constexpr float kBulletBillSpeed = 0x18 / 16.0f;
    /// BulletBillHandler $00+$28 < $50 self-destruct window: the bill is
    /// killed on its first tick when the hero is 40 px left .. 39 px right of
    /// the cannon barrel, so the cannon never fires point-blank.
    static constexpr float kCannonCloseLeft = 40.0f;
    static constexpr float kCannonCloseRight = 39.0f;
    /// Bullet Bill hitbox / sprite cell (16x16 art).
    static constexpr int kBulletBillW = 14;
    static constexpr int kBulletBillH = 14;
    /// Vertical placement: Enemy_Y_Position = Cannon_Y - 8 in SMB1's 24 px
    /// enemy cell; the 14 px hitbox is centred on the barrel tile instead.
    static constexpr float kBulletBillBarrelCenterOffset =
        (16.0f - static_cast<float>(kBulletBillH)) * 0.5f;
    /// Off-screen erase margin beyond the camera edges (SMB1 OffscreenBoundsCheck).
    static constexpr float kBulletBillOffscreen = 16.0f;
    /// SMB1 Bullet Bill frenzy (World 5-3 `$17` object, DoBulletBills /
    /// Enemy17YPosData): one bill at a time, 32-tick ($20) timer, spawned
    /// 32 px past the right screen edge at a rotating Y row (+8 px in
    /// CheckpointEnemyID; the 14 px hitbox adds the barrel-centre offset).
    static constexpr uint8_t kBulletBillFrenzyInterval = 0x20;
    static constexpr float kBulletBillFrenzyEdgeOffset = 0x20;
    static constexpr float kBulletBillFrenzyYPos[8] = {
        0x40, 0x30, 0x90, 0x50, 0x20, 0x60, 0xA0, 0x70};

    // --- SMB1 beanstalk/vine and Coin Heaven (T15) --------------------------
    /// VineObjectHandler grows 1 px on frames where FrameCounter bit 1 is set
    /// (2 of every 4 frames, ~0.5 px/tick) until it clears the room top.
    static constexpr float kVineGrowSpeed = 1.0f;
    /// Vine top target: one tile above the room top (the hero climbs off the
    /// top edge into Coin Heaven, SMB1 Vine_AutoClimb / VineEntr).
    static constexpr float kVineAboveTop = 16.0f;
    /// Climb_Y_SpeedData $FF/$01: 1 px/tick up or down.
    static constexpr float kClimbSpeed = 1.0f;
    /// SMB1 HandleClimbing keeps the hero within the vine's centre column
    /// (collision nibble 6..9 of a 16 px tile).
    static constexpr float kVineCenterTolerance = 6.0f;
    /// Falling below the Coin Heaven cloud floor returns to the main room
    /// (SMB1 CloudExit); normal rooms still treat the fall as a pit.
    static constexpr float kCoinHeavenExitY = 256.0f;

    // --- Simulation state (public so the scene adapter and host tests can
    //     read it without boilerplate getters) ------------------------------
    LevelId level = LevelId::World11;
    uint8_t room = 0;
    Phase phase = Phase::Playing;
    PlayerState player;

    Block blocks[kMaxBlocks];
    int blockCount = 0;

    Coin coins[kMaxCoins];
    int coinCount = 0;

    Enemy enemies[kMaxEnemies];
    int enemyCount = 0;

    Item items[kMaxItems];
    Fireball fireballs[kMaxFireballs];
    Popup popups[kMaxPopups];
    Debris debris[kMaxDebris];

    Platform platforms[kMaxPlatforms];
    int platformCount = 0;

    Trampoline trampolines[kMaxTrampolines];
    int trampolineCount = 0;

    Lava lava[kMaxLava];
    int lavaCount = 0;
    FireBar fireBars[kMaxFireBars];
    int fireBarCount = 0;
    Podoboo podoboos[kMaxPodoboos];
    int podobooCount = 0;
    Flame flames[kMaxFlames];
    Boss boss;
    Bridge bridge;
    Axe axe;
    Hammer hammers[kMaxHammers];
    Current currents[kMaxCurrents];
    int currentCount = 0;
    Coral corals[kMaxCorals];
    int coralCount = 0;

    Cannon cannons[kMaxCannons];
    int cannonCount = 0;

    Vine vines[kMaxVines];
    int vineCount = 0;

    Firework fireworks[kMaxFireworks];

    uint32_t score = 0;
    uint16_t coinsCollected = 0;
    uint8_t lives = 3;
    uint16_t timeLeft = kInitialTime;
    float cameraX = 0.0f;
    uint8_t stompChain = 0;
    uint8_t phaseTimer = 0;
    /// S10 single-player pause: Start toggles it during Play; all rules state
    /// (timer, enemies, animations, player) stays frozen while true.
    bool paused = false;
    /// Bumps on every level/room change; the scene rebuilds visuals and bodies.
    uint8_t levelRevision = 0;
    /// Bumps when a brick breaks; the scene rebuilds the room's tile bodies.
    uint8_t blockRevision = 0;

    // --- Lifecycle --------------------------------------------------------
    /// Starts a new game: 3 lives, score 0, small player, level 1-1 start.
    void newGame();

    /// Boots to the single-player title screen (fresh session, no continue).
    void bootTitle();

    /// Level the `WORLD X-Y` card is announcing (valid in Phase::WorldCard).
    LevelId cardLevel() const { return pendingLevel_; }
    /// True when a continue from the last Game Over is available on the title.
    bool continueAvailable() const { return continueAvailable_; }

    // --- Hard Mode (New Quest) and castle clear messages (T8) --------------
    /// True once the world-8 ending was dismissed with B (SMB1
    /// WorldSelectEnableFlag): title B then selects the world (1..8) and a
    /// game started from the title runs in Hard Mode.
    bool hardModeUnlocked() const { return hardModeUnlocked_; }
    /// True while the current game started from the title with Hard Mode on.
    bool hardMode() const { return hardMode_; }
    /// Title world selection (1..8), cycled with B while unlocked.
    uint8_t worldSelect() const { return worldSelect_; }
    /// Phase::CastleMessage state: true for the world-8 Princess ending,
    /// false for the worlds 1-7 Mushroom Retainer message.
    bool castleEnding() const { return ending_; }
    uint8_t castleMessageStage() const { return castleMsgStage_; }
    static uint8_t castleMessageCount(bool ending) {
        return ending ? kEndingMessageCount : kRetainerMessageCount;
    }
    /// SMB1 victory message line (index 0..count-1); "" when out of range.
    static const char* castleMessageLine(bool ending, uint8_t index);

    /// One 60 Hz tick, engine-driven player variant:
    ///   beginTick(input) -> adapter moves KinematicActor -> afterPlayerMove()
    ///   -> endTick().
    void beginTick(const InputState& input);
    void afterPlayerMove(float x, float y, bool onGround, bool onCeiling, bool onWall);
    void endTick();

    /// True while the adapter should move the engine KinematicActor this tick.
    /// False while a jumping board animates (rules move the hero directly)
    /// or while the hero climbs a vine (SMB1 climbing state, rules move him).
    bool isEngineDriven() const {
        return phase == Phase::Playing && !springAnimating_ && !player.climbing &&
               !paused && !freezeTick_;
    }

    // --- Level queries ----------------------------------------------------
    const LevelDef& def() const { return levelDef(level); }
    const RoomDef& roomDef() const { return def().rooms[room]; }
    RoomTheme roomTheme() const { return roomDef().theme; }
    bool inSubRoom() const { return roomDef().subRoom; }

    // --- Events emitted during a tick ------------------------------------
    Sfx sfxEvents[kMaxSfxEvents];
    uint8_t sfxCount = 0;
    MusicCue musicCue = MusicCue::None;

    MusicCue consumeMusicCue() {
        MusicCue c = musicCue;
        musicCue = MusicCue::None;
        return c;
    }

    // --- Queries ----------------------------------------------------------
    /// True when the rules layer considers (tx, ty) a solid tile in the
    /// active room (interactive blocks, broken bricks and the hidden block
    /// included).
    bool isCellSolid(int tx, int ty) const;

    /// True when the player's current column has room to stand at full height
    /// (a big hero crouched under a one-tile ceiling cannot stand up yet).
    bool canStandTall() const;

    /// Finds the interactive block at a tile cell, or -1.
    int findBlock(int tx, int ty) const;

    /// Size of the active room in tiles.
    int mapWidth() const { return mapW_; }
    int mapHeight() const { return mapH_; }

    /// Interactive block hit from below (also used by host tests).
    void bumpBlockAt(int tx, int ty);

    /// SMB1 fire bar ball count (6 short / 12 long) and ball centre for
    /// `part` (0 = pivot, 1..count-1 along the ray).
    static int fireBarBallCount(uint8_t length) {
        return length ? kFireBarLongBalls : kFireBarShortBalls;
    }
    void fireBarBall(const FireBar& bar, int part, float& bx, float& by) const;
    /// Spawns a Bowser flame at (x, y) drifting toward target row targetY.
    void spawnFlame(float x, float y, int targetY);
    /// True once an authored boss room's Bowser woke (screen right + 48 px
    /// reached his column); debug/host boss setups start awake.
    bool bossAwake() const { return bossAwake_; }
    /// True while the authored Bowser's Flame stream is armed (world 1-4).
    bool flameStreamArmed() const { return flameStreamArmed_; }

    /// True when the bridge tile (tx, ty) is still standing.
    bool isBridgeSolid(int tx, int ty) const;
    /// SMB1 BowserIdentities value revealed when a fake Bowser is defeated
    /// (world 1..7 -> 1..7; 0 for the real Bowser in world 8).
    static uint8_t fakeBossKind(uint8_t world) { return world >= 8 ? 0 : world; }
    /// Host-test / tool helper: arms the boss-room encounter directly
    /// (world number selects fake/real Bowser, flames and hammers).
    void debugStartBossRoom(int worldNumber, int bx, int by, int axeTx, int axeTy,
                            int bridgeTx, int bridgeTy, int bridgeWidth);
    /// Tool/test hook: grabs the axe now (same as touching its tile).
    void triggerAxeForTest() { triggerAxe(); }

    // --- Underwater (SMB1 SwimmingFlag, whirlpools, coral, T9) -------------
    /// True in a water room (`RoomTheme::Underwater`) or while the test/tool
    /// override is set: swim physics, no stomp, underwater music and backdrop.
    bool underwater() const {
        return underwaterOverride_ || roomDef().theme == RoomTheme::Underwater;
    }
    /// Host-test / tool hook: forces (or clears) swim mode in the active room.
    void debugSetUnderwater(bool on);
    /// Host-test / tool hook: toggles the Hard Mode flag (normally set by the
    /// title screen Start once the world-8 ending unlocked it).
    void debugSetHardMode(bool on) { hardMode_ = on; }
    /// Debug invincibility (native `--debug` / Select toggle): enemy contact
    /// and every hazard routed through hurtPlayer() cannot injure the hero.
    /// Pits, lava and the level timer still kill (die() is not suppressed).
    void debugSetInvincible(bool on) { debugInvincible_ = on; }
    bool debugInvincible() const { return debugInvincible_; }
    /// Debug lives override (native `--lives`): nonzero makes every new game,
    /// title boot and level reset start with this many lives instead of 3.
    /// 0 restores the normal 3 lives.
    void debugSetLives(uint8_t n) {
        debugLives_ = n;
        if (n > 0) lives = n;
    }
    uint8_t debugLives() const { return debugLives_; }
    /// True when the hero's tick started inside a current (Whirlpool_Flag).
    bool inCurrent() const { return inCurrent_; }
    /// S10: true once the level timer is below 100 units (the scene speeds up
    /// the background music through MusicPlayer::setTempoFactor).
    bool hurryUp() const { return timeLeft < kHurryUpTime; }
    /// True when a coral reef rectangle covers tile (tx, ty).
    bool isCoralSolid(int tx, int ty) const;
    /// True when a Turtle Cannon stack covers tile (tx, ty).
    bool isCannonSolid(int tx, int ty) const;

    /// True while the active room is the level's Coin Heaven sub-room.
    bool inCoinHeaven() const {
        const int ch = def().coinHeavenRoom;
        return ch >= 0 && room == static_cast<uint8_t>(ch);
    }
    /// Host-test / tool helpers -----------------------------------------
    void teleportPlayerFeet(float x, float feetY);
    /// Resets the game and starts directly in the bonus room (tools/tests).
    void debugStartInBonusRoom() { debugStartInRoom(LevelId::World11, 1); }
    /// Resets the game and starts directly at a level's start room.
    void debugStartInLevel(LevelId id);
    /// Resets the game and starts directly in a room (arrival from its warp).
    void debugStartInRoom(LevelId id, uint8_t roomIndex);
    /// Native viewer tool hook: reveal every enemy of the current room at its
    /// spawn position (full-emerge Piranha Plants included). No AI runs there.
    void debugRevealEnemies();
    void hurtPlayerForTest() { hurtPlayer(); }
    void forcePhase(Phase p) { phase = p; }
    /// Runs a rules-only tick with no external collider (host tests drive the
    /// player position themselves through teleportPlayerFeet()).
    void debugStep(const InputState& input);

private:
    const uint8_t* baseSolid_ = nullptr;
    int mapW_ = 0;
    int mapH_ = 0;

    InputState input_;
    bool prevJump_ = false;
    bool prevRun_ = false;
    bool prevStart_ = false;
    bool prevSelect_ = false;
    /// Session-persistent debug invincibility (never reset by level loads).
    bool debugInvincible_ = false;
    /// Session-persistent debug lives override (0 = normal 3 lives).
    uint8_t debugLives_ = 0;
    /// True on a tick consumed by the pause toggle/state (beginTick returned
    /// early; endTick leaves every timer, enemy and animation untouched).
    bool freezeTick_ = false;
    bool ceilingHit_ = false;
    bool growToFire_ = false;
    bool flagGrabbed_ = false;
    bool engineMovedPlayer_ = false;  ///< afterPlayerMove ran this tick
    bool springAnimating_ = false;    ///< a jumping board cycle is running
    bool springJumpPressed_ = false;  ///< A freshly pressed this tick
    uint8_t bossTick_ = 0;            ///< boss movement cadence counter
    uint8_t waterFrenzyTimer_ = 0;    ///< frenzy spawn countdown (SMB1 $078f)
    uint8_t waterFrenzyYIndex_ = 0;   ///< Enemy17YPosData row cursor
    uint8_t waterFrenzySpawnCount_ = 0;  ///< spawned Cheeps (color parity)
    uint8_t flyingFrenzyTimer_ = 0;      ///< airborne Cheep spawn countdown
    uint8_t flyingFrenzySpawnCount_ = 0; ///< airborne Cheep spawn cursor
    uint8_t bulletFrenzyTimer_ = 0;      ///< Bullet Bill frenzy spawn countdown
    uint8_t bulletFrenzyYIndex_ = 0;     ///< Enemy17YPosData row cursor
    uint8_t collapseTimer_ = 0;       ///< ticks until the next bridge tile drops
    bool collapseNeeded_ = false;     ///< living boss: the bridge collapses
    bool underwaterOverride_ = false; ///< test/tool forced swim mode (no theme)
    bool inCurrent_ = false;          ///< inside a current this tick
    uint32_t frameCounter_ = 0;       ///< ticks since start (current pull parity)
    bool hardModeUnlocked_ = false;   ///< world 8 ending seen: world select on
    bool hardMode_ = false;           ///< current game runs in Hard Mode
    uint8_t worldSelect_ = 1;         ///< title world selection (1..8)
    bool ending_ = false;             ///< CastleMessage is the Princess ending
    uint8_t castleMsgStage_ = 0;      ///< lines revealed (0-based)
    uint8_t castleMsgTimer_ = 0;      ///< ticks on the current message line
    /// Authored boss room: Bowser sleeps until the screen reaches him.
    bool bossAwake_ = true;
    /// Authored Bowser's Flame stream ($15 object) state.
    bool flameStreamArmed_ = false;
    uint16_t flameStreamTimer_ = 0;
    uint8_t flameStreamSpawnCount_ = 0;
    uint8_t timeTick_ = 0;
    /// SMB1 StompTimer: frame timer incremented by a stomp and decremented
    /// once per tick; added to StompChainCounter when selecting the award.
    uint8_t stompTimer_ = 0;
    uint8_t pendingWarp_ = 0xFF;
    uint8_t fireworksDue_ = 0;      ///< bursts earned by the timer digit at the flag
    uint8_t fireworksLeft_ = 0;     ///< bursts still to fire
    uint8_t fireworkTimer_ = 0;
    uint8_t fireworkLaunchCount_ = 0;
    LevelId pendingLevel_ = LevelId::World11;
    bool pendingKeepPower_ = false;
    bool continueAvailable_ = false;
    LevelId continueLevel_ = LevelId::World11;
    bool checkpointReached_ = false;

    // Main-room state preserved while inside a sub-room.
    Block savedBlocks_[kMaxBlocks];
    Enemy savedEnemies_[kMaxEnemies];
    Vine savedVines_[kMaxVines];
    int savedBlockCount_ = 0;
    int savedEnemyCount_ = 0;
    int savedVineCount_ = 0;
    float savedCameraX_ = 0.0f;
    uint8_t savedRoom_ = 0;
    /// Coin Heaven extra coin table loaded once per life.
    bool extraCoinsLoaded_ = false;
    /// Index in vines[] while climbing (-1 = not on a vine).
    int8_t climbVine_ = -1;
    /// Return target recorded when a vine warp fires (the main room and the
    /// vine block tile the hero lands on after Coin Heaven).
    uint8_t vineReturnRoom_ = 0;
    uint8_t vineReturnTx_ = 0;
    uint8_t vineReturnBlockTy_ = 0;
    /// Loop commands: legacy 4-4 entries are armed once the hero is left of
    /// the trigger column (re-armed on every loop-back); nonzero `puzzle`
    /// entries record a pass/fail verdict until the group's last check acts.
    bool loopArmed_[kMaxLoops] = {};
    bool loopPassed_[kMaxLoops] = {};

    // --- Setup ------------------------------------------------------------
    void startLevel(LevelId id, bool keepPlayerPower);
    void startLevelWithCard(LevelId id, bool keepPlayerPower);
    void enterTitle();
    void startFromTitle(bool continueRun);
    void advanceLevel();
    void enterRoom(uint8_t targetRoom, WarpArrival arrival, uint16_t toX, uint8_t toFeetY);
    void applyWarp(const WarpDef& warp);
    void buildBlocks(uint8_t roomIndex);
    void buildEnemies(uint8_t roomIndex);
    void loadRoomObjects(uint8_t roomIndex);
    void buildRoomHazards(uint8_t roomIndex);
    void buildTrampolines(uint8_t roomIndex);
    void buildLava(uint8_t roomIndex);
    void buildFireBars(uint8_t roomIndex);
    void buildPodoboos(uint8_t roomIndex);
    void buildCurrents(uint8_t roomIndex);
    void buildCorals(uint8_t roomIndex);
    void buildCannons(uint8_t roomIndex);
    void buildBossRoom(uint8_t roomIndex);
    void armBossRoom(int worldNumber, int bx, int by, int axeTx, int axeTy,
                     int bridgeTx, int bridgeTy, int bridgeWidth);
    void initCoins();
    void initPlatforms();
    MusicCue roomMusic() const;
    /// SMB1 SecondaryHardMode: the level's forced flag (5-3/5-4, world 6+) or
    /// the session's PrimaryHardMode (which implies secondary in SMB1).
    bool secondaryHard() const { return def().secondaryHardMode || hardMode_; }
    /// SMB1 Lakitu Stop_Frenzy (`lakituStopX`): no new Lakitu spawns or
    /// respawns once the screen right edge + 48 px reaches the stop column.
    bool lakituSpawnStopped() const;

    // --- Tick pieces ------------------------------------------------------
    void emitSfx(Sfx s);
    void addScore(uint16_t v);
    void addScorePopup(uint16_t v, float x, float y);
    void addOneUpPopup(float x, float y);
    void addCoin();
    void addPopup(float x, float y, uint16_t value, bool oneUp);
    void spawnItem(ItemType type, int tx, int ty);
    void spawnDebris(float x, float y);
    void addLife();

    void handleCeilingBump();
    void handleFlagpole();
    void handleWarps();
    void handleLoops();
    /// Loops: reset all armed/verdict state (startLevel / room reload).
    void resetLoopState();
    /// Loops: teleport to destTileX/destFeetRow, rewind camera, rebuild the
    /// room's blocks/enemies/fire bars/Podoboos/boss and play Sfx::Pipe.
    void performLoopback(const LoopDef& lp);
    void stepFlyingParatroopa(Enemy& e);
    bool standingOnPlatform(const Platform& p) const;
    bool canShiftPlayerX(float dx) const;
    void stepPlatforms();
    void applyPlatformCarry();
    void stepTrampolines();
    void stepFireBars();
    void stepPodoboos();
    void stepFlameStream();
    void stepFlames();
    void stepBoss();
    void stepHammers();
    void stepCastleVictory();
    void stepCastleMessage();
    float bossSupportY() const;
    void throwHammer();
    void defeatBoss();
    void triggerAxe();
    bool touchesLava() const;

    void stepEnemies();
    /// SMB1 OffscreenBoundsCheck: erase a normal enemy beyond the extended
    /// screen bounds (returns true when it was erased).
    bool eraseIfOffscreen(Enemy& e);
    void stepBulletBillFrenzy();
    void stepWaterFrenzy();
    void stepFlyingFrenzy();
    void stepPiranha(Enemy& e);
    void stepBlooper(Enemy& e);
    void stepHammerBro(Enemy& e, int enemyIndex);
    bool spawnHammerBroHammer(int enemyIndex);
    void stepLakitu(Enemy& e);
    void activateLakitu(Enemy& e);
    void spawnSpinyEgg(const Enemy& lakitu);
    void stepSpinyEgg(Enemy& e);
    void stepCannons();
    void spawnBulletBill(const Cannon& cannon);
    void stepVines();
    void spawnVine(int tx, int ty);
    int findClimbVine() const;
    void stepClimb(const InputState& in, bool jumpPressed);
    void loadExtraCoins();
    void exitCoinHeaven();
    bool hasFloorUnder(const Enemy& e) const;
    bool playerOverPipe(const Enemy& e) const;
    void stepItems();
    void stepFireballs();
    void stepPlayerEnemyInteractions();
    void stepCoins();
    void stepTimers();
    void stepEffects();
    void updateCamera();

    bool moveBox(float& x, float& y, int w, int h, float dx, float dy,
                 bool& hitWall, bool& hitFloor) const;
    void breakBrick(int blockIndex);
    void bumpEnemiesOnBlock(int tx, int ty);
    void awardFloateyPoints(uint8_t control, float x, float y);
    void awardStomp(float x, float y);
    void awardShellKick(float x, float y);
    void bouncePlayer();
    void kickShell(Enemy& e, int dir);
    void hurtPlayer();
    void die();
    void beginGrow();
    void respawnAfterDeath();
    void spawnFireball();
    void collectItem(Item& it);
    bool overlapPlayer(float x, float y, int w, int h) const;
};

}  // namespace superpixelroot::rules
