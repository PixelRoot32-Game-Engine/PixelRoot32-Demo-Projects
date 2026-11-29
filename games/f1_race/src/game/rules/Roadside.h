/**
 * @file Roadside.h
 * @brief What stands on the verge, derived from the segment index.
 *
 * F6's billboards are not a second table. A post, a barrier and the two boards
 * are rules over the segment the walk is already visiting, so the same table
 * that paints the tarmac, places the traffic and draws the minimap also puts
 * the furniture out there -- and the segments stay two bytes.
 *
 * Rules instead of data on purpose: a stored mark would need a side, a kind and
 * a length per segment, which is more data than the road itself, for something
 * whose whole job is to make speed and distance readable. The start and the
 * goal are the exception, and they are already implied by the lap.
 *
 * This header has no engine dependency and is checked on the host.
 */
#pragma once

#include <cstdint>

namespace f1::roadside {

/// What a mark is. The painter owns how each one looks.
enum class Kind : std::uint8_t {
    None,
    Post,     ///< A white post with a red cap, one verge at a time.
    Barrier,  ///< A short guard rail, on the verge the posts are not using.
    Start,    ///< The line: a board on both sides at segment 0.
    Goal,     ///< The halfway board, both sides, at `count / 2`.
};

/// One post every this many segments, alternating verges.
///
/// Two, measured against the projection rather than picked: the road covers
/// about two segments between the bottom row and the middle of the frame, so a
/// coarser fence is one post per screen. Two gives the nearest row its own post
/// and thins out with distance, which is what makes speed readable.
constexpr std::uint16_t kPostSpacing = 2;

/// One barrier every this many segments, offset so it never lands on a post
/// (any multiple of `kPostSpacing` would be claimed by the post first).
constexpr std::uint16_t kBarrierSpacing = 24;
constexpr std::uint16_t kBarrierOffset = 2;

/// @brief The mark on one verge of one segment, if any.
///
/// `segment` wraps with the lap; `side` is -1 for the left verge and +1 for the
/// right, the same convention `road::laneColumn` uses.
[[nodiscard]] inline Kind markAt(std::uint32_t segment, std::uint16_t count, int side) {
    if (count == 0 || (side != -1 && side != 1)) {
        return Kind::None;
    }

    const std::uint32_t lap = segment & static_cast<std::uint32_t>(count - 1);

    // The two boards are landmarks, not decoration: both verges, once.
    if (lap == 0) {
        return Kind::Start;
    }
    if (lap == static_cast<std::uint32_t>(count / 2)) {
        return Kind::Goal;
    }

    if (lap % kPostSpacing == 0) {
        // Alternate by post index, so a straight reads as a fence and a bend as
        // a corner instead of as a wall of posts.
        const bool left = ((lap / kPostSpacing) & 1u) != 0;
        return (side < 0) == left ? Kind::Post : Kind::None;
    }

    if (lap % kBarrierSpacing == kBarrierOffset) {
        // The barrier takes the verge the post at this distance did not.
        const bool left = ((lap / kBarrierSpacing) & 1u) == 0;
        return (side < 0) == left ? Kind::Barrier : Kind::None;
    }

    return Kind::None;
}

} // namespace f1::roadside
