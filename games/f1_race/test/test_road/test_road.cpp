/*
 * The projection, tested without an engine and without a display.
 *
 * F2's whole risk is geometry: a road that is projected wrong looks like a
 * road until you drive it. So the two things that can be checked with integers
 * are checked here, on the same code the demo runs:
 *
 *   - the curvature tables close, wrap with a mask and are a power of two, so
 *     "one lap" is a sum and not a special case;
 *   - the per-row walk keeps every row in its band, puts the bend on the side
 *     the curve says and grows it with distance, and shears the band by the
 *     eye's lateral position -- stronger near the camera than at the horizon,
 *     which is what makes a corner sweep past instead of sitting far away;
 *   - the car keeps its outer edge on the tarmac's edge with the eye applied,
 *     so the shear moves the road and not the car's place on it.
 *
 * `paint` is exercised through a recording target: the painter writes spans
 * through a two-method interface, so the suite can assert that no row escapes
 * the frame and that the band is fully covered, with nothing linked but the
 * standard library.
 */
#include <cstdint>
#include <vector>

#include <unity.h>

#include "game/rules/Circuit.h"
#include "game/rules/Palette.h"
#include "game/rules/RivalTiers.h"
#include "game/rules/RoadMath.h"
#include "game/rules/RoadTraffic.h"
#include "game/rules/Roadside.h"
#include "game/rules/RoadView.h"
#include "game/rules/Traffic.h"
#include "generated/circuits.h"

namespace {

using namespace f1;

constexpr int kWidth = 240;
constexpr int kHeight = 240;

/// A circuit with no curvature at all: the road should be a rectangle.
Segment gStraight[8] = {};
Circuit gStraightCircuit{gStraight, 8, 30, 0};

/// The same table turning one way, and then the other.
Segment gRight[8] = {{24, 0}, {24, 0}, {24, 0}, {24, 0}, {24, 0}, {24, 0}, {24, 0}, {24, 0}};
Circuit gRightCircuit{gRight, 8, 30, 0};

Segment gLeft[8] = {{-24, 0}, {-24, 0}, {-24, 0}, {-24, 0},
                    {-24, 0}, {-24, 0}, {-24, 0}, {-24, 0}};
Circuit gLeftCircuit{gLeft, 8, 30, 0};

road::Projection makeProjection() {
    road::Projection projection;
    projection.build(kWidth, kHeight);
    return projection;
}

struct Recorder {
    int width = kWidth;
    int height = kHeight;
    int spans = 0;
    int verticalEscapes = 0;
    std::vector<std::uint8_t> covered;

    explicit Recorder(int w, int h)
        : width(w), height(h), covered(static_cast<std::size_t>(w) * h, 0) {}

    void span(int x, int y, int w, palette::Rgb) {
        ++spans;
        if (y < 0 || y >= height) {
            ++verticalEscapes;
            return;
        }
        if (x < 0) {
            w += x;
            x = 0;
        }
        if (x + w > width) {
            w = width - x;
        }
        for (int i = 0; i < w; ++i) {
            covered[static_cast<std::size_t>(y) * width + x + i] = 1;
        }
    }

    void fill(int x, int y, int w, int h, palette::Rgb colour) {
        for (int row = 0; row < h; ++row) {
            span(x, y + row, w, colour);
        }
    }
};

} // namespace

void setUp(void) {}
void tearDown(void) {}

void test_generated_circuits_close(void) {
    TEST_ASSERT_TRUE(circuits::kCount > 0);
    for (int c = 0; c < circuits::kCount; ++c) {
        const Circuit& circuit = circuits::kCircuits[c];
        TEST_ASSERT_NOT_NULL(circuit.segments);
        TEST_ASSERT_TRUE(circuit.count >= 8);
        TEST_ASSERT_EQUAL_UINT16(0, static_cast<std::uint16_t>(circuit.count & (circuit.count - 1)));

        std::int32_t total = 0;
        std::int32_t turning = 0;
        for (int i = 0; i < circuit.count; ++i) {
            total += circuit.segments[i].curve;
            if (circuit.segments[i].curve != 0) {
                ++turning;
            }
            TEST_ASSERT_EQUAL_INT8(0, circuit.segments[i].hill);
        }
        // A lap that does not sum to a full circle is a lap that does not close.
        // Clockwise circuits close on the negative total, which is the same loop.
        TEST_ASSERT_EQUAL_INT32(kLapTurnUnits, total < 0 ? -total : total);
        TEST_ASSERT_TRUE(turning > 0);
    }
}

void test_segment_lookup_wraps_by_mask(void) {
    const Circuit& circuit = gStraightCircuit;
    TEST_ASSERT_EQUAL_UINT16(7, maskOf(circuit));
    TEST_ASSERT_EQUAL_PTR(&circuit.segments[3], &segmentAt(circuit, 3));
    TEST_ASSERT_EQUAL_PTR(&circuit.segments[3], &segmentAt(circuit, 11));
    TEST_ASSERT_EQUAL_PTR(&circuit.segments[3], &segmentAt(circuit, 3 + 8 * 97));
}

