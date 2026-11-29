/**
 * @file Levels.h
 * @brief The three skill levels, and the fact that they overlap.
 *
 * The manual's structure is not "fifteen circuits": it is ten, with three doors
 * into them. Level 1 runs circuits 1-5, level 2 runs 3-7 and level 3 runs 6-10,
 * so the last three circuits are only ever seen by a player who got that far and
 * the first three are the tutorial for everyone.
 *
 * That is five lines of table and no code at all, which is exactly why it is
 * here: the title offers three ranges, the race starts at a level's first
 * circuit, and both read the same numbers. The host suite checks the ranges
 * against the generated circuit count, so a circuit added without a level is a
 * red test rather than a screen nobody can reach.
 *
 * Circuit indices are 0-based like everything in the code; the demo prints them
 * 1-based, as the original did. The difference lives in exactly one place per
 * direction -- `first`/`last` here and `+ 1` at the point of printing.
 */
#pragma once

#include <cstdint>

namespace f1::levels {

/// A skill level: where it starts in the circuit table, and how many it runs.
struct Level {
    std::uint8_t first;   ///< 0-based index of the level's first circuit.
    std::uint8_t count;   ///< Circuits in the level. Five, as the manual says.
};

inline constexpr int kLevelCount = 3;

/**
 * @brief 1-5, 3-7, 6-10, stored 0-based.
 *
 * Five circuits each, two apart: consecutive levels share three circuits, which
 * is what makes the middle of the game feel familiar and the end of it new.
 */
inline constexpr Level kLevels[kLevelCount] = {
    {0, 5},   ///< Circuits 1-5.
    {2, 5},   ///< Circuits 3-7.
    {5, 5},   ///< Circuits 6-10.
};

/// @brief 0-based index of the level's last circuit.
constexpr std::uint8_t last(const Level& level) {
    return static_cast<std::uint8_t>(level.first + level.count - 1);
}

/// @brief 0-based circuit index of a slot inside the level.
constexpr std::uint8_t circuitIndex(const Level& level, std::uint8_t slot) {
    return static_cast<std::uint8_t>(level.first + slot);
}

/// @brief True when the level runs this circuit.
constexpr bool contains(const Level& level, std::uint8_t circuit) {
    return circuit >= level.first && circuit <= last(level);
}

/// @brief Slot of a circuit inside the level, or -1 when it is not in it.
constexpr int slotOf(const Level& level, std::uint8_t circuit) {
    return contains(level, circuit) ? static_cast<int>(circuit) - level.first : -1;
}

} // namespace f1::levels
