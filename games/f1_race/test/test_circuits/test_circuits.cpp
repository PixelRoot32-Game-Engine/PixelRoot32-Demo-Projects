/*
 * The circuits as data, tested without an engine and without a display.
 *
 * The ten tables are the whole geometry of the demo: the same 512 bytes draw the
 * asphalt in perspective, place the traffic and plot the minimap. So the two
 * things this suite refuses to take on trust are
 *
 *   - closure: a lap that does not return to its own start is not a lap, and the
 *     generator's half-plus-its-180-degree-copy construction is what makes that
 *     a property of the data rather than a hope; and
 *   - difference: ten circuits that walk into the same outline are one circuit
 *     with ten names, which is exactly what the rounded rectangles were. The
 *     outline is compared as a shape -- every cyclic shift and both winding
 *     directions -- so a table that moved its corner a few segments is still
 *     caught.
 *
 * Everything else here is a contract the rest of the demo relies on: a power of
 * two so the mask works, int8 curvature so a corner can be steered, a clock and
 * a traffic column that tighten with the index, and a start line the band can
 * point at without a second copy of the circuit.
 */
#include <cmath>
#include <cstdint>

#include <unity.h>

#include "game/rules/Circuit.h"
#include "game/rules/Minimap.h"
#include "generated/circuits.h"

namespace {

using namespace f1;

/// Segments in every lap the demo ships.
constexpr int kLap = 512;

/// Segments in one half of a lap: the unit the generator repeats.
constexpr int kHalfLap = kLap / 2;

/// Turn units a half lap has to turn for the composite to close on a full circle.
constexpr std::int32_t kHalfTurn = kLapTurnUnits / 2;

constexpr double kPi = 3.14159265358979323846;

/**
 * @brief Floor for "these two outlines read as different shapes".
 *
 * The distance below is the mean `|dx| + |dy|` between two normalised outlines,
 * minimised over every cyclic shift and both directions, so it does not care
 * where the lap starts or which way it runs. The rounded rectangles this demo
 * used to ship scored **1.0** on their closest pair -- five pairs under 1.8 --
 * while the ten profiles below keep a floor above 12. A duplicated family with
 * a corner nudged a few segments lands under 6, so 10 is the line a new profile
 * has to beat twice to be the same shape again.
 */
constexpr double kDistinct = 10.0;

/// One lap integrated the way the car drives it: heading first, then a step.
struct Walk {
    double x;
    double y;
    double heading;
};

Walk walkLap(const Circuit& circuit) {
    Walk walk{0.0, 0.0, 0.0};
    for (int i = 0; i < circuit.count; ++i) {
        walk.heading += static_cast<double>(circuit.segments[i].curve) * 2.0 * kPi / kLapTurnUnits;
        walk.x += std::cos(walk.heading) * static_cast<double>(kSegmentLength);
        walk.y += std::sin(walk.heading) * static_cast<double>(kSegmentLength);
    }
    return walk;
}

minimap::Shape buildShape(const Circuit& circuit) {
    minimap::Shape shape{};
    minimap::build(circuit, shape);
    return shape;
}

/// Mean gap between two outlines, the best of every shift and both directions.
double outlineGap(const minimap::Shape& a, const minimap::Shape& b) {
    double best = 1e9;
    for (int reversal = 0; reversal < 2; ++reversal) {
        for (int shift = 0; shift < minimap::kPoints; ++shift) {
            double total = 0.0;
            for (int i = 0; i < minimap::kPoints; ++i) {
                int point = (i + shift) % minimap::kPoints;
                if (reversal != 0) {
                    point = minimap::kPoints - 1 - point;
                }
                total += std::abs(a.x[i] - b.x[point]) + std::abs(a.y[i] - b.y[point]);
            }
            const double gap = total / (2.0 * minimap::kPoints);
            best = gap < best ? gap : best;
        }
    }
    return best;
}

} // namespace

void setUp(void) {}
void tearDown(void) {}