void test_projection_covers_the_band(void) {
    const road::Projection projection = makeProjection();
    TEST_ASSERT_EQUAL_INT(kHeight * road::kHorizonPercent / 100, projection.horizon);
    TEST_ASSERT_EQUAL_INT(kHeight - projection.horizon, projection.rows);
    TEST_ASSERT_EQUAL_INT(kWidth / 2, projection.centreX);
    TEST_ASSERT_EQUAL_INT(kWidth * road::kRoadHalfPercent / 100,
                          projection.halfWidth(projection.rows - 1));

    for (int i = 0; i < projection.rows; ++i) {
        TEST_ASSERT_TRUE(projection.halfWidth(i) >= 1);
        TEST_ASSERT_TRUE(projection.distanceQ6[i] > 0);
        if (i > 0) {
            // Narrower and farther away, row by row, up to the horizon.
            TEST_ASSERT_TRUE(projection.halfWidth(i) >= projection.halfWidth(i - 1));
            TEST_ASSERT_TRUE(projection.distanceQ6[i] <= projection.distanceQ6[i - 1]);
        }
    }
    // The nearest row is the nearest the camera ever gets: two segments.
    TEST_ASSERT_TRUE(projection.distanceQ6[projection.rows - 1] >= 128);
    TEST_ASSERT_TRUE(projection.distanceQ6[0] > projection.distanceQ6[projection.rows - 1]);
}

void test_straight_road_stays_centred(void) {
    const road::Projection projection = makeProjection();
    road::Camera camera;
    camera.zQ8 = 3u << 8;

    int rows = 0;
    const road::WalkResult result = road::walk(projection, gStraightCircuit, camera, [&](const road::Row& row) {
        ++rows;
        TEST_ASSERT_TRUE(row.y >= projection.horizon);
        TEST_ASSERT_TRUE(row.y < kHeight);
        TEST_ASSERT_EQUAL_INT(projection.centreX, row.centre);
        TEST_ASSERT_EQUAL_INT(projection.halfWidth(row.y - projection.horizon), row.halfWidth);
        TEST_ASSERT_TRUE(row.kerb >= 1);
        TEST_ASSERT_TRUE(row.kerb <= row.halfWidth);
        TEST_ASSERT_EQUAL_INT(row.left(), row.centre - row.halfWidth);
        TEST_ASSERT_EQUAL_INT(row.right(), row.centre + row.halfWidth);
        TEST_ASSERT_TRUE(row.left() < row.right());
    });

    TEST_ASSERT_EQUAL_INT(projection.rows, rows);
    TEST_ASSERT_EQUAL_INT(0, result.farBend);
}

void test_bend_follows_the_curve_sign(void) {
    const road::Projection projection = makeProjection();
    road::Camera camera;

    road::WalkResult right = road::walk(projection, gRightCircuit, camera, [](const road::Row&) {});
    road::WalkResult left = road::walk(projection, gLeftCircuit, camera, [](const road::Row&) {});
    road::WalkResult straight = road::walk(projection, gStraightCircuit, camera, [](const road::Row&) {});

    TEST_ASSERT_TRUE(right.farBend > 0);
    TEST_ASSERT_TRUE(left.farBend < 0);
    TEST_ASSERT_EQUAL_INT(right.farBend, -left.farBend);
    TEST_ASSERT_EQUAL_INT(0, straight.farBend);
}

void test_bend_grows_with_distance(void) {
    const road::Projection projection = makeProjection();
    road::Camera camera;

    std::vector<int> bend(static_cast<std::size_t>(projection.rows), 0);
    road::walk(projection, gRightCircuit, camera, [&](const road::Row& row) {
        bend[static_cast<std::size_t>(row.y - projection.horizon)] = row.centre - projection.centreX;
    });

    // Index 0 is the farthest row and the last index is the road under the
    // camera: the bend builds towards the horizon and never turns back on
    // itself on a constant curve. The nearest row is not exactly zero -- the
    // centreline has already curved over the two segments between the eye and
    // it -- but it is a couple of pixels, not a bend, and that is what keeps the
    // rows continuous instead of stepping in whole segments.
    TEST_ASSERT_TRUE(bend[static_cast<std::size_t>(projection.rows - 1)] >= 0);
    TEST_ASSERT_TRUE(bend[static_cast<std::size_t>(projection.rows - 1)] <= 4);
    for (int i = 1; i < projection.rows; ++i) {
        TEST_ASSERT_TRUE(bend[static_cast<std::size_t>(i)] <= bend[static_cast<std::size_t>(i - 1)]);
    }
    TEST_ASSERT_TRUE(bend[0] > 0);
}

