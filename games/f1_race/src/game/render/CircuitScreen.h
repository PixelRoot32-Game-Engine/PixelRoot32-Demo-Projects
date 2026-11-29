/**
 * @file CircuitScreen.h
 * @brief The full screen that introduces a circuit: a checkered frame, the loop,
 *        and its name.
 *
 * The retail game shows this between circuits: a black screen framed by black and
 * white checks, the circuit's own outline inside it, and "CIRCUIT No.N" in green
 * under the loop. The beta in the evidence pack only has the small caption over
 * the road, so this screen is reconstructed from the retail capture the user
 * supplied -- but not invented: the loop is the same `minimap::Shape` the band
 * draws every frame, folded from the circuit's curvature table, and the colours
 * and the layout are the capture's.
 *
 * Every dimension is a share of the canvas, because the demo runs on a 240-px
 * panel and a 320-px window and the frame has to read the same on both. The cell
 * is the console's tile: eight pixels, and the frame is rounded to whole cells so
 * the checks never end on a sliver.
 *
 * `Target` is the band's own surface:
 *   - `void rect(int x, int y, int w, int h, hud::Ink ink)`
 *   - `void line(int x0, int y0, int x1, int y1, hud::Ink ink)`
 *   - `void text(const char* text, int x, int y, int scale, hud::Ink ink)`
 */
#pragma once

#include <cstdio>
#include <cstring>

#include "game/render/HudLayout.h"
#include "game/render/HudPainter.h"
#include "game/rules/Minimap.h"

namespace f1::screen {

/// The console's tile: the check is one cell, and the frame is whole cells.
inline constexpr int kCell = 8;

/// Thickness of the checkered border, in cells. The capture's band is three
/// tiles deep at the sides, which is what makes the frame read as a flag.
inline constexpr int kBorderCells = 3;

/// Frame placement, as shares of the canvas: a rectangle centred on both axes,
/// which is what the capture shows. `kFrameTopPercent` is 25 so the 50 % height
/// leaves the frame exactly in the middle of a 240-px canvas.
inline constexpr int kFrameWidthPercent = 62;
inline constexpr int kFrameHeightPercent = 50;
inline constexpr int kFrameTopPercent = 25;

/// The loop's box inside the frame, as shares of the inner field.
inline constexpr int kMapWidthPercent = 52;
inline constexpr int kMapHeightPercent = 50;
inline constexpr int kMapTopPercent = 8;

/// @brief Paints the circuit's introduction on a `width` x `height` canvas.
///
/// `number` is the 1-based circuit number, as the game shows it.
template <typename Target>
void paint(Target& target, int width, int height, const minimap::Shape& map, int number) {
    target.rect(0, 0, width, height, hud::Ink::Black);

    int frameW = width * kFrameWidthPercent / 100;
    int frameH = height * kFrameHeightPercent / 100;
    frameW -= frameW % kCell;
    frameH -= frameH % kCell;
    const int frameX = (width - frameW) / 2;
    const int frameY = height * kFrameTopPercent / 100;
    const int border = kBorderCells * kCell;

    // The checks: only the white cells are painted, because the screen behind
    // them is already black. Half the rectangles for the same picture.
    for (int y = 0; y < frameH; y += kCell) {
        for (int x = 0; x < frameW; x += kCell) {
            const bool inside =
                x >= border && x < frameW - border && y >= border && y < frameH - border;
            if (inside || (((x / kCell) + (y / kCell)) & 1) == 0) {
                continue;
            }
            target.rect(frameX + x, frameY + y, kCell, kCell, hud::Ink::White);
        }
    }

    // The loop: the band's own outline, scaled into the upper part of the field
    // so the name fits under it. One scale per axis, which is how the band maps
    // the same shape into its nine-by-four box.
    const int innerX = frameX + border;
    const int innerY = frameY + border;
    const int innerW = frameW - 2 * border;
    const int innerH = frameH - 2 * border;
    const int boxW = innerW * kMapWidthPercent / 100;
    const int boxH = innerH * kMapHeightPercent / 100;
    const int boxX = innerX + (innerW - boxW) / 2;
    const int boxY = innerY + innerH * kMapTopPercent / 100;

    int halfX = 1;
    int halfY = 1;
    for (int i = 0; i < minimap::kPoints; ++i) {
        const int ax = map.x[i] < 0 ? -map.x[i] : map.x[i];
        const int ay = map.y[i] < 0 ? -map.y[i] : map.y[i];
        halfX = ax > halfX ? ax : halfX;
        halfY = ay > halfY ? ay : halfY;
    }
    const int middleX = boxX + boxW / 2;
    const int middleY = boxY + boxH / 2;
    int previousX = 0;
    int previousY = 0;
    for (int i = 0; i <= minimap::kPoints; ++i) {
        const int point = i % minimap::kPoints;
        const int x = middleX + map.x[point] * (boxW / 2) / halfX;
        const int y = middleY + map.y[point] * (boxH / 2) / halfY;
        if (i > 0) {
            target.line(previousX, previousY, x, y, hud::Ink::Orange);
        }
        previousX = x;
        previousY = y;
    }

    // The start/finish mark, at the loop's own start point and in the band's
    // cyan: the screen and the band have to agree about where the lap begins.
    const minimap::StartMarker start = minimap::startMarker(map);
    target.rect(middleX + start.x * (boxW / 2) / halfX - 1,
                middleY + start.y * (boxH / 2) / halfY - 1, 3, 3, hud::Ink::Cyan);

    // The name, centred under the loop and inside the frame, in the capture's
    // green. The console's own line, "CIRCUIT No.N", in one row.
    char label[16];
    std::snprintf(label, sizeof(label), "CIRCUIT No.%d", number);
    const int cells = static_cast<int>(std::strlen(label));
    const int textX = (width - hud::cellWidth(cells)) / 2;
    const int textY = innerY + innerH - hud::kGlyphHeight - 4;
    target.text(label, textX, textY, 1, hud::Ink::Green);
}

} // namespace f1::screen
