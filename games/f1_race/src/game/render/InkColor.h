/**
 * @file InkColor.h
 * @brief The one place `hud::Ink` becomes an engine `Color`.
 *
 * Two adapters draw with these inks now -- the band and the title -- and each
 * used to carry its own switch. One switch means a surface cannot disagree with
 * another about what "grey" is, which is the same reason the band's painter takes
 * the ink by name in the first place. The gauge's cyan, the redline's orange and
 * the speed's red all arrive here too, so the preview and the panel cannot pick
 * two different shades of the same named ink.
 */
#pragma once

#include <graphics/Color.h>

#include "game/render/HudPainter.h"

namespace f1::render {

/// @brief The engine colour an ink means, through the PR32 palette.
inline pixelroot32::graphics::Color colorOf(hud::Ink ink) {
    using pixelroot32::graphics::Color;
    switch (ink) {
        case hud::Ink::White:
            return Color::White;
        case hud::Ink::Gray:
            return Color::Gray;
        case hud::Ink::Cyan:
            return Color::Cyan;
        case hud::Ink::Red:
            return Color::Red;
        case hud::Ink::Orange:
            return Color::Orange;
        case hud::Ink::Accent:
            return Color::Yellow;
        case hud::Ink::Green:
            return Color::Green;
        case hud::Ink::Black:
        default:
            return Color::Black;
    }
}

} // namespace f1::render