void test_the_eye_shears_the_near_rows_and_leaves_the_horizon(void) {
    const road::Projection projection = makeProjection();
    road::Camera camera;
    camera.xQ8 = 256;

    std::vector<int> shift(static_cast<std::size_t>(projection.rows), 0);
    road::walk(projection, gStraightCircuit, camera, [&](const road::Row& row) {
        shift[static_cast<std::size_t>(row.y - projection.horizon)] =
            projection.centreX - row.centre;
    });

    // The eye is at the right kerb: the tarmac moves left, and the bottom row
    // moves by exactly its own half width -- the eye's travel at 1:1 there.
    TEST_ASSERT_EQUAL_INT(projection.halfWidth(projection.rows - 1),
                          shift[static_cast<std::size_t>(projection.rows - 1)]);

    // The horizon does not move: a single pixel of half width cannot carry a
    // 256-pixel eye. That is the whole point -- the band sweeps under the car
    // and the skyline stays.
    TEST_ASSERT_TRUE(shift[0] <= 2);

    // Monotone towards the camera, and never past the bottom row's shift.
    for (int i = 1; i < projection.rows; ++i) {
        TEST_ASSERT_TRUE(shift[static_cast<std::size_t>(i)] >=
                         shift[static_cast<std::size_t>(i - 1)]);
        TEST_ASSERT_TRUE(shift[static_cast<std::size_t>(i)] <=
                         shift[static_cast<std::size_t>(projection.rows - 1)]);
    }
    TEST_ASSERT_TRUE(shift[static_cast<std::size_t>(projection.rows / 2)] > 0);

    // The other side is the same magnitude, mirrored.
    road::Camera other;
    other.xQ8 = -256;
    std::vector<int> mirrored(static_cast<std::size_t>(projection.rows), 0);
    road::walk(projection, gStraightCircuit, other, [&](const road::Row& row) {
        mirrored[static_cast<std::size_t>(row.y - projection.horizon)] =
            row.centre - projection.centreX;
    });
    for (int i = 0; i < projection.rows; ++i) {
        TEST_ASSERT_EQUAL_INT(shift[static_cast<std::size_t>(i)],
                              mirrored[static_cast<std::size_t>(i)]);
    }
}

void test_the_eye_follows_most_of_the_car_and_leaves_a_sliver_on_screen(void) {
    TEST_ASSERT_EQUAL_INT(0, road::eyeXQ8(0));
    TEST_ASSERT_EQUAL_INT(-road::eyeXQ8(200), road::eyeXQ8(-200));

    // The car keeps roughly a tenth of its travel: enough to read that it is at
    // the kerb, not enough for the car to be the thing that moves.
    const int kept = 256 - road::eyeXQ8(256);
    TEST_ASSERT_TRUE(kept >= 24);
    TEST_ASSERT_TRUE(kept <= 40);

    int previous = road::eyeXQ8(-256);
    for (std::int32_t x = -192; x <= 256; x += 64) {
        const int eye = road::eyeXQ8(x);
        TEST_ASSERT_TRUE(eye >= previous);
        previous = eye;
    }
}

void test_the_car_keeps_its_edge_on_the_kerb_with_the_eye_shifted(void) {
    const road::Projection projection = makeProjection();
    const int halfBottom = projection.halfWidth(projection.rows - 1);
    constexpr int kCarHalf = 20;

    for (std::int32_t x = -256; x <= 256; x += 64) {
        road::Camera camera;
        camera.xQ8 = road::eyeXQ8(x);
        const int centre = road::bottomCentre(projection, camera);
        const int column = road::carColumn(centre, halfBottom, kCarHalf, x);

        // Full lock puts the outer edge on the tarmac's edge even though the
        // band has slid away from the frame's middle; in between the car never
        // leaves the road it is being drawn on.
        if (x == 256) {
            TEST_ASSERT_EQUAL_INT(centre + halfBottom, column + 2 * kCarHalf);
        }
        if (x == -256) {
            TEST_ASSERT_EQUAL_INT(centre - halfBottom, column);
        }
        TEST_ASSERT_TRUE(column >= centre - halfBottom);
        TEST_ASSERT_TRUE(column + 2 * kCarHalf <= centre + halfBottom);
    }
}

void test_car_column_follows_the_lateral_offset(void) {
    const road::Projection projection = makeProjection();
    const int halfBottom = projection.halfWidth(projection.rows - 1);
    constexpr int kCarHalf = 12;

    // Centred: the car straddles the camera axis.
    TEST_ASSERT_EQUAL_INT(projection.centreX - kCarHalf,
                          road::carColumn(projection.centreX, halfBottom, kCarHalf, 0));

    // At the edges the car's outer edge stops at the road's edge, so it can be
    // driven onto the kerb but not off the frame.
    const int right = road::carColumn(projection.centreX, halfBottom, kCarHalf, 256);
    const int left = road::carColumn(projection.centreX, halfBottom, kCarHalf, -256);
    TEST_ASSERT_EQUAL_INT(projection.centreX + halfBottom - 2 * kCarHalf, right);
    TEST_ASSERT_EQUAL_INT(projection.centreX - halfBottom, left);

    // Symmetric about the axis, and monotone in between: steering never jumps
    // the car to the other side of the road.
    TEST_ASSERT_EQUAL_INT(2 * projection.centreX - 2 * kCarHalf, left + right);
    int previous = left;
    for (std::int32_t x = -256; x <= 256; x += 32) {
        const int column = road::carColumn(projection.centreX, halfBottom, kCarHalf, x);
        TEST_ASSERT_TRUE(column >= previous);
        previous = column;
    }
}

