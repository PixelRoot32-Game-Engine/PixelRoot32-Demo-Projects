#pragma once

#include <cstdint>

#include "rules/SmbPhysics.h"

namespace superpixelroot::rules {

/**
 * @file World.h
 * @brief Engine-free Super Mario Bros. World 1-1 simulation.
 *
 * `World` owns every game decision: SMB motion numbers (via SmbPhysics), blocks,
 * power-ups, enemies, shells, fireballs, coins, scoring, progress, pipe warps,
 * flagpole clear sequence, death/lives and the camera.
 *
 * The scene adapter runs one `World` tick per 60 Hz step. While the player is
 * controllable the adapter moves the engine `KinematicActor` with the velocity
 * from `beginTick()` (`KinematicActor::moveAndSlide` against physics bodies
 * built from the exported tilemap behavior layer) and reports the resolved
 * position and contacts through `afterPlayerMove()`. All other phases move the
 * player inside `endTick()` and the adapter mirrors the position.
 */

enum class LevelId : uint8_t { Overworld = 0, Bonus = 1 };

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
    LevelComplete,
    GameOver,
};

/// Engine-free SFX ids (the scene maps them to the generated ToolSuite bank).
enum class Sfx : uint8_t {
    JumpSmall, JumpBig, Coin, Bump, BrickBreak, Stomp, Kick,
    PowerupAppear, PowerupPickup, Fireball, Pipe, OneUp, Flagpole,
    Death, Pause, Firework,
};

enum class MusicCue : uint8_t { None, Stop, Overworld, Underground, Clear, Death, GameOver };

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
};

enum class BlockKind : uint8_t { QuestionCoin, QuestionPower, Brick, TenCoinBrick, HiddenOneUp };
enum class BlockState : uint8_t { Active, Used, Broken };

struct Block {
    BlockKind kind = BlockKind::QuestionCoin;
    BlockState state = BlockState::Active;
    uint8_t tx = 0;
    uint8_t ty = 0;
    uint8_t bumpTimer = 0;
    uint8_t coinsLeft = 0;
};

struct Coin {
    uint8_t tx = 0;
    uint8_t ty = 0;
    bool collected = false;
};

enum class EnemyType : uint8_t { Goomba, Koopa };
enum class EnemyState : uint8_t { Inactive, Walk, Squashed, ShellIdle, ShellMoving, Dead };

struct Enemy {
    EnemyType type = EnemyType::Goomba;
    EnemyState state = EnemyState::Inactive;
    float x = 0.0f, y = 0.0f, vx = 0.0f, vy = 0.0f;
    int8_t dir = -1;
    int w = 14, h = 14;
    uint32_t animTicks = 0;
    uint8_t timer = 0;
    uint8_t spawnX = 0, spawnFeetRow = 13;
    bool spawned = false;
};

enum class ItemType : uint8_t { Mushroom, OneUp, FireFlower };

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

class World {
public:
    static constexpr int kMaxBlocks = 48;
    static constexpr int kMaxCoins = 32;
    static constexpr int kMaxEnemies = 24;
    static constexpr int kMaxItems = 8;
    static constexpr int kMaxFireballs = 4;
    static constexpr int kMaxPopups = 32;
    static constexpr int kMaxDebris = 32;
    static constexpr int kMaxSfxEvents = 12;

    static constexpr uint16_t kInitialTime = 400;
    static constexpr uint8_t kTimeUnitTicks = 24;
    static constexpr uint8_t kGrowTicks = 48;
    static constexpr uint8_t kShrinkTicks = 48;
    static constexpr uint16_t kInvulnTicks = 120;
    static constexpr uint8_t kSquashTicks = 30;
    static constexpr uint8_t kPopupTicks = 48;
    static constexpr uint8_t kDebrisTicks = 90;
    static constexpr uint8_t kPipeTicks = 28;

