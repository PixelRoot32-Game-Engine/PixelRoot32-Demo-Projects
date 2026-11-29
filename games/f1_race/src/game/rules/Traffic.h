/**
 * @file Traffic.h
 * @brief The rivals: where they are, how fast, and when one is in your way.
 *
 * The cabinet's traffic is the infinite tube of an arcade, not a field of
 * agents: a handful of cars that exist only as a distance in front of the
 * camera, recycled when the player passes them. Storing them **relative** to the
 * camera instead of as an absolute position along the lap is what makes that
 * cheap and exact:
 *
 *   - the lap's wrap never touches a rival, because a rival is not on the lap;
 *   - the distance is the same number the projection counts in, so painting one
 *     is finding the row whose distance it is -- no conversion, no table;
 *   - the gap closes at the *difference* of speeds, which is the whole reason
 *     LOW cannot catch a fast rival and HI can.
 *
 * Everything here is integers, seeded from a constant, so a field is
 * reproducible: the same seed lays out the same race, and the host suite can
 * assert collisions, recycling and spacing without a screen.
 */
#pragma once

#include <cstdint>

namespace f1 {

/// One rival car.
struct Rival {
    std::int32_t aheadQ8 = 0;    ///< Q8 segments in front of the camera; negative while being passed.
    std::int32_t xQ8 = 0;        ///< Lane: -256 left kerb, 0 centre, 256 right kerb.
    std::int32_t speedQ8 = 0;    ///< Its own pace, Q8 segments per second.
    std::uint8_t palette = 0;    ///< 0..Traffic::kPalettes-1; the painter turns it into a colour.
};

/// The field: a fixed array, seeded, recycled behind the camera.
struct Traffic {
    /// Six is the cabinet's ceiling and the array is fixed: no allocation, no
    /// pointer, nothing to grow on a car that has 25 KB of RAM in use.
    static constexpr int kMax = 6;

    /// Amber, blue and green. The manual's three colours of rival, and the only
    /// thing about a rival that the player can read at the horizon.
    static constexpr int kPalettes = 3;

    /// A recycled rival appears between these distances ahead, in segments.
    ///
    /// The range is short on purpose: this projection runs from 2 segments to
    /// the horizon with the road's half width falling as 1/distance, so a car
    /// twenty segments out is two pixels wide and a car at five is nine. Traffic
    /// lives in the near end of the road -- five to thirty-five segments, which
    /// is between half a second and four seconds ahead -- because out past that
    /// it is not a car, it is a speck.
    static constexpr std::int32_t kSpawnMinQ8 = 5 << 8;
    static constexpr std::int32_t kSpawnRangeQ8 = 30 << 8;

    /// Two rivals are never closer than this along the road. Recycling pushes a
    /// new car forward until it is clear, and a car that catches another in its
    /// own lane is held at its bumper instead of driving through it.
    static constexpr std::int32_t kMinGapQ8 = 5 << 8;

    /// Lanes across the road. Six bands of 88 units apart: wider than two
    /// collision boxes, so two cars in different lanes can share a distance
    /// without touching, and a car in the player's lane is a real obstacle.
    static constexpr int kLanes = 6;
    static constexpr std::int32_t kLaneStepQ8 = 88;
    static constexpr std::int32_t kLaneMinQ8 = -220;

    /// A rival this far behind the camera has been passed: its slot is free.
    static constexpr std::int32_t kPassedQ8 = -(2 << 8);

    /// Half the collision box along the road: one segment, so a rival is a
    /// two-segment-long car for the purposes of a hit.
    static constexpr std::int32_t kCarHalfLengthQ8 = 1 << 8;

    /// Half the collision box across the road: about the car's own half width in
    /// the same units (12 px of a ~100 px half road is ~30 of 256).
    static constexpr std::int32_t kCarHalfLateralQ8 = 34;

    /// Rivals run between 40 % and 75 % of HI's top. LOW's ceiling is 45 %, so
    /// the slowest can be caught in low gear and the fastest cannot be caught at
    /// all without shifting up: that gap is the traffic's whole difficulty.
    static constexpr std::int32_t kSlowestQ8 = 8 << 8;
    static constexpr std::int32_t kFastestQ8 = 15 << 8;

    /// No seed means this one: a race that is the same every time it starts.
    static constexpr std::uint32_t kSeed = 0x1F123BB5u;

    /// @brief Lay out a field of `rivals` cars (clamped to `kMax`) from a seed.
    ///
    /// The opening field is spaced by construction rather than by luck, so the
    /// first frame is never a wall of cars.
    void start(std::uint8_t rivals, std::uint32_t seed) {
        rng_ = seed != 0 ? seed : kSeed;
        count_ = rivals > kMax ? kMax : rivals;

        // The opening field cycles through the three colours from a seeded
        // offset, so a screen never shows one colour of rival -- the manual's
        // three are a promise about what the field looks like, not a chance.
        const int firstPalette = static_cast<int>(rng() % kPalettes);
        for (int i = 0; i < count_; ++i) {
            Rival& rival = rivals_[i];
            rival.aheadQ8 =
                kSpawnMinQ8 + static_cast<std::int32_t>(i) * (kMinGapQ8 + kMinGapQ8 / 2);
            rival.xQ8 = lane();
            rival.speedQ8 = pace();
            rival.palette = static_cast<std::uint8_t>((firstPalette + i) % kPalettes);
        }
    }

