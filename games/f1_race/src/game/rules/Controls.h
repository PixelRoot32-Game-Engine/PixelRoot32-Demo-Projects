/**
 * @file Controls.h
 * @brief The one place a pad becomes levels.
 *
 * The bug that motivated this file: six lines in the scene asked the engine for
 * the pad with `isButtonPressed`, which answers "did this button go down this
 * frame". Held, A gave one frame of thrust and the car sat at 0 km/h; the rules
 * were fine, so the suite was green and the demo was dead.
 *
 * So the read is a single function now. The button indices live here (the
 * engine's pad order, one table instead of six literals in the scene), and
 * `readPad` takes the held-state query as a parameter: the host suite supplies
 * a fake and checks the mapping, and the demo has exactly one line that decides
 * how a button is read. `test_drive` also guards the scene's source, so that a
 * control read as an edge fails the suite instead of the player.
 */
#pragma once

#include <cstdint>

#include "game/rules/Drive.h"

namespace f1::controls {

// Button indices, in the engine's pad order: 0 up, 1 down, 2 left, 3 right,
// 4 A, 5 B, 6 Start, 7 Select.
inline constexpr std::uint8_t kUp = 0;
inline constexpr std::uint8_t kDown = 1;
inline constexpr std::uint8_t kLeft = 2;
inline constexpr std::uint8_t kRight = 3;
inline constexpr std::uint8_t kA = 4;
inline constexpr std::uint8_t kB = 5;
inline constexpr std::uint8_t kStart = 6;
inline constexpr std::uint8_t kSelect = 7;

/**
 * @brief Reads the six driving controls through a held-state query.
 *
 * @param readHeld Callable: `bool readHeld(std::uint8_t button)` answering "is
 *        this button down right now". It must be a level query -- the demo
 *        passes `InputManager::isButtonDown`, and the scene's source is guarded
 *        against passing anything else.
 *
 * Start and Select are deliberately absent: they toggle things on the scene,
 * and a toggle is an edge, not a level.
 */
template <class ReadHeld>
PadState readPad(ReadHeld&& readHeld) {
    PadState pad;
    pad.up = readHeld(kUp);
    pad.down = readHeld(kDown);
    pad.left = readHeld(kLeft);
    pad.right = readHeld(kRight);
    pad.a = readHeld(kA);
    pad.b = readHeld(kB);
    return pad;
}

} // namespace f1::controls