    // --- Simulation state (public so the scene adapter and host tests can
    //     read it without boilerplate getters) ------------------------------
    LevelId level = LevelId::Overworld;
    Phase phase = Phase::Playing;
    PlayerState player;

    Block blocks[kMaxBlocks];
    int blockCount = 0;

    Coin bonusCoins[kMaxCoins];
    int bonusCoinCount = 0;

    Enemy enemies[kMaxEnemies];
    int enemyCount = 0;

    Item items[kMaxItems];
    Fireball fireballs[kMaxFireballs];
    Popup popups[kMaxPopups];
    Debris debris[kMaxDebris];

    uint32_t score = 0;
    uint16_t coinsCollected = 0;
    uint8_t lives = 3;
    uint16_t timeLeft = kInitialTime;
    float cameraX = 0.0f;
    uint8_t stompChain = 0;
    uint8_t phaseTimer = 0;
    uint8_t levelRevision = 0;

    // --- Lifecycle --------------------------------------------------------
    /// Starts a new game: 3 lives, score 0, small player, overworld start.
    void newGame();

    /// One 60 Hz tick, engine-driven player variant:
    ///   beginTick(input) -> adapter moves KinematicActor -> afterPlayerMove()
    ///   -> endTick().
    void beginTick(const InputState& input);
    void afterPlayerMove(float x, float y, bool onGround, bool onCeiling, bool onWall);
    void endTick();

    /// True while the adapter should move the engine KinematicActor this tick.
    bool isEngineDriven() const { return phase == Phase::Playing; }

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
    /// active level (interactive blocks, broken bricks and the hidden block
    /// included).
    bool isCellSolid(int tx, int ty) const;

    /// Finds the interactive block at a tile cell, or -1.
    int findBlock(int tx, int ty) const;

    /// Size of the active level in tiles.
    int mapWidth() const { return mapW_; }
    int mapHeight() const { return mapH_; }

    /// Interactive block hit from below (also used by host tests).
    void bumpBlockAt(int tx, int ty);

    // --- Host-test helpers -------------------------------------------------
    void teleportPlayerFeet(float x, float feetY);
    /// Resets the game and starts directly in the bonus room (tools/tests).
    void debugStartInBonusRoom();
    void hurtPlayerForTest() { hurtPlayer(); }
    void forcePhase(Phase p) { phase = p; }
    /// Runs a rules-only tick with no external collider (host tests drive the
    /// player position themselves through teleportPlayerFeet()).
    void debugStep(const InputState& input);

private:
    const uint8_t* baseSolid_ = nullptr;
    int mapW_ = 0;
    int mapH_ = 0;
    int baseW_ = 0;
    int baseH_ = 0;

    InputState input_;
    bool prevJump_ = false;
    bool prevRun_ = false;
    bool prevStart_ = false;
    bool ceilingHit_ = false;
    bool growToFire_ = false;
    bool flagGrabbed_ = false;
    uint8_t timeTick_ = 0;

    // Overworld state preserved while inside the bonus room.
    Block savedBlocks_[kMaxBlocks];
    Enemy savedEnemies_[kMaxEnemies];
    int savedBlockCount_ = 0;
    int savedEnemyCount_ = 0;
    float savedCameraX_ = 0.0f;

    // --- Setup ------------------------------------------------------------
    void enterOverworldStart(bool resetBonusCoins);
    void enterBonusRoom();
    void returnToOverworld();
    void buildBlocks();
    void buildEnemies();
    void restoreOverworldState();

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
    void handlePipes();
    void handleBonusExit();

    void stepEnemies();
    void stepItems();
    void stepFireballs();
    void stepPlayerEnemyInteractions();
    void stepBonusCoins();
    void stepTimers();
    void updateCamera();

    bool moveBox(float& x, float& y, int w, int h, float dx, float dy,
                 bool& hitWall, bool& hitFloor) const;
    void breakBrick(int blockIndex);
    void bumpEnemiesOnBlock(int tx, int ty);
    void awardStomp(float x, float y);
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