void test_every_lap_is_half_a_profile_and_its_half_turn_copy(void) {
    // Given the shipped tables,
    for (int c = 0; c < circuits::kCount; ++c) {
        const Circuit& circuit = circuits::kCircuits[c];

        // Then the lap is exactly two halves, each of which turns half a circle,
        // and the second half is the first one again. That is the construction
        // the generator closes position with: heading closes because the halves
        // turn half a circle each, and displacement closes because the second
        // half is the first half seen from the other side of the lap.
        TEST_ASSERT_EQUAL_INT(kLap, static_cast<int>(circuit.count));

        std::int32_t halfTurn = 0;
        for (int i = 0; i < kHalfLap; ++i) {
            halfTurn += circuit.segments[i].curve;
        }
        TEST_ASSERT_EQUAL_INT32(kHalfTurn, halfTurn < 0 ? -halfTurn : halfTurn);

        for (int i = 0; i < kHalfLap; ++i) {
            TEST_ASSERT_EQUAL_INT8(circuit.segments[i].curve,
                                   circuit.segments[i + kHalfLap].curve);
        }
    }
}

void test_every_lap_closes_on_its_heading_and_on_its_start(void) {
    for (int c = 0; c < circuits::kCount; ++c) {
        const Circuit& circuit = circuits::kCircuits[c];

        // The heading is a sum, so it closes exactly: a full circle clockwise or
        // anticlockwise, which is the same loop driven the other way.
        std::int32_t total = 0;
        for (int i = 0; i < circuit.count; ++i) {
            total += circuit.segments[i].curve;
        }
        TEST_ASSERT_EQUAL_INT32(kLapTurnUnits, total < 0 ? -total : total);

        // And the position closes to the last bit of the doubles: half a lap of
        // straights and arcs that cancels exactly in the arithmetic.
        const Walk walk = walkLap(circuit);
        TEST_ASSERT_TRUE_MESSAGE(std::fabs(walk.x) < 1e-6, "the lap returns off its start in x");
        TEST_ASSERT_TRUE_MESSAGE(std::fabs(walk.y) < 1e-6, "the lap returns off its start in y");
        TEST_ASSERT_TRUE(std::fabs(std::fabs(walk.heading) - 2.0 * kPi) < 1e-9);
    }
}

void test_every_segment_fits_an_int8_and_no_hill_is_written_yet(void) {
    for (int c = 0; c < circuits::kCount; ++c) {
        const Circuit& circuit = circuits::kCircuits[c];
        std::int32_t turning = 0;
        for (int i = 0; i < circuit.count; ++i) {
            const std::int8_t curve = circuit.segments[i].curve;
            // The table is int8, so a corner is a run of segments and never one
            // number the car could not steer through.
            TEST_ASSERT_TRUE(curve >= -127 && curve <= 127);
            if (curve != 0) {
                ++turning;
            }
            TEST_ASSERT_EQUAL_INT8(0, circuit.segments[i].hill);
        }
        TEST_ASSERT_TRUE(turning > 0);
        // A table that is a power of two wraps with a mask, not a modulo.
        TEST_ASSERT_EQUAL_UINT16(0, static_cast<std::uint16_t>(circuit.count & (circuit.count - 1)));
    }
}

void test_the_clock_and_the_traffic_tighten_with_the_index(void) {
    // A later circuit that is easier is a table mistake, and every rival has to
    // fit the fixed field.
    TEST_ASSERT_EQUAL_INT(10, circuits::kCount);
    for (int c = 0; c < circuits::kCount; ++c) {
        const Circuit& circuit = circuits::kCircuits[c];
        TEST_ASSERT_TRUE(circuit.lapTime > 0);
        TEST_ASSERT_TRUE(circuit.traffic > 0);
        TEST_ASSERT_TRUE(circuit.traffic <= 6);
        if (c > 0) {
            TEST_ASSERT_TRUE(circuit.lapTime <= circuits::kCircuits[c - 1].lapTime);
            TEST_ASSERT_TRUE(circuit.traffic >= circuits::kCircuits[c - 1].traffic);
        }
    }
}

void test_the_ten_tables_are_ten_different_roads(void) {
    for (int a = 0; a < circuits::kCount; ++a) {
        for (int b = a + 1; b < circuits::kCount; ++b) {
            const Circuit& left = circuits::kCircuits[a];
            const Circuit& right = circuits::kCircuits[b];
            TEST_ASSERT_EQUAL_UINT16(left.count, right.count);
            bool same = true;
            for (int i = 0; i < left.count && same; ++i) {
                same = left.segments[i].curve == right.segments[i].curve;
            }
            TEST_ASSERT_TRUE_MESSAGE(!same, "two circuits share a curvature profile");
        }
    }
}

