/**
 * @file Session.h
 * @brief The one thing that survives a race and dies with the process.
 *
 * The original's title screen shows a TOP score, and this demo does not persist
 * anything (§9.4 of the plan): no NVS, no file, no card. So the TOP is a session
 * value -- it lives while the console is on, and starting the app again is a new
 * machine. That is honest, and it is enough for the one number a player compares
 * against.
 *
 * No engine dependency: the host suite checks the rule ("only a bigger score
 * replaces it") without a screen.
 */
#pragma once

#include <cstdint>

namespace f1::session {

/// The best score this process has seen. Zero until a race ends.
inline std::uint32_t topScore = 0;

/// @brief Offers a score; keeps the higher one.
/// @return true when this score became the new top.
inline bool recordScore(std::uint32_t score) {
    if (score <= topScore) {
        return false;
    }
    topScore = score;
    return true;
}

/// @brief Forgets the top score. Only a test needs this.
inline void forgetTopScore() { topScore = 0; }

} // namespace f1::session