void test_every_circuit_stays_in_its_band(void) {
    const road::Projection projection = makeProjection();
    for (int c = 0; c < circuits::kCount; ++c) {
        {
            road::Camera camera;
            camera.zQ8 = static_cast<std::uint32_t>(c * 64) << 8;
            road::walk(projection, circuits::kCircuits[c], camera, [&](const road::Row& row) {
                TEST_ASSERT_TRUE(row.y >= projection.horizon);
                TEST_ASSERT_TRUE(row.y < kHeight);
                TEST_ASSERT_TRUE(row.halfWidth >= 1);
                TEST_ASSERT_TRUE(row.kerb >= 1);
                TEST_ASSERT_TRUE(row.kerb <= row.halfWidth);
                TEST_ASSERT_TRUE(row.left() < row.right());
                TEST_ASSERT_TRUE(row.segment < circuits::kCircuits[c].count);
            });
        }
    }
}

void test_dashes_follow_the_segment_index(void) {
    const road::Projection projection = makeProjection();
    road::Camera camera;

    bool sawDash = false;
    bool sawGap = false;
    std::int32_t dashBySegment[8] = {-1, -1, -1, -1, -1, -1, -1, -1};

    road::walk(projection, gStraightCircuit, camera, [&](const road::Row& row) {
        const bool dashed = row.dash > 0;
        if (dashed) {
            sawDash = true;
        } else {
            sawGap = true;
        }
        // Rows of one segment agree on whether the dash is painted, or it would
        // flicker along its length. Its width still follows the row's scale.
        const std::int32_t dashedFlag = dashed ? 1 : 0;
        if (dashBySegment[row.segment] < 0) {
            dashBySegment[row.segment] = dashedFlag;
        } else {
            TEST_ASSERT_EQUAL_INT32(dashBySegment[row.segment], dashedFlag);
        }
    });

    TEST_ASSERT_TRUE(sawDash);
    TEST_ASSERT_TRUE(sawGap);
}

void test_paint_covers_the_frame_and_never_escapes_it(void) {
    const road::Projection projection = makeProjection();

    for (int c = 0; c < circuits::kCount; ++c) {
        Recorder recorder(kWidth, kHeight);
        road::Camera camera;
        camera.zQ8 = 40u << 8;

        road::paint(recorder, projection, circuits::kCircuits[c], camera, kWidth, kHeight);

        // Four spans per row at most, and every row is painted at least once.
        TEST_ASSERT_TRUE(recorder.spans >= projection.rows);
        TEST_ASSERT_EQUAL_INT(0, recorder.verticalEscapes);
        // Every row is a whole band: sky above the horizon, road below it.
        int holes = 0;
        for (std::size_t i = 0; i < recorder.covered.size(); ++i) {
            if (recorder.covered[i] == 0) {
                ++holes;
            }
        }
        TEST_ASSERT_EQUAL_INT(0, holes);
    }
}

// --- Traffic on the road -----------------------------------------------------

/// A target that keeps every span, so a case can ask where a colour went and how
/// wide it was. The painter is a template over two methods; this is what makes
/// "the rivals are drawn where the projection says" an assertion.
struct SpanLog {
    struct Span {
        int x, y, w;
        palette::Rgb colour;
    };
    std::vector<Span> spans;

    void span(int x, int y, int w, palette::Rgb colour) { spans.push_back({x, y, w, colour}); }
    void fill(int x, int y, int w, int h, palette::Rgb colour) {
        for (int row = 0; row < h; ++row) {
            span(x, y + row, w, colour);
        }
    }

    static bool is(palette::Rgb a, palette::Rgb b) {
        return a.r == b.r && a.g == b.g && a.b == b.b;
    }

    /// Width of the widest span of a role: the rival's body.
    int widestOf(palette::Role role) const {
        const palette::Rgb wanted = palette::rgb(role);
        int widest = 0;
        for (const Span& span : spans) {
            if (is(span.colour, wanted) && span.w > widest) {
                widest = span.w;
            }
        }
        return widest;
    }

