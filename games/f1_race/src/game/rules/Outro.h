/**
 * @file Outro.h
 * @brief The car's departure between two circuits: it drives away, and is gone.
 *
 * The second lap used to end the same way the clock does: a banner over a car
 * that stopped where it crossed the line. The original does something else: the
 * car leaves the road while the camera stays on the line, and once it has driven
 * over the horizon the next circuit introduces itself on its own screen.
 *
 * This is only the departure. It is a clock plus a distance, in the same Q8
 * segments the traffic uses, and leaves the placement to `road::placeAhead`; the
 * presentation that follows belongs to `Intro`, because it is the same screen the
 * first circuit opens with.
 *
 * Keeping the two beats in separate rules is what lets the host suite prove that
 * the presentation never shares a frame with a car that is still on the road.
 */
#pragma once

#include <cstdint>

namespace f1 {

/// @struct Outro
/// @brief Drives the finished car away from the line.
struct Outro {
    /// What the sequence is doing.
    enum class Phase : std::uint8_t {
        Idle,      ///< No sequence: the race owns the car.
        DriveAway, ///< The car is receding; the next circuit is still hidden.
    };

    /// @brief How long the car takes to leave the road.
    ///
    /// Long enough to read as a drive rather than a pop, short enough that a
    /// player who has just won a circuit does not wait through a cutscene.
    static constexpr std::int32_t kDriveAwayMs = 1100;

    /// @brief Where the drive starts: the nearest road row, under the player's car.
    static constexpr std::int32_t kStartSegments = 2;

    /// @brief Where the drive ends: the distance at which the car's sprite top
    ///        crosses the horizon, so the presentation never shares a frame with it.
    static constexpr std::int32_t kEndSegments = 35;

    /// Begins the sequence on the drive-away phase.
    void start() {
        phase = Phase::DriveAway;
        ms = 0;
    }

    /**
     * @brief One frame of the sequence.
     *
     * The clock is clamped at the end of the drive, because a scene may take a
     * slow frame here and an overflowing millisecond counter is the one bug that
     * would silently skip the departure.
     *
     * @param dtMs Frame time in milliseconds. Zero or negative does nothing: a
     *        pause must be a pause.
     */
    void step(std::int32_t dtMs) {
        if (phase == Phase::Idle || dtMs <= 0) {
            return;
        }
        ms = kDriveAwayMs - ms < dtMs ? kDriveAwayMs : ms + dtMs;
    }

    /// @brief True while the sequence owns the car.
    [[nodiscard]] bool active() const { return phase != Phase::Idle; }

    /// @brief True once the car has driven past the last row the road can show.
    [[nodiscard]] bool done() const { return phase == Phase::DriveAway && ms >= kDriveAwayMs; }

    /**
     * @brief How far ahead of the camera the car is, in Q8 segments.
     *
     * Eased, not linear: the projection shrinks a car as `1 / distance`, so a
     * constant speed turns the whole size change into a burst in the first
     * hundred milliseconds and leaves a dot crawling to the horizon. Squaring the
     * clock starts the car slowly and spends the distance where the pixels are,
     * which is what reads as a car driving away. Monotone by construction, which
     * is what the host suite pins: a receding car that ever came back would be a
     * stutter.
     *
     * @return Distance ahead of the camera, Q8 segments.
     */
    [[nodiscard]] std::uint32_t carAheadQ8() const {
        const std::int32_t clock = ms >= kDriveAwayMs ? kDriveAwayMs : ms;
        const std::int32_t percent = clock * 100 / kDriveAwayMs;
        const std::int32_t span = kEndSegments - kStartSegments;
        const std::int32_t ahead = kStartSegments + span * percent * percent / 10000;
        return static_cast<std::uint32_t>(ahead) << 8;
    }

    /// @brief START during the departure: the car is gone at once.
    void skip() {
        if (phase == Phase::DriveAway) {
            ms = kDriveAwayMs;
        }
    }

    /// @brief Back to `Idle`, for the race that follows.
    void clear() {
        phase = Phase::Idle;
        ms = 0;
    }

    Phase phase = Phase::Idle;
    std::int32_t ms = 0;   ///< Clock of the phase, clamped to its length.
};

} // namespace f1
