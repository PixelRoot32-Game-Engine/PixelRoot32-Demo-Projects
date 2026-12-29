#include "scenes/SuperPixelrootScene.h"

#include <graphics/Color.h>

#include "GameConstants.h"
#include "assets/SpriteBank.h"
#include "scenes/SuperPixelrootLevelVisuals.h"
#include "scenes/SuperPixelrootPalette.h"

namespace pr32 = pixelroot32;

namespace superpixelroot {

namespace {

using pr32::graphics::Color;
using pr32::graphics::Sprite4bpp;

using namespace palette;

}  // namespace

// ---------------------------------------------------------------------------
// Flat procedural art drawn by the scene (not painted in the tilemap)
// ---------------------------------------------------------------------------
void SuperPixelrootScene::drawPlatforms(pr32::graphics::Renderer& renderer) {
    for (int i = 0; i < world.platformCount; ++i) {
        const rules::Platform& p = world.platforms[i];
        const int x = rnd(p.x);
        const int y = rnd(p.y);
        const int w = p.w;
        if (p.kind == rules::PlatformKind::Balance && y > 2 * TILE_SIZE + 8) {
            // Balance lift: the vertical rope hangs from the pulley bar on
            // row 2 down to the platform top and follows it as it moves.
            renderer.drawFilledRectangle(x + w / 2 - 1, 2 * TILE_SIZE + 7, 2,
                                         y - (2 * TILE_SIZE + 7), kColWhite);
        }
        // Flat platform: yellow top band, orange body with charcoal notches,
        // charcoal underside (mirrors the reference's orange strip).
        renderer.drawFilledRectangle(x, y, w, 4, kColYellow);
        renderer.drawFilledRectangle(x, y + 4, w, 8, kColOrange);
        renderer.drawFilledRectangle(x, y + 12, w, 4, kColCharcoal);
        for (int nx = 6; nx < w - 4; nx += 14) {
            renderer.drawFilledRectangle(x + nx, y + 4, 4, 4, kColCharcoal);
        }
    }
}

void SuperPixelrootScene::drawBlocksOverlay(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    const bool overworldTheme = isSkyTheme(world.roomTheme()) || world.underwater();
    auto eraseTile = [&](int x, int y) {
        if (overworldTheme) {
            renderer.drawFilledRectangleW(x, y, TILE_SIZE, TILE_SIZE, kColSkyBlue);
        } else {
            renderer.drawFilledRectangle(x, y, TILE_SIZE, TILE_SIZE, kColBlack);
        }
    };

    // Collected coins of the current room are erased to the room background.
    for (int i = 0; i < world.coinCount; ++i) {
        const rules::Coin& c = world.coins[i];
        if (c.room == world.room && c.collected) {
            eraseTile(c.tx * TILE_SIZE, c.ty * TILE_SIZE);
        }
    }

    // Broken bricks are erased to the room background.
    for (int i = 0; i < world.blockCount; ++i) {
        const rules::Block& b = world.blocks[i];
        if (b.state == rules::BlockState::Broken) {
            eraseTile(b.tx * TILE_SIZE, b.ty * TILE_SIZE);
        }
    }
    // Vine blocks (no exported tilemap art yet; bench/tool blocks): flat
    // maroon brick with a crimson top edge and black mortar.
    for (int i = 0; i < world.blockCount; ++i) {
        const rules::Block& b = world.blocks[i];
        if (b.state != rules::BlockState::Active ||
            b.kind != rules::BlockKind::VineBrick) {
            continue;
        }
        const int x = b.tx * TILE_SIZE;
        const int y = b.ty * TILE_SIZE;
        renderer.drawFilledRectangle(x, y, TILE_SIZE, TILE_SIZE, kColMaroon);
        renderer.drawFilledRectangle(x, y, TILE_SIZE, 2, kColCrimson);
        renderer.drawFilledRectangle(x, y + 7, TILE_SIZE, 1, kColBlack);
        renderer.drawFilledRectangle(x + 7, y, 1, 7, kColBlack);
        renderer.drawFilledRectangle(x + 3, y + 8, 1, 8, kColBlack);
        renderer.drawFilledRectangle(x + 12, y + 8, 1, 8, kColBlack);
    }
    // Used blocks (question blocks after being hit, hidden block revealed).
    for (int i = 0; i < world.blockCount; ++i) {
        const rules::Block& b = world.blocks[i];
        if (b.state == rules::BlockState::Used) {
            renderer.drawSprite(kExtraTiles[kTileUsedBlock], b.tx * TILE_SIZE,
                                b.ty * TILE_SIZE, 0, false);
        }
    }
}

void SuperPixelrootScene::drawProceduralRoom(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    const LevelVisuals& vis = visualsFor(world.level);
    if (world.room < vis.roomLayer->roomCount) return;
    const int w = world.mapWidth();
    const int h = world.mapHeight();
    // Flat cloud platforms: white blocks with a gray underside and a small
    // gray puff highlight (Coin Heaven sky room).
    for (int ty = 0; ty < h; ++ty) {
        for (int tx = 0; tx < w; ++tx) {
            if (!world.isCellSolid(tx, ty)) continue;
            const int x = tx * TILE_SIZE;
            const int y = ty * TILE_SIZE;
            renderer.drawFilledRectangle(x, y, TILE_SIZE, TILE_SIZE, kColWhite);
            renderer.drawFilledRectangle(x, y + 12, TILE_SIZE, 4, kColGray);
            renderer.drawFilledRectangle(x + 2, y + 2, 5, 2, kColGray);
        }
    }
    // Coin Heaven coins come from the extra coin table, not a tilemap.
    for (int i = 0; i < world.coinCount; ++i) {
        const rules::Coin& c = world.coins[i];
        if (c.room != world.room || c.collected) continue;
        const uint8_t frame = static_cast<uint8_t>((animCounter / 8) % 4);
        renderer.drawSprite(kItems[kItemCoin0 + frame],
                            c.tx * TILE_SIZE, c.ty * TILE_SIZE, 0, false);
    }
}

void SuperPixelrootScene::drawVines(pr32::graphics::Renderer& renderer) {
    // SMB1 beanstalk: a dark green stem with a bright green core and
    // alternating leaf blocks along the grown height.
    for (int i = 0; i < world.vineCount; ++i) {
        const rules::Vine& v = world.vines[i];
        if (!v.active || v.height <= 0.0f) continue;
        const int cx = static_cast<int>(v.tx) * TILE_SIZE + 8;
        const int top = rnd(v.topY());
        const int base = rnd(v.baseY);
        if (base <= top) continue;
        renderer.drawFilledRectangle(cx - 2, top, 4, base - top, kColGreenDark);
        renderer.drawFilledRectangle(cx - 1, top, 2, base - top, kColGreen);
        int n = 0;
        for (int y = top + 2; y + 4 <= base; y += 8, ++n) {
            if ((n & 1) == 0) {
                renderer.drawFilledRectangle(cx + 1, y, 5, 4, kColGreen);
            } else {
                renderer.drawFilledRectangle(cx - 6, y, 5, 4, kColGreenDark);
            }
        }
        renderer.drawFilledRectangle(cx - 3, top, 6, 3, kColGreen);
    }
}

void SuperPixelrootScene::drawTrampolines(pr32::graphics::Renderer& renderer) {
    const bool overworldTheme = isSkyTheme(world.roomTheme());
    for (int i = 0; i < world.trampolineCount; ++i) {
        const rules::Trampoline& t = world.trampolines[i];
        const int x = static_cast<int>(t.tx) * TILE_SIZE;
        const int cellTop = static_cast<int>(t.ty) * TILE_SIZE;
        const int bottom = cellTop + 2 * TILE_SIZE;
        // The board is drawn by the scene (not painted in the tilemap):
        // erase its two cells to the room background first.
        if (overworldTheme) {
            renderer.drawFilledRectangleW(x, cellTop, TILE_SIZE, 2 * TILE_SIZE, kColSkyBlue);
        } else {
            renderer.drawFilledRectangle(x, cellTop, TILE_SIZE, 2 * TILE_SIZE, kColBlack);
        }
        // Flat springboard: white plate with a charcoal rim, orange coil with
        // charcoal gaps and a charcoal base. The plate follows the SMB1
        // compression offsets (+8, +16, +8, 0 px); the base stays grounded.
        const int top = cellTop + static_cast<int>(rules::trampolineTopOffset(t.anim));
        renderer.drawFilledRectangle(x, top, TILE_SIZE, 4, kColWhite);
        renderer.drawFilledRectangle(x, top + 4, TILE_SIZE, 2, kColCharcoal);
        const int coilTop = top + 6;
        const int coilBottom = bottom - 4;
        if (coilBottom > coilTop) {
            renderer.drawFilledRectangle(x + 4, coilTop, 8, coilBottom - coilTop, kColOrange);
            for (int y = coilTop + 2; y + 2 <= coilBottom; y += 6) {
                renderer.drawFilledRectangle(x + 4, y, 8, 2, kColCharcoal);
            }
        }
        renderer.drawFilledRectangle(x, bottom - 4, TILE_SIZE, 4, kColCharcoal);
    }
}

void SuperPixelrootScene::drawLava(pr32::graphics::Renderer& renderer) {
    const bool sky = isSkyTheme(world.roomTheme());
    const int wobble = static_cast<int>((animCounter / 8) % 16);
    for (int i = 0; i < world.lavaCount; ++i) {
        const rules::Lava& l = world.lava[i];
        const int x = static_cast<int>(l.tx) * TILE_SIZE;
        const int y = static_cast<int>(l.ty) * TILE_SIZE;
        const int w = static_cast<int>(l.w) * TILE_SIZE;
        const int h = static_cast<int>(l.h) * TILE_SIZE;
        // The pool cells are not painted in the tilemap: clear to the room
        // backdrop first, then draw the flat lava (red body, orange surface
        // band, yellow crests drifting along the top).
        if (sky) {
            renderer.drawFilledRectangleW(x, y, w, h, kColSkyBlue);
        } else {
            renderer.drawFilledRectangle(x, y, w, h, kColBlack);
        }
        renderer.drawFilledRectangle(x, y + 4, w, h - 4, kColRed);
        renderer.drawFilledRectangle(x, y, w, 4, kColOrange);
        for (int bx = 0; bx < w; bx += TILE_SIZE) {
            const int dx = (wobble + (bx / TILE_SIZE) * 5) % TILE_SIZE;
            if (bx + dx + 6 > w) continue;
            renderer.drawFilledRectangle(x + bx + dx, y, 6, 2, kColYellow);
        }
    }
}

void SuperPixelrootScene::drawFireBars(pr32::graphics::Renderer& renderer) {
    using namespace assets;
    const uint8_t frame = static_cast<uint8_t>((animCounter / 4) % 4);
    const Sprite4bpp* spr = &kItems[kItemFireball0 + frame];
    for (int i = 0; i < world.fireBarCount; ++i) {
        const rules::FireBar& bar = world.fireBars[i];
        const int balls = rules::World::fireBarBallCount(bar.length);
        for (int part = 0; part < balls; ++part) {
            float bx = 0.0f, by = 0.0f;
            world.fireBarBall(bar, part, bx, by);
            // The fireball art is an 8x8 blob at cell +4..+11; drawing the
            // cell at (centre - 8) puts the blob on the ball centre.
            renderer.drawSprite(*spr, rnd(bx - 8.0f), rnd(by - 8.0f), 0, false);
        }
    }
}

void SuperPixelrootScene::drawPodoboos(pr32::graphics::Renderer& renderer) {
    for (int i = 0; i < world.podobooCount; ++i) {
        const rules::Podoboo& p = world.podoboos[i];
        if (!p.active) continue;
        const int x = static_cast<int>(p.tx) * TILE_SIZE + 4;  // 8 px centred on the column
        const int y = rnd(p.y) - 4;
        renderer.drawFilledRectangle(x, y, 8, 8, kColOrange);
        renderer.drawFilledRectangle(x + 2, y + 2, 4, 4, kColYellow);
        renderer.drawFilledRectangle(x + 2, y + 2, 2, 2, kColWhite);
    }
}

void SuperPixelrootScene::drawFlames(pr32::graphics::Renderer& renderer) {
    const bool flip = ((animCounter / 4) % 2) != 0;
    for (const rules::Flame& f : world.flames) {
        if (!f.active) continue;
        const int x = rnd(f.x);
        const int y = rnd(f.y);
        // Three 8x8 blocks: hot head on the leading (left) edge, cooler tail.
        for (int i = 0; i < 3; ++i) {
            const bool hot = ((i + (flip ? 1 : 0)) % 2) == 0;
            const Color col = (i == 0) ? (hot ? kColWhite : kColYellow)
                            : (i == 1) ? (hot ? kColYellow : kColOrange)
                                       : (hot ? kColOrange : kColRed);
            renderer.drawFilledRectangle(x + i * 8, y, 8, 8, col);
        }
    }
}

void SuperPixelrootScene::drawCoral(pr32::graphics::Renderer& renderer) {
    // Flat coral reef blocks: dark green body, bright green top band and two
    // highlight spots (SMB1 water-level green rock).
    for (int i = 0; i < world.coralCount; ++i) {
        const rules::Coral& c = world.corals[i];
        for (int ty = 0; ty < c.h; ++ty) {
            for (int tx = 0; tx < c.w; ++tx) {
                const int x = (c.tx + tx) * TILE_SIZE;
                const int y = (c.ty + ty) * TILE_SIZE;
                renderer.drawFilledRectangle(x, y, TILE_SIZE, TILE_SIZE, kColGreenDark);
                renderer.drawFilledRectangle(x, y, TILE_SIZE, 4, kColGreen);
                renderer.drawFilledRectangle(x + 3, y + 9, 4, 3, kColGreen);
                renderer.drawFilledRectangle(x + 10, y + 6, 3, 3, kColGreen);
            }
        }
    }
}

void SuperPixelrootScene::drawCannons(pr32::graphics::Renderer& renderer) {
    // SMB1 Turtle Cannon stacks drawn flat: charcoal barrel / support, gray
    // rim highlights and a black muzzle slot. The top tile is the barrel;
    // the remaining tiles are the narrower base.
    const bool overworldTheme = isSkyTheme(world.roomTheme());
    for (int i = 0; i < world.cannonCount; ++i) {
        const rules::Cannon& c = world.cannons[i];
        const int x = static_cast<int>(c.tx) * TILE_SIZE;
        for (int r = 0; r < static_cast<int>(c.heightTiles); ++r) {
            const int y = (static_cast<int>(c.ty) + r) * TILE_SIZE;
            if (overworldTheme) {
                renderer.drawFilledRectangleW(x, y, TILE_SIZE, TILE_SIZE, kColSkyBlue);
            } else {
                renderer.drawFilledRectangle(x, y, TILE_SIZE, TILE_SIZE, kColBlack);
            }
            if (r == 0) {
                // Barrel: charcoal block with gray rims and a black muzzle
                // band through the middle (where the Bullet Bill emerges).
                renderer.drawFilledRectangle(x + 1, y + 2, 14, 12, kColCharcoal);
                renderer.drawFilledRectangle(x + 3, y + 2, 10, 2, kColGray);
                renderer.drawFilledRectangle(x + 1, y + 5, 14, 6, kColBlack);
                renderer.drawFilledRectangle(x + 1, y + 5, 2, 6, kColGray);
                renderer.drawFilledRectangle(x + 13, y + 5, 2, 6, kColGray);
                renderer.drawFilledRectangle(x + 3, y + 12, 10, 2, kColBlack);
            } else {
                // Base tile: narrower charcoal column with a gray band.
                renderer.drawFilledRectangle(x + 3, y, 10, TILE_SIZE, kColCharcoal);
                renderer.drawFilledRectangle(x + 3, y + 2, 10, 2, kColGray);
                renderer.drawFilledRectangle(x + 3, y + 12, 10, 2, kColBlack);
            }
        }
    }
}

void SuperPixelrootScene::drawCurrents(pr32::graphics::Renderer& renderer) {
    // SMB1 whirlpools have no tile art: mark the current extent with inward
    // arrows near the top and a dashed centre line.
    for (int i = 0; i < world.currentCount; ++i) {
        const rules::Current& c = world.currents[i];
        const int l = static_cast<int>(c.left());
        const int r = static_cast<int>(c.right());
        const int cx = static_cast<int>(c.center());
        for (int y = 48; y < CANVAS_HEIGHT - 24; y += 24) {
            renderer.drawFilledRectangle(cx - 1, y, 2, 10, kColWhite);
        }
        const int ay = 36;
        renderer.drawFilledRectangle(l + 6, ay, 12, 2, kColWhite);
        renderer.drawFilledRectangle(l + 16, ay - 3, 2, 8, kColWhite);
        renderer.drawFilledRectangle(r - 18, ay, 12, 2, kColWhite);
        renderer.drawFilledRectangle(r - 18, ay - 3, 2, 8, kColWhite);
    }
}

void SuperPixelrootScene::drawBridge(pr32::graphics::Renderer& renderer) {
    const rules::Bridge& br = world.bridge;
    if (!br.present) return;
    const int remain = static_cast<int>(br.width) - static_cast<int>(br.removed);
    for (int i = 0; i < remain; ++i) {
        const int x = static_cast<int>(br.x + i) * TILE_SIZE;
        const int y = static_cast<int>(br.y) * TILE_SIZE;
        // Flat bridge plank: orange top rail, brown deck, charcoal underside.
        renderer.drawFilledRectangle(x, y, TILE_SIZE, 4, kColOrange);
        renderer.drawFilledRectangle(x, y + 4, TILE_SIZE, 8, kColBrown);
        renderer.drawFilledRectangle(x + 7, y + 4, 2, 8, kColCharcoal);
        renderer.drawFilledRectangle(x, y + 12, TILE_SIZE, 4, kColCharcoal);
    }
}

void SuperPixelrootScene::drawAxe(pr32::graphics::Renderer& renderer) {
    const rules::Axe& a = world.axe;
    if (!a.present || a.collected) return;
    const int x = static_cast<int>(a.tx) * TILE_SIZE;
    const int y = static_cast<int>(a.ty) * TILE_SIZE;
    // Flat axe: brown handle with a gray head and a white edge.
    renderer.drawFilledRectangle(x + 2, y + 8, 8, 3, kColBrown);
    renderer.drawFilledRectangle(x + 9, y + 3, 5, 8, kColGray);
    renderer.drawFilledRectangle(x + 9, y + 3, 5, 3, kColWhite);
}

void SuperPixelrootScene::drawBoss(pr32::graphics::Renderer& renderer) {
    const rules::Boss& boss = world.boss;
    if (!boss.active) return;
    // 32x32 flat Bowser drawn at (hitbox.x - 2, hitbox.y): green head/shell,
    // dark green shell back, white horns and spikes, red hair, yellow belly,
    // white eye with a black pupil and an open orange//red mouth on breath.
    // Mirrors horizontally when facing right and vertically once defeated.
    const int left = rnd(boss.x) - 2;
    const int top = rnd(boss.y);
    const bool flipX = boss.dir > 0;
    const bool flipY = boss.defeated;
    auto part = [&](int px, int py, int w, int h, Color c) {
        const int rx = flipX ? 32 - (px + w) : px;
        const int ry = flipY ? 32 - (py + h) : py;
        renderer.drawFilledRectangle(left + rx, top + ry, w, h, c);
    };
    part(14, 10, 16, 18, kColGreenDark);  // shell back
    part(18, 6, 4, 4, kColWhite);         // shell spikes
    part(24, 9, 4, 4, kColWhite);
    part(26, 16, 4, 4, kColWhite);
    part(24, 23, 4, 4, kColWhite);
    part(2, 8, 16, 14, kColGreen);        // head
    part(0, 12, 6, 8, kColGreen);         // snout
    part(6, 4, 8, 5, kColRed);            // hair
    part(3, 1, 4, 7, kColWhite);          // horns
    part(13, 1, 4, 7, kColWhite);
    part(4, 10, 5, 5, kColWhite);         // eye
    part(4, 11, 2, 3, kColBlack);
    if (boss.mouthOpen) {
        part(0, 17, 8, 4, kColRed);       // open mouth
        part(0, 17, 8, 1, kColWhite);     // teeth
    } else {
        part(0, 19, 8, 1, kColCharcoal);  // closed mouth line
    }
    part(8, 18, 10, 12, kColYellow);      // belly
    part(8, 18, 10, 2, kColOrange);
    part(2, 22, 6, 8, kColGreen);         // arm
    part(14, 26, 8, 6, kColGreen);        // leg
    part(6, 27, 6, 5, kColGreenDark);     // feet
    part(24, 27, 6, 5, kColGreenDark);
    part(2, 28, 2, 2, kColWhite);         // claws
    part(18, 29, 2, 2, kColWhite);
    part(8, 29, 2, 2, kColWhite);
    part(26, 29, 2, 2, kColWhite);
}

void SuperPixelrootScene::drawHammers(pr32::graphics::Renderer& renderer) {
    for (const rules::Hammer& h : world.hammers) {
        if (!h.active) continue;
        const int x = rnd(h.x) - 4;
        const int y = rnd(h.y) - 4;
        // Flat hammer: gray head with a white edge, brown handle.
        renderer.drawFilledRectangle(x, y, 6, 4, kColGray);
        renderer.drawFilledRectangle(x, y, 6, 2, kColWhite);
        renderer.drawFilledRectangle(x + 3, y + 4, 2, 4, kColBrown);
    }
}

}  // namespace superpixelroot