    /// Left edge of the widest span of a role, or -1.
    int bodyXOf(palette::Role role) const {
        const palette::Rgb wanted = palette::rgb(role);
        int widest = 0;
        int x = -1;
        for (const Span& span : spans) {
            if (is(span.colour, wanted) && span.w > widest) {
                widest = span.w;
                x = span.x;
            }
        }
        return x;
    }

    /// Row of the first span of a role, or -1: the order spans arrive in is the
    /// order they are painted in.
    int firstYOf(palette::Role role) const {
        const palette::Rgb wanted = palette::rgb(role);
        for (const Span& span : spans) {
            if (is(span.colour, wanted)) {
                return span.y;
            }
        }
        return -1;
    }

    /// True when this exact colour reached the frame.
    bool painted(palette::Rgb colour) const {
        for (const Span& span : spans) {
            if (is(span.colour, colour)) {
                return true;
            }
        }
        return false;
    }
};

void test_a_rival_is_placed_on_the_road_s_centreline_and_at_its_lane(void) {
    const road::Projection projection = makeProjection();
    road::Camera camera;

    Traffic field;
    field.start(1, 0x1234u);
    field.mutableRival(0).aheadQ8 = 6 << 8;
    field.mutableRival(0).xQ8 = 0;
    field.mutableRival(0).palette = 0;

    road::RivalPlan centred;
    road::planRivals(centred, projection, gStraightCircuit, camera, field);
    TEST_ASSERT_EQUAL_INT(1, centred.count);

    const road::PlacedRival& placed = centred.items[0];
    const rival::Size size = rival::kSizes[placed.tier];
    // In the middle of the road, so its middle is the camera axis.
    TEST_ASSERT_INT_WITHIN(1, projection.centreX, placed.x + size.width / 2);
    TEST_ASSERT_TRUE(placed.y >= projection.horizon);
    TEST_ASSERT_TRUE(placed.y + size.height <= kHeight);
    TEST_ASSERT_TRUE(placed.x >= 0);
    TEST_ASSERT_TRUE(placed.x + size.width <= kWidth);

    // The same car on the right kerb is placed to the right of that.
    field.mutableRival(0).xQ8 = 220;
    road::RivalPlan atTheKerb;
    road::planRivals(atTheKerb, projection, gStraightCircuit, camera, field);
    TEST_ASSERT_EQUAL_INT(1, atTheKerb.count);
    TEST_ASSERT_TRUE(atTheKerb.items[0].x > placed.x + 20);
}

void test_a_rival_farther_out_gets_a_smaller_tier(void) {
    const road::Projection projection = makeProjection();
    road::Camera camera;

    Traffic near;
    near.start(1, 0x1234u);
    near.mutableRival(0).aheadQ8 = 4 << 8;
    near.mutableRival(0).xQ8 = 0;
    near.mutableRival(0).palette = 0;
    road::RivalPlan close;
    road::planRivals(close, projection, gStraightCircuit, camera, near);

    Traffic far;
    far.start(1, 0x1234u);
    far.mutableRival(0).aheadQ8 = 24 << 8;
    far.mutableRival(0).xQ8 = 0;
    far.mutableRival(0).palette = 0;
    road::RivalPlan distant;
    road::planRivals(distant, projection, gStraightCircuit, camera, far);

    TEST_ASSERT_EQUAL_INT(1, close.count);
    TEST_ASSERT_EQUAL_INT(1, distant.count);
    // The tier is the row's own width against the nearest row's, so it falls
    // with distance without a table of distances to keep in step.
    TEST_ASSERT_TRUE(close.items[0].tier < distant.items[0].tier);
    TEST_ASSERT_TRUE(rival::kSizes[close.items[0].tier].width >
                     rival::kSizes[distant.items[0].tier].width);
    TEST_ASSERT_TRUE(rival::kSizes[distant.items[0].tier].width >= 4);
}

void test_a_rival_beyond_the_projection_is_not_planned(void) {
    const road::Projection projection = makeProjection();
    road::Camera camera;

    Traffic field;
    field.start(1, 0x1234u);
    field.mutableRival(0).aheadQ8 = 5000 << 8;   // past the last row's distance
    field.mutableRival(0).palette = 0;

    road::RivalPlan plan;
    road::planRivals(plan, projection, gStraightCircuit, camera, field);

    TEST_ASSERT_EQUAL_INT(0, plan.count);
}

void test_rivals_are_planned_far_to_near(void) {
    const road::Projection projection = makeProjection();
    road::Camera camera;

    Traffic field;
    field.start(2, 0x1234u);
    field.mutableRival(0).aheadQ8 = 4 << 8;      // near, amber
    field.mutableRival(0).xQ8 = -120;
    field.mutableRival(0).palette = 0;
    field.mutableRival(1).aheadQ8 = 16 << 8;     // far, blue
    field.mutableRival(1).xQ8 = 120;
    field.mutableRival(1).palette = 1;

    road::RivalPlan plan;
    road::planRivals(plan, projection, gStraightCircuit, camera, field);
    TEST_ASSERT_EQUAL_INT(2, plan.count);

    // Far first, and a farther row is higher up: that pair of facts is the
    // whole depth buffer.
    TEST_ASSERT_TRUE(plan.items[0].rival->aheadQ8 > plan.items[1].rival->aheadQ8);
    TEST_ASSERT_TRUE(plan.items[0].y < plan.items[1].y);
    TEST_ASSERT_EQUAL_INT(1, plan.items[0].rival->palette);
    TEST_ASSERT_EQUAL_INT(0, plan.items[1].rival->palette);
}

