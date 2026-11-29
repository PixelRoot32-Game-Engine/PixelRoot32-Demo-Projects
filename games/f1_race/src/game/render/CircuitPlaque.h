/**
 * @file CircuitPlaque.h
 * @brief The "CIRCUIT No.N" field that names the circuit after a finish.
 *
 * The geometry is measured off the ROM's own screen, not chosen: a 64x32 black
 * field, centred, its top at 27 % of the frame, with no border. It is a hole cut
 * in the sky rather than a box drawn on top of it, which is why nothing here
 * paints an outline.
 *
 * The two lines sit eight pixels apart, which is the engine's 5x7 face plus its
 * one-pixel leading. Nothing measures text through the renderer: the face
 * advances six pixels per character at scale 1, so a line is centred from its
 * length alone and the preview tool can draw the same field without a panel.
 */
#pragma once

#include <cstdio>
#include <cstring>

#include "game/render/HudLayout.h"
#include "game/render/HudPainter.h"

namespace f1::plaque {

/// The field's own size, as the ROM draws it: nine tiles by four.
inline constexpr int kWidth = 64;
inline constexpr int kHeight = 32;

/// Top of the field as a share of the frame's height.
inline constexpr int kTopPercent = 27;

/// First text row, below the field's top, and the step to the second one.
inline constexpr int kFirstLineY = 8;
inline constexpr int kLineStep = 8;

/// Black left either side of the longest line when a wide number grows the
/// field. The ROM's 64 px hold every number this demo can print (ten characters
/// at six pixels each, less the padding); the guard is what keeps a longer label
/// from ever touching the field's edge.
inline constexpr int kPadding = 4;

/// The engine's 5x7 face, one pixel of leading: six pixels per character.
inline constexpr int kFaceAdvance = 6;

/// @brief Width of a line of `cells` characters at scale 1.
[[nodiscard]] constexpr int lineWidth(int cells) { return cells * kFaceAdvance; }

/**
 * @brief Paints the field announcing circuit `number` (1-based) on a frame.
 *
 * `Target` is the band's own surface:
 *   - `void rect(int x, int y, int w, int h, hud::Ink ink)`
 *   - `void text(const char* text, int x, int y, int scale, hud::Ink ink)`
 *
 * `number <= 0` paints nothing: the last circuit of a level has no successor to
 * name, and an empty plaque would be two seconds of nothing.
 */
template <typename Target>
void paint(Target& target, int width, int height, int number) {
    if (number <= 0) {
        return;
    }

    constexpr const char* kTitle = "CIRCUIT";
    char label[8];
    std::snprintf(label, sizeof(label), "No.%d", number);

    const int titleCells = static_cast<int>(sizeof("CIRCUIT") - 1);
    const int labelCells = static_cast<int>(std::strlen(label));
    const int longest = titleCells > labelCells ? titleCells : labelCells;

    const int wanted = lineWidth(longest) + kPadding;
    const int boxWidth = wanted > kWidth ? wanted : kWidth;
    const int top = height * kTopPercent / 100;
    const int x = (width - boxWidth) / 2;

    target.rect(x, top, boxWidth, kHeight, hud::Ink::Black);
    target.text(kTitle, x + (boxWidth - lineWidth(titleCells)) / 2, top + kFirstLineY, 1,
                hud::Ink::White);
    target.text(label, x + (boxWidth - lineWidth(labelCells)) / 2, top + kFirstLineY + kLineStep,
                1, hud::Ink::Accent);
}

} // namespace f1::plaque
