#pragma once

#include <gameplay/RoomLayout.h>
#include <graphics/Renderer.h>
#include <physics/TileAttributes.h>

#include "rules/Levels.h"

namespace superpixelroot {

/**
 * @struct LevelVisuals
 * @brief Per-level rendering assets exported by the Tilemap Editor.
 *
 * The room order of every exported Room layer matches the rules layer's room
 * order (Levels.cpp).
 */
struct LevelVisuals {
    pixelroot32::graphics::TileMap4bpp* tilemap;  ///< Background tilemap.
    /// Pipe-only layer drawn after the actors so the hero and Piranha Plants
    /// are clipped behind the interactive pipes (nullptr = none).
    pixelroot32::graphics::TileMap4bpp* foreground;
    const pixelroot32::gameplay::RoomLayer* roomLayer;             ///< Exported rooms.
    const pixelroot32::physics::TileBehaviorLayer* behaviorLayer;  ///< Solid cells.
    void (*initTilemap)();  ///< Installs the background palette.
    int cells;              ///< Width * height of the exported scene.
};

/**
 * @brief Returns the visual assets for a level.
 * @param level Level id; out-of-range ids fall back to the first entry.
 * @return Reference to the static per-level entry.
 */
const LevelVisuals& visualsFor(rules::LevelId level);

}  // namespace superpixelroot