void test_a_car_driving_away_shrinks_and_leaves_the_road(void) {
    // The end-of-circuit sequence reuses the rivals' placement: the car that
    // drives away is the same picture at the same tiers, only its distance is
    // the one the outro owns instead of a rival's. What has to be true is that
    // the distance alone makes it shrink and then vanish behind the horizon.
    const road::Projection projection = makeProjection();
    road::Camera camera;

    const road::AheadPlacement near =
        road::placeAhead(projection, gStraightCircuit, camera, 2u << 8, 0);
    // Two segments ahead is the nearest road row, which is where the player's
    // own car stands: the largest tier, at the bottom of the frame.
    TEST_ASSERT_TRUE(near.visible);
    TEST_ASSERT_EQUAL_INT(0, near.tier);
    const rival::Size nearSize = rival::kSizes[near.tier];
    TEST_ASSERT_TRUE(near.y + nearSize.height >= kHeight - 2);

    const road::AheadPlacement farther =
        road::placeAhead(projection, gStraightCircuit, camera, 20u << 8, 0);
    TEST_ASSERT_TRUE(farther.visible);
    TEST_ASSERT_TRUE(farther.tier > near.tier);
    TEST_ASSERT_TRUE(farther.y < near.y);

    // Sixty segments out the car's top would land above the horizon: it is in
    // the sky, so it is not drawn at all. That is the car disappearing.
    const road::AheadPlacement gone =
        road::placeAhead(projection, gStraightCircuit, camera, 60u << 8, 0);
    TEST_ASSERT_FALSE(gone.visible);

    // And it never comes back: the tier only falls as the car recedes, so a
    // drive-away cannot pop a bigger car at the far end.
    int previous = -1;
    for (std::uint32_t ahead = 2; ahead <= 60; ++ahead) {
        const road::AheadPlacement placement =
            road::placeAhead(projection, gStraightCircuit, camera, ahead << 8, 0);
        TEST_ASSERT_TRUE(placement.tier >= previous);
        previous = placement.tier;
    }
}

void test_the_landscape_comes_from_the_circuit_s_own_tone(void) {
    // F6's landscape is not a second picture: it is the same walk with the four
    // landscape roles resolved through the circuit's tone. So the only thing to
    // check is that the tone reaches the frame -- and that a day circuit still
    // paints the day sky F2 shipped.
    const road::Projection projection = makeProjection();
    road::Camera camera;

    SpanLog day;
    road::paint(day, projection, gStraightCircuit, camera, kWidth, kHeight);
    TEST_ASSERT_TRUE(day.painted(palette::rgb(palette::Tone::Green, palette::Role::Sky)));
    TEST_ASSERT_TRUE(day.painted(palette::rgb(palette::Tone::Green, palette::Role::Grass)));

    Circuit night = gStraightCircuit;
    night.tone = palette::Tone::Night;
    SpanLog dark;
    road::paint(dark, projection, night, camera, kWidth, kHeight);

    TEST_ASSERT_TRUE(dark.painted(palette::rgb(palette::Tone::Night, palette::Role::Sky)));
    TEST_ASSERT_TRUE(dark.painted(palette::rgb(palette::Tone::Night, palette::Role::Grass)));
    // The day colours are gone from the frame, not merely added to it.
    TEST_ASSERT_FALSE(dark.painted(palette::rgb(palette::Tone::Green, palette::Role::Sky)));
    TEST_ASSERT_FALSE(dark.painted(palette::rgb(palette::Tone::Green, palette::Role::Grass)));
}