    /**
     * @brief One frame: the gap closes at the difference of speeds.
     *
     * A rival faster than the car walks away, which is not a bug but the rule
     * that makes HI necessary -- and it also means the field needs no
     * "disappeared into the distance" case: it is simply far ahead.
     */
    void step(std::int32_t dtMs, std::int32_t playerSpeedQ8) {
        if (dtMs <= 0) {
            return;
        }
        for (int i = 0; i < count_; ++i) {
            Rival& rival = rivals_[i];
            rival.aheadQ8 -= (playerSpeedQ8 - rival.speedQ8) * dtMs / 1000;
            if (rival.aheadQ8 < kPassedQ8) {
                respawn(i);
            }
        }

        // Nobody drives through anybody: a car that closes on a slower one in
        // the same lane is held at its bumper. Six entries, so the double loop
        // is cheaper than any bookkeeping that would replace it -- and it runs
        // again while it still moves something, because pushing one car back
        // can close the gap to the one behind it.
        for (int pass = 0; pass < kMax * 2; ++pass) {
            bool moved = false;
            for (int i = 0; i < count_; ++i) {
                for (int j = 0; j < count_; ++j) {
                    if (i == j) {
                        continue;
                    }
                    if (absolute(rivals_[i].xQ8 - rivals_[j].xQ8) >= kLaneStepQ8) {
                        continue;
                    }
                    const std::int32_t gap = rivals_[j].aheadQ8 - rivals_[i].aheadQ8;
                    if (gap > 0 && gap < kMinGapQ8) {
                        rivals_[i].aheadQ8 = rivals_[j].aheadQ8 - kMinGapQ8;
                        moved = true;
                    }
                }
            }
            if (!moved) {
                break;
            }
        }
    }

    /**
     * @brief The rival the car is touching, or -1.
     *
     * Two intervals, not pixels: a hit is a rival inside the car's length and
     * inside its width. Nothing here knows how wide the road is on screen.
     */
    [[nodiscard]] int hit(std::int32_t playerXQ8) const {
        for (int i = 0; i < count_; ++i) {
            const Rival& rival = rivals_[i];
            if (absolute(rival.aheadQ8) > kCarHalfLengthQ8) {
                continue;
            }
            if (absolute(rival.xQ8 - playerXQ8) > kCarHalfLateralQ8) {
                continue;
            }
            return i;
        }
        return -1;
    }

    [[nodiscard]] int count() const { return count_; }

    [[nodiscard]] const Rival& rival(int index) const { return rivals_[index]; }

    /// @brief Where the field is, for a log line or a test.
    Rival& mutableRival(int index) { return rivals_[index]; }

private:
    static constexpr std::int32_t absolute(std::int32_t value) {
        return value < 0 ? -value : value;
    }

    /// xorshift32: four lines, no table, and the same sequence on every platform.
    std::uint32_t rng() {
        std::uint32_t x = rng_ != 0 ? rng_ : kSeed;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        rng_ = x;
        return x;
    }

    /// Center of one of the six lanes across the tarmac.
    static constexpr std::int32_t laneAt(int slot) {
        return kLaneMinQ8 + static_cast<std::int32_t>(slot) * kLaneStepQ8;
    }

    /// A lane on the tarmac, leaving room for the car's own width at the kerb.
    std::int32_t lane() { return laneAt(static_cast<int>(rng() % kLanes)); }

    std::int32_t pace() {
        return kSlowestQ8 +
               static_cast<std::int32_t>(rng() % static_cast<std::uint32_t>(kFastestQ8 - kSlowestQ8 + 1));
    }

    void respawn(int index) {
        Rival& rival = rivals_[index];
        std::int32_t ahead =
            kSpawnMinQ8 + static_cast<std::int32_t>(rng() % static_cast<std::uint32_t>(kSpawnRangeQ8));

        // Push the new car forward until it is clear of every other one. A
        // retry loop over six integers, not a search: each step adds a whole
        // gap, so this terminates in at most kMax steps in practice.
        for (int guard = 0; guard < kMax * 2; ++guard) {
            bool clear = true;
            for (int i = 0; i < count_; ++i) {
                if (i == index) {
                    continue;
                }
                const std::int32_t delta = rivals_[i].aheadQ8 - ahead;
                if (delta > -kMinGapQ8 && delta < kMinGapQ8) {
                    clear = false;
                    break;
                }
            }
            if (clear) {
                break;
            }
            ahead += kMinGapQ8;
        }

        rival.aheadQ8 = ahead;
        rival.xQ8 = lane();
        rival.speedQ8 = pace();
        rival.palette = static_cast<std::uint8_t>(rng() % kPalettes);
    }

    Rival rivals_[kMax] = {};
    int count_ = 0;
    std::uint32_t rng_ = kSeed;
};

} // namespace f1
