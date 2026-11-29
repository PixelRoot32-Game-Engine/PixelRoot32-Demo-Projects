/**
 * @file Outro.h
 * @brief The two beats between two circuits: the car leaves, then a plaque.
 *
 * The second lap used to end the same way the clock does: a banner over a car
 * that stopped where it crossed the line. That is not what the original does.
 * Between two circuits the player watches their car drive away from the line
 * until the road has swallowed it, and only then is the next circuit named.
 *
 * The order is the whole rule and it is why both beats are one struct: the
 * plaque may not appear while the car is still on the frame, so the drive's
 * clock is what gates it. Keeping them together here -- engine-free, like the
 * rest of `rules/` -- is what lets the host suite prove that ordering without a
 * panel, a renderer or a lap.
 *
 * This is a clock, not a camera: it says how far ahead of the line the car has
 * driven (in the same Q8 segments the traffic uses) and leaves the placement to
 * `road::placeAhead`. Nothing here touches the engine.
 */
#pragma once

#include <cstdint>

namespace f1 {

/**
 * @struct Outro
 * @brief Drives the finished car away from the line, then names the next circuit.
 *
 * Two phases with one clock each, and no way back to `Idle` except `clear()`:
 * the sequence ends when the scene has consumed it, so a scene that misses the
 * last frame cannot leave a race half-entered.
 */
struct Outro {
    /// What the outro is doing. `Plaque` holds until the scene reads `done()`.
    enum class Phase : std::uint8_t {
        Idle,      ///< No sequence: the race owns the car.
        DriveAway, ///< The car is receding; the plaque is still hidden.
        Plaque,    ///< The car is gone; the next circuit's name is up.
    };

    /**
     * @brief How long the car takes to leave the road.
     *
     * Long enough to read as a drive rather than a pop, short enough that a
     * player who has just won a circuit does not wait through a cutscene.
     */
    static constexpr std::int32_t kDriveAwayMs = 1100;

    /// @brief How long the plaque stays before the next circuit starts.
    static constexpr std::int32_t kPlaqueMs = 2600;

    /// @brief Where the drive starts: the nearest road row, under the player's car.
    static constexpr std::int32_t kStartSegments = 2;

    /// @brief Where the drive ends: the distance at which the car's sprite top
    ///        crosses the horizon, so the plaque never shares a frame with it.
    static constexpr std::int32_t kEndSegments = 35;

    /// Begins the sequence on the drive-away phase, with the plaque still hidden.
    void start() {
        phase = Phase::DriveAway;
        ms = 0;
    }

    /**
     * @brief One frame of the sequence.
     *
     * Time carries over the phase boundary rather than being spent on it, so the
     * sequence is the same length at 60 and at 30 frames a second. The clock is
     * clamped at the end of the current phase, because a scene may take a slow
     * frame here and an overflowing millisecond counter is the one bug that
     * would silently skip the plaque.
     *
     * @param dtMs Frame time in milliseconds. Zero or negative does nothing:
     *        the rules never invent time, and a pause must be a pause.
     */
    void step(std::int32_t dtMs) {
        if (phase == Phase::Idle || dtMs <= 0) {
            return;
        }
        const std::int32_t ceiling =
            phase == Phase::DriveAway ? kDriveAwayMs + kPlaqueMs : kPlaqueMs;
        ms = ceiling - ms < dtMs ? ceiling : ms + dtMs;

        if (phase == Phase::DriveAway && ms >= kDriveAwayMs) {
            // The remainder belongs to the plaque's own clock: a frame that
            // lands past the boundary does not buy the plaque extra time.
            ms -= kDriveAwayMs;
            phase = Phase::Plaque;
        }
    }

    /// @brief True while the sequence owns the screen.
    [[nodiscard]] bool active() const { return phase != Phase::Idle; }

    /// @brief True once the plaque has had its time and the scene may move on.
    [[nodiscard]] bool done() const { return phase == Phase::Plaque && ms >= kPlaqueMs; }

    /**
     * @brief How far ahead of the camera the car is, in Q8 segments.
     *
     * Eased, not linear: the projection shrinks a car as `1 / distance`, so a
     * constant speed turns the whole size change into a burst in the first
     * hundred milliseconds and leaves a dot crawling to the horizon. Squaring the
     * clock starts the car slowly and spends the distance where the pixels are,
     * which is what reads as a car driving away. Between `kStartSegments` and
     * `kEndSegments`, then constant once the plaque is up -- the car does not
     * creep while nobody is watching it. Monotone by construction, which is what
     * the host suite pins: a receding car that ever came back would be a stutter.
     *
     * @return Distance ahead of the camera, Q8 segments.
     */
    [[nodiscard]] std::uint32_t carAheadQ8() const {
        std::int32_t clock = ms;
        if (phase == Phase::Plaque) {
            clock = kDriveAwayMs;
        }
        // Percent of the clock, so the easing is two small integers rather than a
        // division by a squared millisecond count.
        const std::int32_t percent = clock >= kDriveAwayMs ? 100 : clock * 100 / kDriveAwayMs;
        const std::int32_t span = kEndSegments - kStartSegments;
        const std::int32_t ahead = kStartSegments + span * percent * percent / 10000;
        return static_cast<std::uint32_t>(ahead) << 8;
    }

    /**
     * @brief START during the sequence: skip to the end of the current beat.
     *
     * A drive-away becomes its final frame, and a plaque that is already up
     * expires. The plaque never starts at "already left": a player who skips the
     * drive still gets to read which circuit is next.
     */
    void skip() {
        if (phase == Phase::DriveAway) {
            phase = Phase::Plaque;
            ms = 0;
        } else if (phase == Phase::Plaque) {
            ms = kPlaqueMs;
        }
    }

    /// @brief Back to `Idle`, for the race that follows.
    void clear() {
        phase = Phase::Idle;
        ms = 0;
    }

    Phase phase = Phase::Idle;
    std::int32_t ms = 0;   ///< Clock of the current phase, clamped to its length.
};

} // namespace f1
