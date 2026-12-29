#include "scenes/SuperPixelrootScene.h"

#include <cmath>
#include <cstdio>
#if defined(PLATFORM_NATIVE)
#include <chrono>
#endif

#include <graphics/Font.h>

#include "GameConstants.h"
#include "assets/Font8x8.h"
#include "scenes/SuperPixelrootLevelVisuals.h"
#include "scenes/SuperPixelrootPalette.h"

namespace pr32 = pixelroot32;

namespace superpixelroot {

namespace {

using pr32::graphics::Font;

using namespace palette;

#ifdef SUPER_PIXELROOT_PROFILE
inline uint32_t profileMicros() {
#if defined(PLATFORM_NATIVE)
    return static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch())
            .count());
#else
    return static_cast<uint32_t>(micros());
#endif
}
#endif

}  // namespace

// ---------------------------------------------------------------------------
// Draw orchestration, screen phases and HUD
// ---------------------------------------------------------------------------
void SuperPixelrootScene::draw(pr32::graphics::Renderer& renderer) {
#ifdef SUPER_PIXELROOT_PROFILE
    const uint32_t profDraw0 = profileMicros();
    uint32_t profMark = profDraw0;
#endif
    if (world.phase == rules::Phase::CastleMessage) {
        renderer.setDisplayOffset(0, 0);
        renderer.drawFilledRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, kColBlack);
        drawCastleMessage(renderer);
        return;
    }

    if (world.phase == rules::Phase::Title ||
        world.phase == rules::Phase::WorldCard) {
        renderer.setDisplayOffset(0, 0);
        renderer.drawFilledRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, kColBlack);
        const Font* font = &generated::kFont;
        if (world.phase == rules::Phase::Title) {
            if (world.hardModeUnlocked()) {
                // SMB1 new quest: the world selection is shown with the B
                // prompt once the world-8 ending has unlocked it.
                renderer.drawTextCentered("SUPER PIXELROOT", 68, kColWhite, 1, font);
                renderer.drawTextCentered("1 PLAYER GAME", 92, kColWhite, 1, font);
                char wbuf[16];
                std::snprintf(wbuf, sizeof(wbuf), "WORLD %u",
                              static_cast<unsigned>(world.worldSelect()));
                renderer.drawTextCentered(wbuf, 118, kColWhite, 1, font);
                renderer.drawTextCentered("PUSH BUTTON B", 140, kColGray, 1, font);
                renderer.drawTextCentered("TO SELECT A WORLD", 152, kColGray, 1, font);
                if (world.continueAvailable()) {
                    renderer.drawTextCentered("A + START TO CONTINUE", 172, kColYellow, 1, font);
                }
                renderer.drawTextCentered("PRESS START", 196, kColGray, 1, font);
            } else {
                renderer.drawTextCentered("SUPER PIXELROOT", 76, kColWhite, 1, font);
                renderer.drawTextCentered("1 PLAYER GAME", 124, kColWhite, 1, font);
                if (world.continueAvailable()) {
                    renderer.drawTextCentered("A + START TO CONTINUE", 148, kColYellow, 1, font);
                }
                renderer.drawTextCentered("PRESS START", 180, kColGray, 1, font);
            }
        } else {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "WORLD %s",
                          rules::levelDef(world.cardLevel()).label);
            renderer.drawTextCentered(buf, 100, kColWhite, 1, font);
            std::snprintf(buf, sizeof(buf), "MARIO  x%u",
                          static_cast<unsigned>(world.lives));
            renderer.drawTextCentered(buf, 128, kColWhite, 1, font);
        }
        return;
    }

    // 240x240 canvas note: castle rooms use the black backdrop like the
    // underground; only overworld/athletic rooms fill the sky behind the map.
    const int camX = rnd(world.cameraX);
    const bool overworldTheme = isSkyTheme(world.roomTheme()) || world.underwater();

    renderer.setDisplayOffset(0, 0);
    if (overworldTheme) {
        renderer.drawFilledRectangleW(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, kColSkyBlue);
    } else {
        renderer.drawFilledRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, kColBlack);
    }
    renderer.setDisplayOffset(-camX, 0);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.skyUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif

    {
        const LevelVisuals& vis = visualsFor(world.level);
        const uint8_t roomIdx = world.room;
        if (roomIdx < vis.roomLayer->roomCount) {
            const auto& room = vis.roomLayer->rooms[roomIdx];
            // The rules layer keeps room-local coordinates; the exported map
            // holds every room at its sheet position, so shift by the origin.
            renderer.drawTileMap(*vis.tilemap,
                                 -static_cast<int>(room.originCol) * TILE_SIZE,
                                 -static_cast<int>(room.originRow) * TILE_SIZE,
                                 pr32::graphics::LayerType::Static);
        }
    }
    drawProceduralRoom(renderer);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.tilemapUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif
    drawCurrents(renderer);
    drawLava(renderer);
    drawCoral(renderer);
    drawCannons(renderer);
    drawLevelTexts(renderer);
    drawPlatforms(renderer);
    drawBlocksOverlay(renderer);
    drawVines(renderer);
    drawTrampolines(renderer);
    drawFireBars(renderer);
    drawPodoboos(renderer);
    drawFlames(renderer);
    drawBridge(renderer);
    drawAxe(renderer);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.blocksUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif
    drawEnemies(renderer);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.enemiesUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif
    drawItems(renderer);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.itemsUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif
    drawFireworks(renderer);
    drawPopups(renderer);