void test_the_ten_outlines_read_as_ten_different_shapes(void) {
    // Given every circuit built as the band builds it,
    minimap::Shape shapes[circuits::kCount];
    for (int c = 0; c < circuits::kCount; ++c) {
        minimap::build(circuits::kCircuits[c], shapes[c]);
    }

    // Then no two of them are the same loop. The distance is the outline's own,
    // so it cannot be satisfied by moving a corner along the lap: the comparison
    // already tries every starting point and both directions.
    for (int a = 0; a < circuits::kCount; ++a) {
        for (int b = a + 1; b < circuits::kCount; ++b) {
            const double gap = outlineGap(shapes[a], shapes[b]);
            TEST_ASSERT_TRUE_MESSAGE(gap >= kDistinct,
                                     "two circuits walk into the same outline");
        }
    }
}

void test_the_start_line_is_the_first_sample_and_it_never_moves(void) {
    TEST_ASSERT_EQUAL_INT(0, minimap::kStartIndex);
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(kStartSegment));

    for (int c = 0; c < circuits::kCount; ++c) {
        const Circuit& circuit = circuits::kCircuits[c];

        // Built twice, the outline and the marker are the same: the map is a
        // function of the table, not of anything the scene carries between laps.
        const minimap::Shape first = buildShape(circuit);
        const minimap::Shape second = buildShape(circuit);
        const minimap::StartMarker marker = minimap::startMarker(first);
        for (int i = 0; i < minimap::kPoints; ++i) {
            TEST_ASSERT_EQUAL_INT8(first.x[i], second.x[i]);
            TEST_ASSERT_EQUAL_INT8(first.y[i], second.y[i]);
        }

        // And the line is point 0 of the outline, because the walk samples lap
        // index 0 before it steps.
        TEST_ASSERT_EQUAL_INT(minimap::kStartIndex, minimap::indexAt(circuit, 0));
        TEST_ASSERT_EQUAL_INT(first.x[minimap::kStartIndex], marker.x);
        TEST_ASSERT_EQUAL_INT(first.y[minimap::kStartIndex], marker.y);

        // The marker also carries the way the lap runs, so the band can lay a
        // line across the road instead of guessing a direction.
        const int next = (minimap::kStartIndex + 1) % minimap::kPoints;
        TEST_ASSERT_EQUAL_INT(first.x[next] - first.x[minimap::kStartIndex], marker.dx);
        TEST_ASSERT_EQUAL_INT(first.y[next] - first.y[minimap::kStartIndex], marker.dy);
        TEST_ASSERT_TRUE(marker.dx != 0 || marker.dy != 0);
    }
}

void test_every_outline_lands_in_the_map_box_with_its_aspect_kept(void) {
    for (int c = 0; c < circuits::kCount; ++c) {
        const minimap::Shape shape = buildShape(circuits::kCircuits[c]);

        int minX = shape.x[0];
        int maxX = shape.x[0];
        int minY = shape.y[0];
        int maxY = shape.y[0];
        for (int i = 1; i < minimap::kPoints; ++i) {
            minX = shape.x[i] < minX ? shape.x[i] : minX;
            maxX = shape.x[i] > maxX ? shape.x[i] : maxX;
            minY = shape.y[i] < minY ? shape.y[i] : minY;
            maxY = shape.y[i] > maxY ? shape.y[i] : maxY;
        }

        // Inside the -100..100 box on both axes, and filling it on the long one.
        TEST_ASSERT_TRUE(minX >= -minimap::kScale && maxX <= minimap::kScale);
        TEST_ASSERT_TRUE(minY >= -minimap::kScale && maxY <= minimap::kScale);
        TEST_ASSERT_TRUE(maxX - minX <= 2 * minimap::kScale);
        TEST_ASSERT_TRUE(maxX - minX >= minimap::kScale);
        // A loop taller than it is wide is laid down, so the band always reads a
        // map and never a bar.
        TEST_ASSERT_TRUE(maxX - minX >= maxY - minY);
    }
}

