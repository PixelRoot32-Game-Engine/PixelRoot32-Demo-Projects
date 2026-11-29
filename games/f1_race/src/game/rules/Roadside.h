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
 * whose whole job is to make speed and distance readable. The start line is the
 * exception, and it is already implied by the lap.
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
    Start,    ///< The line: a checkered banner on both sides at segment 0.
    Arrow,    ///< A corner board, on the outside of a bend.
};

/// One arrow every this many segments. Offsets land on ODD segments on purpose:
/// posts own the even ones (`kPostSpacing` is two), so the three marks never
/// fight for the same segment.
constexpr std::uint16_t kArrowSpacing = 24;
constexpr std::uint16_t kArrowOffset = 15;

/// One post every this many segments, alternating verges.
///
/// Two, measured against the projection rather than picked: the road covers
/// about two segments between the bottom row and the middle of the frame, so a
/// coarser fence is one post per screen. Two gives the nearest row its own post
/// and thins out with distance, which is what makes speed readable.
constexpr std::uint16_t kPostSpacing = 2;

/// One barrier every this many segments, on an odd index so it never lands on a
/// post (posts own the even ones).
constexpr std::uint16_t kBarrierSpacing = 24;
constexpr std::uint16_t kBarrierOffset = 9;

/// @brief The mark on one verge of one segment, if any.
///
/// `segment` wraps with the lap; `side` is -1 for the left verge and +1 for the
/// right, the same convention `road::laneColumn` uses.
[[nodiscard]] inline Kind markAt(std::uint32_t segment, std::uint16_t count, int side) {
    if (count == 0 || (side != -1 && side != 1)) {
        return Kind::None;
    }

    const std::uint32_t lap = segment & static_cast<std::uint32_t>(count - 1);

    // The line is a landmark, not decoration: both verges, once per lap. There
    // is no second banner at `count / 2` -- the tables are half a lap repeated,
    // so the halfway point is the far side of the circuit, not another start
    // line, and the original shows one banner per lap.
    if (lap == 0) {
        return Kind::Start;
    }

    if (lap % kPostSpacing == 0) {
        // Alternate by post index, so a straight reads as a fence and a bend as
        // a corner instead of as a wall of posts.
        const bool left = ((lap / kPostSpacing) & 1u) != 0;
        return (side < 0) == left ? Kind::Post : Kind::None;
    }

    if (lap % kArrowSpacing == kArrowOffset) {
        // Both verges: the bend decides which one is "outside", and that is a
        // decision the road makes (it has the curvature), not this table.
        return Kind::Arrow;
    }

    if (lap % kBarrierSpacing == kBarrierOffset) {
        // The barrier takes the verge the post at this distance did not.
        const bool left = ((lap / kBarrierSpacing) & 1u) == 0;
        return (side < 0) == left ? Kind::Barrier : Kind::None;
    }

    return Kind::None;
}

} // namespace f1::roadside