#ifdef SUPER_PIXELROOT_PROFILE
    profile.popupsUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif
    drawBoss(renderer);
    drawHammers(renderer);
    drawPlayer(renderer);
    {
        // Foreground pipe layer: redraw the interactive pipes (warp mouths /
        // Piranha pipes) after every actor so the hero entering a pipe and a
        // Piranha Plant rising from one are clipped behind the pipe art.
        const LevelVisuals& vis = visualsFor(world.level);
        const uint8_t roomIdx = world.room;
        if (vis.foreground != nullptr && roomIdx < vis.roomLayer->roomCount) {
            const auto& room = vis.roomLayer->rooms[roomIdx];
            renderer.drawTileMap(*vis.foreground,
                                 -static_cast<int>(room.originCol) * TILE_SIZE,
                                 -static_cast<int>(room.originRow) * TILE_SIZE,
                                 pr32::graphics::LayerType::Static);
        }
    }
#ifdef SUPER_PIXELROOT_PROFILE
    profile.playerUs += profileMicros() - profMark;
    profMark = profileMicros();
#endif

    renderer.setDisplayOffset(0, 0);
    drawHud(renderer);
    drawOverlayMessages(renderer);
    if (viewerMode_) {
        char vbuf[40];
        std::snprintf(vbuf, sizeof(vbuf), "VIEW %s R%u/%u COL %d/%d",
                      world.def().label,
                      static_cast<unsigned>(world.room) + 1u,
                      static_cast<unsigned>(world.def().roomCount),
                      rnd(world.cameraX) / TILE_SIZE, world.mapWidth());
        renderer.drawTextCentered(vbuf, 216, kColYellow, 1,
                                  &generated::kFont);
    }
#ifdef SUPER_PIXELROOT_PROFILE
    profile.hudUs += profileMicros() - profMark;
    profile.drawUs += profileMicros() - profDraw0;
#endif
}

