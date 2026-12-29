#include "scenes/SuperPixelrootScene.h"

#include <cmath>
#include <cstdio>

#include <graphics/Color.h>
#include <graphics/Font.h>

#include "GameConstants.h"
#include "assets/Font8x8.h"
#include "assets/PlayerSprites.h"
#include "assets/SpriteBank.h"
#include "scenes/SuperPixelrootPalette.h"

namespace pr32 = pixelroot32;

namespace superpixelroot {

namespace {

using pr32::graphics::Color;
using pr32::graphics::Font;
using pr32::graphics::Sprite4bpp;

using namespace palette;

// Jump animation frame (0 takeoff, 1 rise, 2 apex/slow, 3 fall) from vy (px/tick).
inline uint8_t jumpFrameFor(float vy) {
    if (vy < -2.4f) return 0u;
    if (vy < -0.8f) return 1u;
    if (vy < 1.2f) return 2u;
    return 3u;
}

}  // namespace

// ---------------------------------------------------------------------------
// Sprites, popups and in-world texts
// ---------------------------------------------------------------------------
void SuperPixelrootScene::drawEnemies(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    for (int i = 0; i < world.enemyCount; ++i) {
        const rules::Enemy& e = world.enemies[i];
        if (e.state == rules::EnemyState::Inactive ||
            e.state == rules::EnemyState::Dead) {
            continue;
        }
        if (e.type == rules::EnemyType::PiranhaPlant) {
            if (e.state != rules::EnemyState::Piranha || e.emerge == 0) continue;
            const uint8_t frame = static_cast<uint8_t>((e.animTicks / 12) % 2);
            const Sprite4bpp* spr = &kEnemies[kPiranhaClosed + frame];
            // 16x24 art bottom-aligned in the 16x32 cell.
            renderer.drawSprite(*spr, rnd(e.x),
                                rnd(e.y + static_cast<float>(e.h) - 32.0f), 0, false);
            continue;
        }
        const bool flip = e.dir > 0;  // art faces left
        if (e.type == rules::EnemyType::Goomba) {
            const Sprite4bpp* spr = (e.state == rules::EnemyState::Squashed)
                ? &kEnemies[kGoombaFlat]
                : &kEnemies[kGoombaWalk0 + (e.animTicks / 8) % kGoombaWalkFrames];
            renderer.drawSprite(*spr, rnd(e.x - 1.0f), rnd(e.y + static_cast<float>(e.h) - 16.0f),
                                0, flip);
        } else if (e.type == rules::EnemyType::CheepRed ||
                   e.type == rules::EnemyType::CheepGray ||
                   e.type == rules::EnemyType::Blooper) {
            uint8_t base = kCheepRed0;
            if (e.type == rules::EnemyType::CheepGray) base = kCheepGray0;
            else if (e.type == rules::EnemyType::Blooper) base = kBlooper0;
            const uint8_t frame = static_cast<uint8_t>((e.animTicks / 8) % 2);
            renderer.drawSprite(kEnemies[base + frame], rnd(e.x - 1.0f),
                                rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
        } else if (e.type == rules::EnemyType::Buzzy) {
            if (e.state == rules::EnemyState::Walk) {
                const Sprite4bpp* spr =
                    &kEnemies[kBuzzyWalk0 + (e.animTicks / 8) % 2];
                renderer.drawSprite(*spr, rnd(e.x - 1.0f),
                                    rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
            } else {
                const uint8_t frame = (e.state == rules::EnemyState::ShellMoving)
                    ? static_cast<uint8_t>((e.animTicks / 2) % 2)
                    : 0;
                renderer.drawSprite(kEnemies[kBuzzyShell0 + frame],
                                    rnd(e.x - 1.0f),
                                    rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
            }
        } else if (e.type == rules::EnemyType::HammerBro) {
            // SMB1 state d3 (hammer throw pose) while the held hammer waits
            // above the head; otherwise the walk cycle. Art is 16x24 in a
            // 16x32 cell, bottom-aligned.
            bool pose = false;
            for (const rules::Hammer& hm : world.hammers) {
                if (hm.active && hm.holdTicks > 0 && hm.owner == i) {
                    pose = true;
                    break;
                }
            }
            const uint8_t base = pose ? kHammerBroThrow0 : kHammerBroWalk0;
            const uint8_t frame = static_cast<uint8_t>((e.animTicks / 8) % 2);
            renderer.drawSprite(kEnemies[base + frame], rnd(e.x - 1.0f),
                                rnd(e.y + static_cast<float>(e.h) - 32.0f), 0, flip);
        } else if (e.type == rules::EnemyType::Spiny) {
            // Egg frames while falling (spinyEgg), then the Spiny walk frames.
            const uint8_t base = e.spinyEgg ? kSpinyEgg0 : kSpinyWalk0;
            const uint8_t frame = static_cast<uint8_t>((e.animTicks / 8) % 2);
            renderer.drawSprite(kEnemies[base + frame], rnd(e.x - 1.0f),
                                rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
        } else if (e.type == rules::EnemyType::Lakitu) {
            // SMB1 EnemyGfxHandler: alternate raised-arm frame during the last
            // $10 ticks of the FrenzyEnemyTimer. Art is 16x24 in a 16x32 cell.
            const bool pose = e.lakituEggTimer > 0 &&
                e.lakituEggTimer <= rules::World::kLakituThrowPoseTicks;
            renderer.drawSprite(kEnemies[pose ? kLakitu1 : kLakitu0],
                                rnd(e.x - 1.0f),
                                rnd(e.y + static_cast<float>(e.h) - 32.0f), 0, flip);
        } else if (e.type == rules::EnemyType::BulletBill) {
            renderer.drawSprite(kEnemies[kBulletBill], rnd(e.x - 1.0f),
                                rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
        } else {
            const bool red = (e.type == rules::EnemyType::RedKoopa);
            if (e.state == rules::EnemyState::Walk) {
                // Koopa art is 16x24 (NES size) bottom-aligned in its 16x32
                // cell, so the 24 px hitbox lines up with the feet and cap.
                uint8_t base = red ? kKoopaRedWalk0 : kKoopaWalk0;
                if (e.type == rules::EnemyType::ParatroopaGreen ||
                    e.type == rules::EnemyType::ParatroopaGreenFly) {
                    base = kKoopaParaWalk0;
                }
                if (e.type == rules::EnemyType::ParatroopaRed) base = kKoopaRedParaWalk0;
                const Sprite4bpp* spr =
                    &kEnemies[base + (e.animTicks / 8) % kKoopaWalkFrames];
                renderer.drawSprite(*spr, rnd(e.x - 1.0f),
                                    rnd(e.y + static_cast<float>(e.h) - 32.0f), 0, flip);
            } else {
                const uint8_t frame = (e.state == rules::EnemyState::ShellMoving)
                    ? static_cast<uint8_t>((e.animTicks / 2) % kShellSpinFrames)
                    : 0;
                const uint8_t base = red ? kShellRed0 : kShellSpin0;
                const Sprite4bpp* spr = &kEnemies[base + frame];
                renderer.drawSprite(*spr, rnd(e.x - 1.0f),
                                    rnd(e.y + static_cast<float>(e.h) - 16.0f), 0, flip);
            }
        }
    }
}

void SuperPixelrootScene::drawItems(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    for (const rules::Item& it : world.items) {
        if (!it.active) continue;
        const Sprite4bpp* spr = nullptr;
        switch (it.type) {
            case rules::ItemType::Mushroom:
                spr = &kItems[kItemMushroom];
                break;
            case rules::ItemType::OneUp:
                spr = &kItems[kItemOneUp];
                break;
            case rules::ItemType::FireFlower:
                spr = &kItems[kItemFireFlower0 + ((animCounter / 8) % 2)];
                break;
            case rules::ItemType::Star:
                spr = &kItems[kItemStar];
                break;
        }
        if (spr != nullptr) {
            renderer.drawSprite(*spr, rnd(it.x - 2.0f),
                                rnd(it.y + static_cast<float>(it.h) - 16.0f), 0, false);
        }
    }
    for (const rules::Fireball& f : world.fireballs) {
        if (!f.active) continue;
        const Sprite4bpp* spr = &kItems[kItemFireball0 + ((f.anim / 4) % 4)];
        renderer.drawSprite(*spr, rnd(f.x - 4.0f), rnd(f.y - 4.0f), 0, false);
    }
    for (const rules::Debris& d : world.debris) {
        if (!d.active) continue;
        renderer.drawSprite(kItems[kItemBrickPiece], rnd(d.x - 8.0f), rnd(d.y - 8.0f), 0, false);
    }
}

void SuperPixelrootScene::drawFireworks(pr32::graphics::Renderer& renderer) {
    static constexpr int8_t kDx[8] = {1, 1, 0, -1, -1, -1, 0, 1};
    static constexpr int8_t kDy[8] = {0, -1, -1, -1, 0, 1, 1, 1};
    for (const rules::Firework& fw : world.fireworks) {
        if (!fw.active) continue;
        const int cx = rnd(fw.x);
        const int cy = rnd(fw.y);
        const int t = fw.timer;
        const Color col = t < 10 ? kColYellow : (t < 20 ? kColOrange : kColWhite);
        const int r = 2 + t / 2;
        for (int i = 0; i < 8; ++i) {
            renderer.drawFilledRectangle(cx + kDx[i] * r - 2, cy + kDy[i] * r - 2,
                                         4, 4, col);
            if (t < 8) {
                renderer.drawFilledRectangle(cx + kDx[i] * (r / 2) - 1,
                                             cy + kDy[i] * (r / 2) - 1,
                                             2, 2, kColWhite);
            }
        }
        renderer.drawFilledRectangle(cx - 2, cy - 2, 4, 4, col);
    }
}

void SuperPixelrootScene::drawPopups(pr32::graphics::Renderer& renderer) {
    char buf[12];
    for (const rules::Popup& p : world.popups) {
        if (!p.active) continue;
        if (p.oneUp) {
            std::snprintf(buf, sizeof(buf), "1UP");
        } else {
            std::snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(p.value));
        }
        renderer.drawText(buf, rnd(p.x) - 8, rnd(p.y), kColWhite, 1,
                          &generated::kFont);
    }
}

void SuperPixelrootScene::drawPlayer(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    using namespace assets::player_sprites;
    const rules::PlayerState& p = world.player;
    if (!p.visible) return;
    if (p.invulnerable && ((p.invulnTimer / 4) % 2 == 0)) return;

    bool useBig = p.big;
    if (world.phase == rules::Phase::Growing) {
        useBig = ((p.animTicks / 4) % 2) == 0;
    } else if (world.phase == rules::Phase::Shrinking) {
        useBig = ((p.animTicks / 4) % 2) != 0;
    }

    uint8_t slot = p.fire ? 1 : 0;
    // Starman: flash the hero by alternating the normal and fire palettes.
    if (p.starTicks > 0) slot = ((animCounter / 3) % 2) ? 1 : 0;

    // Resolve the SMB1 state to a logical pose; PlayerSprites owns the frame
    // bank lookup, mirroring and foot anchor. Walk/run frames are indexed by
    // ground distance (animDistance) instead of animTicks, so the cycle is
    // locked to the ground covered at crawl, walk and run speed alike.
    PlayerFrame frame;
    if (world.phase == rules::Phase::Dying) {
        frame = frameFor(PlayerPose::Dead, false, p.facingRight, 0);
    } else if (world.phase == rules::Phase::FlagSlide) {
        frame = frameFor(PlayerPose::Climb, useBig, p.facingRight,
                         static_cast<uint8_t>((p.animTicks / 4) % kClimbFrames));
    } else if (world.phase == rules::Phase::FlagWalk) {
        // Walk to the castle door along the ground.
        frame = frameFor(PlayerPose::Walk, useBig, p.facingRight,
                         static_cast<uint8_t>((p.animTicks / 6) % kWalkFrames));
    } else if (p.climbing) {
        frame = frameFor(PlayerPose::Climb, useBig, p.facingRight,
                         static_cast<uint8_t>((p.animTicks / 4) % kClimbFrames));
    } else if (useBig && p.crouching) {
        frame = frameFor(PlayerPose::Crouch, true, p.facingRight, 0);
    } else if (world.phase == rules::Phase::Playing && !p.onGround) {
        frame = frameFor(PlayerPose::Jump, useBig, p.facingRight,
                         jumpFrameFor(p.vy));
    } else if (world.phase == rules::Phase::Playing && p.skidding) {
        frame = frameFor(PlayerPose::Skid, useBig, p.facingRight, 0);
    } else if (world.phase == rules::Phase::PipeWarp) {
        frame = frameFor(PlayerPose::Walk, useBig, p.facingRight,
                         static_cast<uint8_t>((p.animTicks / 6) % kWalkFrames));
    } else if (world.phase == rules::Phase::Playing &&
               std::fabs(p.vx) > 0.1f) {
        const uint8_t index = distanceFrameIndex(p.animDistance);
        const PlayerPose pose = std::fabs(p.vx) > 1.6f ? PlayerPose::Run
                                                        : PlayerPose::Walk;
        frame = frameFor(pose, useBig, p.facingRight, index);
    } else {
        frame = frameFor(PlayerPose::Idle, useBig, p.facingRight,
                         static_cast<uint8_t>((p.animTicks / 32) % kIdleFrames));
    }

    if (frame.sprite == nullptr) return;
    // The frame's feet baseline (footY from its top edge) lands on the hitbox
    // feet; the small hero is 16 px wide (art centred on the 12 px hitbox).
    const float feetY = p.y + static_cast<float>(p.height);
    renderer.drawSprite(*frame.sprite, rnd(p.x - 2.0f),
                        rnd(feetY - static_cast<float>(frame.footY)),
                        slot, frame.flipX);
}

void SuperPixelrootScene::drawLevelTexts(pr32::graphics::Renderer& renderer) {
    // Decorative level texts (e.g. the warp zone sign); drawn in room-local
    // coordinates while the world camera offset is active.
    const rules::LevelDef& d = world.def();
    const Font* font = &generated::kFont;
    for (int i = 0; i < d.textCount; ++i) {
        const level_data::TextDef& t = d.texts[i];
        if (t.room != world.room || t.text == nullptr) continue;
        int x = static_cast<int>(t.x) * TILE_SIZE;
        const int y = static_cast<int>(t.y) * TILE_SIZE + 4;
        if (t.text[0] != '\0' && t.text[1] == '\0') x += 4;  // single glyph centred
        renderer.drawText(t.text, x, y, kColWhite, 1, font);
    }
}

}  // namespace superpixelroot