void test_the_roadside_marks_follow_the_segment_table(void) {
    // F6's billboards are not stored: a post is a rule over the segment index,
    // so the same table that draws the road and places the traffic also puts the
    // furniture on the verge.
    const std::uint16_t count = 512;

    // The line is the only banner, and both sides get one. Halfway is the far
    // side of a table that is half a lap repeated, not a second start line: a
    // banner there made the player think the lap had restarted.
    for (int side = -1; side <= 1; side += 2) {
        TEST_ASSERT_TRUE(roadside::markAt(0, count, side) == roadside::Kind::Start);
        TEST_ASSERT_TRUE(roadside::markAt(count / 2, count, side) != roadside::Kind::Start);
        TEST_ASSERT_TRUE(roadside::markAt(7, count, side) == roadside::Kind::None);
        // Exactly one banner per lap, on both verges.
        for (std::uint16_t segment = 1; segment < count; ++segment) {
            TEST_ASSERT_TRUE(roadside::markAt(segment, count, side) != roadside::Kind::Start);
        }
    }

    // Posts alternate sides and keep their spacing: every 16 segments one side,
    // never both, and the sides trade over the lap.
    int left = 0;
    int right = 0;
    for (std::uint16_t segment = 1; segment < count; ++segment) {
        const roadside::Kind onLeft = roadside::markAt(segment, count, -1);
        const roadside::Kind onRight = roadside::markAt(segment, count, 1);
        const bool isPost = onLeft == roadside::Kind::Post || onRight == roadside::Kind::Post;
        TEST_ASSERT_EQUAL_INT(isPost, segment % roadside::kPostSpacing == 0);
        if (isPost) {
            TEST_ASSERT_TRUE((onLeft == roadside::Kind::Post) != (onRight == roadside::Kind::Post));
            left += onLeft == roadside::Kind::Post ? 1 : 0;
            right += onRight == roadside::Kind::Post ? 1 : 0;
        }
    }
    TEST_ASSERT_TRUE(left > 0);
    // The one board swallows the right-side post that would have fallen on it in
    // this table, so a spread of one is the rule being right, not a miscount.
    TEST_ASSERT_INT_WITHIN(2, left, right);
}

void test_every_mark_is_painted_on_its_verge_and_inside_the_frame(void) {
    // The painter is a function of one row, so the frame bounds and the verge
    // are checked with no walk in the way.
    const road::Row row{100, 120, 100, 6, 0, 0, false};

    for (int side = -1; side <= 1; side += 2) {
        const roadside::Kind kinds[] = {roadside::Kind::Post,
                                              roadside::Kind::Barrier,
                                              roadside::Kind::Start};
        for (roadside::Kind kind : kinds) {
            SpanLog log;
            road::paintMark(log, row, kind, side, kWidth);
            TEST_ASSERT_TRUE(log.spans.size() > 0);
            for (const SpanLog::Span& span : log.spans) {
                TEST_ASSERT_TRUE(span.x >= 0);
                TEST_ASSERT_TRUE(span.x + span.w <= kWidth);
                TEST_ASSERT_TRUE(span.y >= 0);
                TEST_ASSERT_TRUE(span.y < kHeight);
                if (side < 0) {
                    TEST_ASSERT_TRUE(span.x + span.w <= row.left());
                } else {
                    TEST_ASSERT_TRUE(span.x >= row.right());
                }
            }
        }
    }
}

/// Rows of a board's white field: the banner is the only thing on the verge that
/// paints a white run wider than a post or a centre-line dash. The clouds share
/// the ink, so only rows below the horizon count.
std::vector<int> boardRows(const SpanLog& log, int horizon) {
    const palette::Rgb white = palette::rgb(palette::Role::CentreLine);
    std::vector<int> rows;
    for (const SpanLog::Span& span : log.spans) {
        if (span.y >= horizon && SpanLog::is(span.colour, white) && span.w >= 10) {
            rows.push_back(span.y);
        }
    }
    return rows;
}

/// Paints one frame at `zQ8` and reports the rows the board's field covers.
std::vector<int> boardRowsAt(const Circuit& circuit, std::uint32_t z) {
    const road::Projection projection = makeProjection();
    road::Camera camera;
    camera.zQ8 = z << 8;
    SpanLog log;
    road::paint(log, projection, circuit, camera, kWidth, kHeight);
    return boardRows(log, projection.horizon);
}

void test_a_board_is_shown_by_distance_and_never_by_accident(void) {
    // The board used to be shown whenever its segment fell anywhere in the walk,
    // and the walk reaches hundreds of segments into the distance: the banner
    // appeared half a lap early and came and went with the row quantisation.
    // Distance decides now, and the rule is contiguous -- no gap anywhere inside
    // the window, which is the flicker the driver sees.
    int shown = 0;
    bool gap = false;
    for (std::uint32_t distance = 0; distance <= road::kBoardMaxDistance + 8; ++distance) {
        if (road::boardVisible(distance)) {
            TEST_ASSERT_FALSE_MESSAGE(gap, "a board blinked out inside its window");
            ++shown;
        } else {
            gap = true;
        }
    }
    TEST_ASSERT_EQUAL_INT(static_cast<int>(road::kBoardMaxDistance) + 1, shown);
    TEST_ASSERT_FALSE(road::boardVisible(road::kBoardMaxDistance + 1));
}