void test_a_lap_that_turns_one_way_still_draws_a_closed_round_map(void) {
    // The preserve case. Every table the demo used to ship turned one way, so
    // the unsigned curvature summed to exactly a full circle and the heading
    // could be divided by either total. This profile is that family at its
    // plainest -- one even circle -- and the outline has to be the same round
    // loop it always was: both axes scaled by one divisor, and the walk coming
    // back to its first point.
    static Segment circle[kLap];
    for (int i = 0; i < kLap; ++i) {
        circle[i].curve = static_cast<std::int8_t>(kLapTurnUnits / kLap);
        circle[i].hill = 0;
    }
    Circuit round{circle, kLap, 41, 3, palette::Tone::Green};
    const minimap::Shape shape = buildShape(round);

    int minX = shape.x[0];
    int maxX = shape.x[0];
    int minY = shape.y[0];
    int maxY = shape.y[0];
    int longest = 0;
    for (int i = 0; i < minimap::kPoints; ++i) {
        minX = shape.x[i] < minX ? shape.x[i] : minX;
        maxX = shape.x[i] > maxX ? shape.x[i] : maxX;
        minY = shape.y[i] < minY ? shape.y[i] : minY;
        maxY = shape.y[i] > maxY ? shape.y[i] : maxY;
        const int next = (i + 1) % minimap::kPoints;
        const int dx = shape.x[next] - shape.x[i];
        const int dy = shape.y[next] - shape.y[i];
        longest = dx * dx + dy * dy > longest ? dx * dx + dy * dy : longest;
    }

    // A circle stays a circle: stretched to fill the box it would come out a
    // square, and every outline built the same way with it.
    TEST_ASSERT_INT_WITHIN(4, maxX - minX, maxY - minY);
    TEST_ASSERT_TRUE(minX >= -minimap::kScale && maxX <= minimap::kScale);
    TEST_ASSERT_TRUE(minY >= -minimap::kScale && maxY <= minimap::kScale);
    // And it still closes: the heading is the lap's own circle, so the last
    // sample is one step short of the first and no further.
    const int dx = shape.x[0] - shape.x[minimap::kPoints - 1];
    const int dy = shape.y[0] - shape.y[minimap::kPoints - 1];
    TEST_ASSERT_TRUE(dx * dx + dy * dy <= longest);
}

void test_every_outline_closes_on_its_first_point(void) {
    for (int c = 0; c < circuits::kCount; ++c) {
        const minimap::Shape shape = buildShape(circuits::kCircuits[c]);

        // The last sample is one step short of the start line, so the seam is the
        // same size as any other step. An outline that does not meet is the most
        // useful thing a minimap can say about a table that stopped closing, and
        // it is what the walk shows when the heading is not the lap's own.
        int longest = 0;
        for (int i = 0; i < minimap::kPoints; ++i) {
            const int next = (i + 1) % minimap::kPoints;
            const int dx = shape.x[next] - shape.x[i];
            const int dy = shape.y[next] - shape.y[i];
            const int step = dx * dx + dy * dy;
            longest = step > longest ? step : longest;
        }
        const int dx = shape.x[0] - shape.x[minimap::kPoints - 1];
        const int dy = shape.y[0] - shape.y[minimap::kPoints - 1];
        const int seam = dx * dx + dy * dy;
        TEST_ASSERT_TRUE_MESSAGE(seam <= longest, "the outline does not meet at the start line");
        // And no step is so long that the band's line would cut the box corner
        // to corner.
        TEST_ASSERT_TRUE(longest <= 11 * 11);
    }
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_every_lap_is_half_a_profile_and_its_half_turn_copy);
    RUN_TEST(test_every_lap_closes_on_its_heading_and_on_its_start);
    RUN_TEST(test_every_segment_fits_an_int8_and_no_hill_is_written_yet);
    RUN_TEST(test_the_clock_and_the_traffic_tighten_with_the_index);
    RUN_TEST(test_the_ten_tables_are_ten_different_roads);
    RUN_TEST(test_the_ten_outlines_read_as_ten_different_shapes);
    RUN_TEST(test_the_start_line_is_the_first_sample_and_it_never_moves);
    RUN_TEST(test_every_outline_lands_in_the_map_box_with_its_aspect_kept);
    RUN_TEST(test_a_lap_that_turns_one_way_still_draws_a_closed_round_map);
    RUN_TEST(test_every_outline_closes_on_its_first_point);

    return UNITY_END();
}