void SuperPixelrootScene::drawCastleMessage(pr32::graphics::Renderer& renderer) {
    const bool ending = world.castleEnding();
    const Font* font = &generated::kFont;
    // Flat figure at the top: the Mushroom Retainer for worlds 1-7, the
    // Princess for the world-8 ending.
    const int fx = 112;
    const int fy = 38;
    if (!ending) {
        // Mushroom Retainer: white spotted cap, skin face, white/red body.
        renderer.drawFilledRectangle(fx + 4, fy, 8, 2, kColWhite);
        renderer.drawFilledRectangle(fx, fy + 2, TILE_SIZE, 8, kColWhite);
        renderer.drawFilledRectangle(fx + 3, fy + 3, 3, 3, kColRed);
        renderer.drawFilledRectangle(fx + 10, fy + 4, 3, 3, kColRed);
        renderer.drawFilledRectangle(fx + 3, fy + 10, 10, 6, kColSkin);
        renderer.drawFilledRectangle(fx + 5, fy + 12, 2, 2, kColBlack);
        renderer.drawFilledRectangle(fx + 9, fy + 12, 2, 2, kColBlack);
        renderer.drawFilledRectangle(fx + 3, fy + TILE_SIZE, 10, 8, kColWhite);
        renderer.drawFilledRectangle(fx + 5, fy + 18, 6, 2, kColRed);
        renderer.drawFilledRectangle(fx + 3, fy + 24, 4, 2, kColRed);
        renderer.drawFilledRectangle(fx + 9, fy + 24, 4, 2, kColRed);
    } else {
        // Princess: yellow crown and hair, skin face, white dress with a red
        // brooch.
        renderer.drawFilledRectangle(fx + 4, fy, 8, 2, kColYellow);
        renderer.drawFilledRectangle(fx + 2, fy + 2, 12, 3, kColYellow);
        renderer.drawFilledRectangle(fx + 3, fy + 5, 10, 5, kColSkin);
        renderer.drawFilledRectangle(fx + 5, fy + 7, 2, 2, kColBlack);
        renderer.drawFilledRectangle(fx + 9, fy + 7, 2, 2, kColBlack);
        renderer.drawFilledRectangle(fx + 2, fy + 10, 12, 10, kColWhite);
        renderer.drawFilledRectangle(fx, fy + 20, 16, 6, kColWhite);
        renderer.drawFilledRectangle(fx + 4, fy + 12, 8, 2, kColRed);
    }
    const uint8_t count = rules::World::castleMessageCount(ending);
    const uint8_t shown = static_cast<uint8_t>(world.castleMessageStage() + 1);
    const int y0 = ending ? 104 : 118;
    for (uint8_t i = 0; i < shown && i < count; ++i) {
        const bool prompt = ending && i >= 3;  // "PUSH BUTTON B" lines
        renderer.drawTextCentered(rules::World::castleMessageLine(ending, i),
                                  y0 + static_cast<int>(i) * TILE_SIZE,
                                  prompt ? kColGray : kColWhite, 1, font);
    }
}

void SuperPixelrootScene::drawHud(pr32::graphics::Renderer& renderer) {
    char buf[24];
    const Font* font = &generated::kFont;

    renderer.drawText("MARIO", 24, 12, kColWhite, 1, font);
    std::snprintf(buf, sizeof(buf), "%06u", static_cast<unsigned>(world.score));
    renderer.drawText(buf, 24, 22, kColWhite, 1, font);

    renderer.drawFilledRectangle(96, 24, 6, 6, kColYellow);
    std::snprintf(buf, sizeof(buf), "x%02u", static_cast<unsigned>(world.coinsCollected));
    renderer.drawText(buf, 104, 22, kColWhite, 1, font);

    renderer.drawText("WORLD", 144, 12, kColWhite, 1, font);
    renderer.drawText(world.def().label, 152, 22, kColWhite, 1, font);

    renderer.drawText("TIME", 200, 12, kColWhite, 1, font);
    std::snprintf(buf, sizeof(buf), "%03u", static_cast<unsigned>(world.timeLeft));
    renderer.drawText(buf, 208, 22, kColWhite, 1, font);

    // Lives are shown at the bottom-left while playing.
    std::snprintf(buf, sizeof(buf), "LIVES x%u", static_cast<unsigned>(world.lives));
    renderer.drawText(buf, 8, 228, kColGray, 1, font);

    // Debug invincibility indicator (bottom-right, toggled by Select).
    if (world.debugInvincible()) {
        renderer.drawText("DEBUG", 192, 228, kColYellow, 1, font);
    }
}

void SuperPixelrootScene::drawOverlayMessages(pr32::graphics::Renderer& renderer) {
    const Font* font = &generated::kFont;
    if (world.phase == rules::Phase::LevelComplete) {
        renderer.drawTextCentered("COURSE CLEAR!", 100, kColYellow, 1, font);
        renderer.drawTextCentered("PRESS START", 116, kColWhite, 1, font);
    } else if (world.phase == rules::Phase::GameOver) {
        renderer.drawTextCentered("GAME OVER", 100, kColRed, 1, font);
        renderer.drawTextCentered("PRESS START", 116, kColWhite, 1, font);
    }
}

}  // namespace superpixelroot