void test_a_board_shrinks_in_whole_divisions_with_distance(void) {
    // Whole divisions only: the art is never resampled. The bands step down as
    // the board recedes and never back up.
    TEST_ASSERT_EQUAL_INT(1, road::boardDivideFor(0));
    TEST_ASSERT_EQUAL_INT(1, road::boardDivideFor(8));
    TEST_ASSERT_EQUAL_INT(2, road::boardDivideFor(9));
    TEST_ASSERT_EQUAL_INT(2, road::boardDivideFor(22));
    TEST_ASSERT_EQUAL_INT(4, road::boardDivideFor(23));
    TEST_ASSERT_EQUAL_INT(4, road::boardDivideFor(road::kBoardMaxDistance));

    int previous = 0;
    for (std::uint32_t distance = 0; distance <= road::kBoardMaxDistance; ++distance) {
        const int divide = road::boardDivideFor(distance);
        TEST_ASSERT_TRUE(divide >= previous);
        TEST_ASSERT_TRUE(divide == 1 || divide == 2 || divide == 4);
        previous = divide;
    }
}

void test_the_start_board_is_painted_near_the_line_and_not_far_away(void) {
    // The rule above is only worth anything if the painter honours it.
    static Segment gLapTable[128] = {};
    Circuit lap{gLapTable, 128, 30, 0};

    TEST_ASSERT_FALSE(boardRowsAt(lap, 128 - 4).empty());
    TEST_ASSERT_TRUE(boardRowsAt(lap, 128 - road::kBoardMaxDistance - 4).empty());
    // And nowhere else on the lap: the halfway point of a half-lap-repeated
    // table is the far side of the circuit, not a second line.
    TEST_ASSERT_TRUE(boardRowsAt(lap, 64 - 4).empty());
    TEST_ASSERT_TRUE(boardRowsAt(lap, 64).empty());
}

void test_the_start_board_arrives_when_the_lap_wraps(void) {
    // The line is not drawn once at boot: it is segment 0 of the table, so it
    // reaches the frame when the camera gets there. Two segments before the
    // wrap, the board must be at the bottom of the frame.
    static Segment gLapTable[128] = {};
    Circuit lap{gLapTable, 128, 30, 0};

    const road::Projection projection = makeProjection();
    road::Camera camera;
    camera.zQ8 = static_cast<std::uint32_t>(126) << 8;

    SpanLog log;
    road::paint(log, projection, lap, camera, kWidth, kHeight);

    const palette::Rgb board = palette::rgb(palette::Role::CentreLine);
    int boards = 0;
    for (const SpanLog::Span& span : log.spans) {
        if (!SpanLog::is(span.colour, board)) {
            continue;
        }
        // A board is wider than a post and sits outside the tarmac.
        const int rowIndex = span.y - projection.horizon;
        if (rowIndex <= 0 || rowIndex >= projection.rows || span.w < 4) {
            continue;
        }
        const int roadLeft = projection.centreX - projection.halfWidth(rowIndex);
        const int roadRight = projection.centreX + projection.halfWidth(rowIndex);
        if (span.x + span.w <= roadLeft || span.x >= roadRight) {
            ++boards;
        }
    }
    TEST_ASSERT_TRUE(boards > 0);
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_generated_circuits_close);
    RUN_TEST(test_segment_lookup_wraps_by_mask);
    RUN_TEST(test_projection_covers_the_band);
    RUN_TEST(test_straight_road_stays_centred);
    RUN_TEST(test_bend_follows_the_curve_sign);
    RUN_TEST(test_bend_grows_with_distance);
    RUN_TEST(test_the_eye_shears_the_near_rows_and_leaves_the_horizon);
    RUN_TEST(test_the_eye_follows_most_of_the_car_and_leaves_a_sliver_on_screen);
    RUN_TEST(test_the_car_keeps_its_edge_on_the_kerb_with_the_eye_shifted);
    RUN_TEST(test_car_column_follows_the_lateral_offset);
    RUN_TEST(test_every_circuit_stays_in_its_band);
    RUN_TEST(test_dashes_follow_the_segment_index);
    RUN_TEST(test_paint_covers_the_frame_and_never_escapes_it);
    RUN_TEST(test_a_rival_is_placed_on_the_road_s_centreline_and_at_its_lane);
    RUN_TEST(test_a_rival_farther_out_gets_a_smaller_tier);
    RUN_TEST(test_a_rival_beyond_the_projection_is_not_planned);
    RUN_TEST(test_rivals_are_planned_far_to_near);
    RUN_TEST(test_a_car_driving_away_shrinks_and_leaves_the_road);
    RUN_TEST(test_the_landscape_comes_from_the_circuit_s_own_tone);
    RUN_TEST(test_the_roadside_marks_follow_the_segment_table);
    RUN_TEST(test_every_mark_is_painted_on_its_verge_and_inside_the_frame);
    RUN_TEST(test_the_start_board_arrives_when_the_lap_wraps);
    RUN_TEST(test_a_board_is_shown_by_distance_and_never_by_accident);
    RUN_TEST(test_a_board_shrinks_in_whole_divisions_with_distance);
    RUN_TEST(test_the_start_board_is_painted_near_the_line_and_not_far_away);

    return UNITY_END();
}
