/*
 * The rules of the car and the clock, and the HUD's arithmetic -- none of which
 * needs a road to be wrong.
 *
 * F3 adds three things that can only be seen by playing: how the two gears feel,
 * whether the clock and the laps agree about when a circuit is over, and whether
 * the HUD's columns collide. The first two are plain integer rules, so they run
 * here frame by frame in microseconds; the third is checked at compile time in
 * `HudLayout.h`, and re-checked here so a regression shows up in the suite's
 * output rather than only in a build log.
 */
#include <cstdint>
#include <string>
#include <vector>

#include <unity.h>

#include "game/render/HudLayout.h"
#include "game/render/HudPainter.h"
#include "game/render/TitlePainter.h"
#include "game/rules/Circuit.h"
#include "game/rules/Gears.h"
#include "game/rules/Levels.h"
#include "game/rules/Minimap.h"
#include "game/rules/Palette.h"
#include "game/rules/Race.h"
#include "game/rules/RivalTiers.h"
#include "game/rules/Traffic.h"
#include "generated/car.h"
#include "generated/circuits.h"
#include "generated/rivals.h"

namespace {

using namespace f1;

constexpr std::int32_t kFrameMs = 16;

/// Frames of full throttle until the HUD would read `targetKmh`, from a standing
/// start in `gear`. -1 if the gear cannot get there at all.
int framesToReach(Gear gear, int targetKmh) {
    GearBox box;
    if (gear == Gear::High) {
        Driving up;
        up.shiftUp = true;
        box.step(up, kFrameMs);
        box.step(Driving{}, kFrameMs);   // release: the edge has been consumed
    }

    Driving pedal;
    pedal.throttle = true;
    for (int frames = 1; frames <= 5000; ++frames) {
        box.step(pedal, kFrameMs);
        if (box.kmh() >= targetKmh) {
            return frames;
        }
    }
    return -1;
}

/// A four-segment circuit: enough for the race rules, which never look at the
/// curvature at all.
Segment gSegments[4] = {};
Circuit gCircuit{gSegments, 4, 30, 0};

// --- The gearbox -------------------------------------------------------------

void test_low_pulls_harder_than_high(void) {
    const int low = framesToReach(Gear::Low, 100);
    const int high = framesToReach(Gear::High, 100);

    TEST_ASSERT_TRUE(low > 0);
    TEST_ASSERT_TRUE(high > 0);
    // Half the pull in HI is the whole reason to shift down for a corner, so
    // this ordering is the feature, not an accident of the numbers.
    TEST_ASSERT_TRUE(low < high);
}

void test_low_holds_its_ceiling(void) {
    GearBox box;
    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 3000; ++i) {
        box.step(pedal, kFrameMs);
    }

    TEST_ASSERT_EQUAL_INT(GearBox::kLowTopQ8, box.speedQ8());
    TEST_ASSERT_EQUAL_INT(135, box.kmh());
    TEST_ASSERT_EQUAL_INT(100 * GearBox::kLowTopQ8 / GearBox::kHighTopQ8, box.percentOfTop());
}

void test_high_is_the_only_way_past_low(void) {
    GearBox box;
    Driving up;
    up.shiftUp = true;
    box.step(up, kFrameMs);
    TEST_ASSERT_TRUE(box.gear() == Gear::High);

    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 3000; ++i) {
        box.step(pedal, kFrameMs);
    }

    TEST_ASSERT_EQUAL_INT(GearBox::kHighTopQ8, box.speedQ8());
    TEST_ASSERT_EQUAL_INT(300, box.kmh());
    TEST_ASSERT_TRUE(box.speedQ8() > GearBox::kLowTopQ8);
    TEST_ASSERT_EQUAL_INT(100, box.percentOfTop());
}

void test_downshift_drops_to_the_low_ceiling(void) {
    GearBox box;
    Driving up;
    up.shiftUp = true;
    box.step(up, kFrameMs);

    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 3000; ++i) {
        box.step(pedal, kFrameMs);
    }
    TEST_ASSERT_EQUAL_INT(GearBox::kHighTopQ8, box.speedQ8());

    Driving down;
    down.throttle = true;
    down.shiftDown = true;
    box.step(down, kFrameMs);

    TEST_ASSERT_TRUE(box.gear() == Gear::Low);
    TEST_ASSERT_EQUAL_INT(GearBox::kLowTopQ8, box.speedQ8());
}

void test_held_shift_fires_once(void) {
    GearBox box;

    // Holding the button is one shift, however many frames it is held.
    Driving up;
    up.shiftUp = true;
    box.step(up, kFrameMs);
    TEST_ASSERT_TRUE(box.gear() == Gear::High);
    for (int i = 0; i < 10; ++i) {
        box.step(up, kFrameMs);
    }
    TEST_ASSERT_TRUE(box.gear() == Gear::High);

    // Adding the other button while the first is still held: one shift down,
    // then the box settles instead of oscillating between the gears.
    Driving both;
    both.shiftUp = true;
    both.shiftDown = true;
    box.step(both, kFrameMs);
    TEST_ASSERT_TRUE(box.gear() == Gear::Low);
    for (int i = 0; i < 10; ++i) {
        box.step(both, kFrameMs);
    }
    TEST_ASSERT_TRUE(box.gear() == Gear::Low);

    // Releasing is what arms the button again.
    Driving downOnly;
    downOnly.shiftDown = true;
    box.step(downOnly, kFrameMs);
    box.step(Driving{}, kFrameMs);
    box.step(up, kFrameMs);
    TEST_ASSERT_TRUE(box.gear() == Gear::High);
}

void test_brake_stops_and_never_reverses(void) {
    GearBox box;
    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 600; ++i) {
        box.step(pedal, kFrameMs);
    }
    TEST_ASSERT_TRUE(box.speedQ8() > 0);

    Driving brake;
    brake.brake = true;
    for (int i = 0; i < 2000; ++i) {
        box.step(brake, kFrameMs);
    }
    TEST_ASSERT_EQUAL_INT(0, box.speedQ8());
}

void test_acceleration_does_not_depend_on_the_frame_rate(void) {
    // The same second of throttle at 60 and at 120 fps has to move the car the
    // same distance: the rules integrate against dt, and a pedal held for one
    // frame must not be the only frame that counts.
    GearBox slow;
    GearBox fast;
    Driving pedal;
    pedal.throttle = true;

    for (int frame = 0; frame < 60; ++frame) {
        slow.step(pedal, 16);
    }
    for (int frame = 0; frame < 120; ++frame) {
        fast.step(pedal, 8);
    }

    const int difference = slow.speedQ8() - fast.speedQ8();
    TEST_ASSERT_TRUE(difference <= 64 && difference >= -64);
    TEST_ASSERT_TRUE(slow.kmh() > 0);
}

void test_coasting_slows_down(void) {
    GearBox box;
    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 600; ++i) {
        box.step(pedal, kFrameMs);
    }
    const std::int32_t fast = box.speedQ8();

    for (int i = 0; i < 60; ++i) {
        box.step(Driving{}, kFrameMs);
    }
    TEST_ASSERT_TRUE(box.speedQ8() < fast);
    // Drag is gentle: a second of coasting must not stop the car dead.
    TEST_ASSERT_TRUE(box.speedQ8() > 0);
}

void test_halt_keeps_the_gear(void) {
    GearBox box;
    Driving up;
    up.shiftUp = true;
    box.step(up, kFrameMs);
    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 600; ++i) {
        box.step(pedal, kFrameMs);
    }

    box.halt();
    TEST_ASSERT_EQUAL_INT(0, box.speedQ8());
    TEST_ASSERT_TRUE(box.gear() == Gear::High);
}

void test_reset_returns_to_a_standing_start(void) {
    GearBox box;
    Driving up;
    up.shiftUp = true;
    box.step(up, kFrameMs);
    box.step(Driving{}, kFrameMs);

    box.reset();
    TEST_ASSERT_TRUE(box.gear() == Gear::Low);
    TEST_ASSERT_EQUAL_INT(0, box.speedQ8());
}

// --- The clock, the laps and the score ---------------------------------------

void test_start_uses_the_circuits_clock(void) {
    Race race;
    race.start(gCircuit);

    TEST_ASSERT_EQUAL_INT(30000, race.timeLeftMs);
    TEST_ASSERT_EQUAL_INT(30, race.secondsLeft());
    TEST_ASSERT_EQUAL_INT(1, race.lap);
    TEST_ASSERT_EQUAL_INT(0, race.score());
    TEST_ASSERT_TRUE(race.state == RaceState::Running);
}

void test_advance_banks_distance_and_clock(void) {
    Race race;
    race.start(gCircuit);

    race.advance(kFrameMs, 73);
    TEST_ASSERT_EQUAL_INT(30000 - kFrameMs, race.timeLeftMs);
    TEST_ASSERT_TRUE(race.score() > 0);

    const std::uint32_t earned = race.score();
    race.advance(kFrameMs, 73);
    TEST_ASSERT_TRUE(race.score() > earned);
}

void test_first_lap_refills_the_clock(void) {
    Race race;
    race.start(gCircuit);
    for (int i = 0; i < 60; ++i) {
        race.advance(kFrameMs, 73);
    }
    TEST_ASSERT_TRUE(race.timeLeftMs < 30000);

    race.crossLine(gCircuit);
    TEST_ASSERT_EQUAL_INT(2, race.lap);
    TEST_ASSERT_EQUAL_INT(30000, race.timeLeftMs);
    TEST_ASSERT_TRUE(race.state == RaceState::Running);
}

void test_second_lap_finishes_the_circuit(void) {
    Race race;
    race.start(gCircuit);
    race.crossLine(gCircuit);
    TEST_ASSERT_TRUE(race.state == RaceState::Running);

    race.crossLine(gCircuit);
    TEST_ASSERT_TRUE(race.state == RaceState::Finished);
    TEST_ASSERT_EQUAL_INT(2, race.lap);
}

void test_finished_race_freezes_clock_and_score(void) {
    Race race;
    race.start(gCircuit);
    race.crossLine(gCircuit);
    race.crossLine(gCircuit);
    const std::int32_t frozenClock = race.timeLeftMs;
    const std::uint32_t frozenScore = race.score();

    for (int i = 0; i < 120; ++i) {
        race.advance(kFrameMs, 73);
    }
    TEST_ASSERT_EQUAL_INT(frozenClock, race.timeLeftMs);
    TEST_ASSERT_EQUAL_INT(frozenScore, race.score());
}

void test_timeout_stops_the_race(void) {
    Race race;
    race.start(gCircuit);
    race.advance(30000, 0);

    TEST_ASSERT_TRUE(race.state == RaceState::TimedOut);
    TEST_ASSERT_EQUAL_INT(0, race.timeLeftMs);
    TEST_ASSERT_EQUAL_INT(0, race.secondsLeft());

    // A dead clock cannot be crossed into a new lap.
    race.crossLine(gCircuit);
    TEST_ASSERT_EQUAL_INT(1, race.lap);
    TEST_ASSERT_TRUE(race.state == RaceState::TimedOut);
}

void test_seconds_left_rounds_up(void) {
    Race race;
    race.start(gCircuit);

    race.timeLeftMs = 1;
    TEST_ASSERT_EQUAL_INT(1, race.secondsLeft());
    race.timeLeftMs = 999;
    TEST_ASSERT_EQUAL_INT(1, race.secondsLeft());
    race.timeLeftMs = 1000;
    TEST_ASSERT_EQUAL_INT(1, race.secondsLeft());
    race.timeLeftMs = 1001;
    TEST_ASSERT_EQUAL_INT(2, race.secondsLeft());
}

void test_every_generated_circuit_has_a_startable_clock(void) {
    // A lap time of zero would start the race already dead, and the generator is
    // the only thing that can get that wrong.
    for (int c = 0; c < circuits::kCount; ++c) {
        Race race;
        race.start(circuits::kCircuits[c]);
        TEST_ASSERT_TRUE(race.timeLeftMs > 0);
        TEST_ASSERT_TRUE(race.state == RaceState::Running);

        // And it has to be beatable at the top speed in the top gear: a lap at
        // HI's 20 segments per second is the fastest anyone could run it.
        const int fastestLapMs = circuits::kCircuits[c].count * 1000 / 20;
        TEST_ASSERT_TRUE(race.timeLeftMs > fastestLapMs);
    }
}

// --- Recording what a painter draws ------------------------------------------
//
// The band and the title screen are both templates over a surface with `rect`
// and `text`, so the suite can assert what the panel would receive without a
// panel. One recorder serves both.

/// A surface that records commands instead of pixels.
struct RecordingTarget {
    struct Rect {
        int x, y, w, h;
        hud::Ink ink;
    };
    struct Text {
        int x, y;
        std::string text;
        int scale;
        hud::Ink ink;
    };
    struct Line {
        int x0, y0, x1, y1;
        hud::Ink ink;
    };

    std::vector<Rect> rects;
    std::vector<Text> texts;
    std::vector<Line> lines;

    void rect(int x, int y, int w, int h, hud::Ink ink) { rects.push_back({x, y, w, h, ink}); }
    void text(const char* value, int x, int y, int scale, hud::Ink ink) {
        texts.push_back({x, y, value, scale, ink});
    }
    void line(int x0, int y0, int x1, int y1, hud::Ink ink) {
        lines.push_back({x0, y0, x1, y1, ink});
    }
};

/// A real circuit's outline, as the band receives it: built once per circuit by
/// the scene, and here by the test that checks what the band draws with it.
/// `gCircuit` is a four-segment stub with no turning, so the map has to come
/// from the table the game actually runs.
minimap::Shape mapShape() {
    minimap::Shape shape{};
    minimap::build(circuits::kCircuits[0], shape);
    return shape;
}

int findText(const RecordingTarget& target, const char* value) {
    for (std::size_t i = 0; i < target.texts.size(); ++i) {
        if (target.texts[i].text == value) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

/// The first rectangle drawn at a position, or nullptr: the band places several
/// things on the same row, so a position is the unambiguous key.
const RecordingTarget::Rect* findRect(const RecordingTarget& target, int x, int y) {
    for (const RecordingTarget::Rect& rect : target.rects) {
        if (rect.x == x && rect.y == y) {
            return &rect;
        }
    }
    return nullptr;
}

// --- The levels and the circuits behind them ---------------------------------

void test_the_three_levels_run_five_circuits_each_and_overlap(void) {
    TEST_ASSERT_EQUAL_INT(3, levels::kLevelCount);

    for (int i = 0; i < levels::kLevelCount; ++i) {
        const levels::Level& level = levels::kLevels[i];
        TEST_ASSERT_EQUAL_INT(5, static_cast<int>(level.count));
        // Every circuit a level names has to exist.
        TEST_ASSERT_TRUE(static_cast<int>(level.first) + level.count <= circuits::kCount);
        TEST_ASSERT_EQUAL_INT(level.first, static_cast<int>(levels::circuitIndex(level, 0)));
        TEST_ASSERT_EQUAL_INT(levels::last(level),
                              static_cast<int>(levels::circuitIndex(level, level.count - 1)));
    }

    // 1-5, 3-7 and 6-10, which is the manual's structure printed 1-based.
    TEST_ASSERT_EQUAL_INT(1, levels::kLevels[0].first + 1);
    TEST_ASSERT_EQUAL_INT(5, levels::last(levels::kLevels[0]) + 1);
    TEST_ASSERT_EQUAL_INT(3, levels::kLevels[1].first + 1);
    TEST_ASSERT_EQUAL_INT(7, levels::last(levels::kLevels[1]) + 1);
    TEST_ASSERT_EQUAL_INT(6, levels::kLevels[2].first + 1);
    TEST_ASSERT_EQUAL_INT(10, levels::last(levels::kLevels[2]) + 1);

    int inTwoLevels = 0;
    for (int circuit = 0; circuit < circuits::kCount; ++circuit) {
        int in = 0;
        for (const levels::Level& level : levels::kLevels) {
            if (levels::contains(level, static_cast<std::uint8_t>(circuit))) {
                ++in;
            }
        }
        TEST_ASSERT_TRUE_MESSAGE(in >= 1, "every circuit has to be reachable from some level");
        if (in == 2) {
            ++inTwoLevels;
        }
    }
    // 3, 4, 5 and 6, 7: the overlap is five circuits, two levels each.
    TEST_ASSERT_EQUAL_INT(5, inTwoLevels);
}

void test_a_circuit_s_slot_inside_a_level_is_where_the_race_starts_from(void) {
    const levels::Level& second = levels::kLevels[1];

    TEST_ASSERT_TRUE(levels::contains(second, 2));    // circuit 3 opens level 2
    TEST_ASSERT_EQUAL_INT(0, levels::slotOf(second, 2));
    TEST_ASSERT_EQUAL_INT(4, levels::slotOf(second, 6));   // and 7 closes it
    TEST_ASSERT_EQUAL_INT(-1, levels::slotOf(second, 1));  // circuit 2 is behind it
    TEST_ASSERT_EQUAL_INT(-1, levels::slotOf(second, 7));
}

void test_the_ten_circuits_are_ten_different_roads(void) {
    TEST_ASSERT_EQUAL_INT(10, circuits::kCount);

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

void test_the_clock_and_the_traffic_tighten_with_the_circuit_index(void) {
    // Difficulty is the table's job: later circuits give less time and more
    // traffic, and the field is fixed at six, so the count has to fit it.
    for (int c = 0; c < circuits::kCount; ++c) {
        const Circuit& circuit = circuits::kCircuits[c];
        TEST_ASSERT_TRUE(circuit.traffic > 0);
        TEST_ASSERT_TRUE(circuit.traffic <= Traffic::kMax);
        if (c > 0) {
            TEST_ASSERT_TRUE(circuit.lapTime <= circuits::kCircuits[c - 1].lapTime);
            TEST_ASSERT_TRUE(circuit.traffic >= circuits::kCircuits[c - 1].traffic);
        }
    }
}

// --- The title screen --------------------------------------------------------

void test_the_title_names_the_three_levels_and_fits_the_narrow_frame(void) {
    RecordingTarget target;
    const levels::Level& chosen = levels::kLevels[0];
    title::paint(target, hud::kNarrowestWidth, 240, 0, chosen.first, levels::last(chosen));

    TEST_ASSERT_TRUE(findText(target, "F-1") >= 0);
    TEST_ASSERT_TRUE(findText(target, "RACE") >= 0);
    TEST_ASSERT_TRUE(findText(target, "SKILL LEVEL") >= 0);
    TEST_ASSERT_TRUE(findText(target, "LEVEL 1") >= 0);
    TEST_ASSERT_TRUE(findText(target, "LEVEL 2") >= 0);
    TEST_ASSERT_TRUE(findText(target, "LEVEL 3") >= 0);
    TEST_ASSERT_TRUE(findText(target, "CIRCUITS 1-5") >= 0);
    TEST_ASSERT_TRUE(findText(target, "A START") >= 0);

    // Nothing may leave a 240x240 frame, and the screen has to be cleared first
    // or the title would be drawn over whatever was last on the panel.
    TEST_ASSERT_TRUE(!target.rects.empty());
    TEST_ASSERT_EQUAL_INT(0, target.rects[0].x);
    TEST_ASSERT_EQUAL_INT(0, target.rects[0].y);
    TEST_ASSERT_EQUAL_INT(hud::kNarrowestWidth, target.rects[0].w);
    TEST_ASSERT_EQUAL_INT(240, target.rects[0].h);

    for (const RecordingTarget::Rect& rect : target.rects) {
        TEST_ASSERT_TRUE(rect.x >= 0);
        TEST_ASSERT_TRUE(rect.y >= 0);
        TEST_ASSERT_TRUE(rect.x + rect.w <= hud::kNarrowestWidth);
        TEST_ASSERT_TRUE(rect.y + rect.h <= 240);
    }
    for (const RecordingTarget::Text& text : target.texts) {
        const int cells = static_cast<int>(text.text.size());
        TEST_ASSERT_TRUE(text.x >= 0);
        TEST_ASSERT_TRUE(text.x + hud::cellWidth(cells, text.scale) <= hud::kNarrowestWidth);
        TEST_ASSERT_TRUE(text.y + hud::kGlyphHeight * text.scale <= 240);
    }
}

void test_the_title_marks_the_selected_level_and_prints_its_range(void) {
    RecordingTarget target;
    const levels::Level& chosen = levels::kLevels[2];
    title::paint(target, 320, 240, 2, chosen.first, levels::last(chosen));

    TEST_ASSERT_TRUE(findText(target, "CIRCUITS 6-10") >= 0);

    // One accent among the level lines -- the selected one -- and the other two
    // are grey. The count is over the level lines only: the TOP line is a
    // session readout in the same accent, and it is not a level.
    int accents = 0;
    for (const RecordingTarget::Text& text : target.texts) {
        if (text.ink == hud::Ink::Accent && text.text.rfind("LEVEL ", 0) == 0) {
            ++accents;
        }
    }
    TEST_ASSERT_EQUAL_INT(1, accents);

    const int line = findText(target, "LEVEL 3");
    TEST_ASSERT_TRUE(line >= 0);
    TEST_ASSERT_TRUE(target.texts[line].ink == hud::Ink::Accent);

    // The cursor is a square to the left of that line, not a glyph.
    int cursorX = -1;
    for (const RecordingTarget::Rect& rect : target.rects) {
        if (rect.ink == hud::Ink::Accent && rect.w == title::kCursor) {
            cursorX = rect.x;
        }
    }
    TEST_ASSERT_TRUE(cursorX >= 0);
    TEST_ASSERT_TRUE(cursorX < target.texts[line].x);
}

// --- The minimap -------------------------------------------------------------

void test_the_minimap_walks_the_circuit_into_a_landscape_box(void) {
    minimap::Shape shape{};
    minimap::build(circuits::kCircuits[0], shape);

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

    // Inside its box on both axes, and filling it on the long one -- a loop
    // drawn at half the map's size would be a map of nothing.
    TEST_ASSERT_TRUE(minX <= 0 && maxX >= 0);
    TEST_ASSERT_TRUE(minY <= 0 && maxY >= 0);
    TEST_ASSERT_TRUE(maxX - minX <= 2 * minimap::kScale);
    TEST_ASSERT_TRUE(maxY - minY <= 2 * minimap::kScale);
    TEST_ASSERT_TRUE(maxX - minX >= minimap::kScale);

    // The circuits are three times longer than they are broad, and the map lies
    // down so it reads like one.
    TEST_ASSERT_TRUE(maxX - minX > maxY - minY);
}

void test_the_minimap_outline_is_a_closed_walk_that_the_car_follows(void) {
    minimap::Shape shape{};
    minimap::build(circuits::kCircuits[0], shape);

    // Consecutive points are one sampling step apart, so the outline is a walk
    // and not a cloud: no sample jumps further than a corner can, which a
    // shuffled table would fail on every other pair.
    for (int i = 0; i < minimap::kPoints; ++i) {
        const int next = (i + 1) % minimap::kPoints;
        const int dx = shape.x[next] - shape.x[i];
        const int dy = shape.y[next] - shape.y[i];
        TEST_ASSERT_TRUE(dx * dx + dy * dy <= 11 * 11);
    }

    // The dot starts on the start line and walks the loop as the lap does.
    const Circuit& circuit = circuits::kCircuits[0];
    TEST_ASSERT_EQUAL_INT(0, minimap::indexAt(circuit, 0));
    TEST_ASSERT_EQUAL_INT(minimap::kPoints - 1,
                          minimap::indexAt(circuit, (circuit.count - 1) << 8));
    TEST_ASSERT_EQUAL_INT(minimap::kPoints / 2,
                          minimap::indexAt(circuit, (circuit.count / 2) << 8));
    // A position past the line clamps instead of walking off the array.
    TEST_ASSERT_EQUAL_INT(minimap::kPoints - 1, minimap::indexAt(circuit, 99999 << 8));
}

// --- The landscape's tones ---------------------------------------------------

void test_every_tone_is_on_the_rgb332_grid_and_day_is_the_base(void) {
    const palette::Role landscape[] = {palette::Role::Sky, palette::Role::Grass,
                                       palette::Role::HillFar, palette::Role::HillNear};

    // Same contract as the base table: a tone that does not survive RGB332 would
    // make a raw span and an engine primitive disagree on the panel, which is
    // exactly what the colour probe exists to catch.
    for (int tone = 0; tone < palette::kToneCount; ++tone) {
        const palette::Tone value = static_cast<palette::Tone>(tone);
        for (palette::Role role : landscape) {
            TEST_ASSERT_TRUE(palette::isRgb332Exact(palette::rgb(value, role)));
        }
        // A tone is a landscape, not a repaint: everything that belongs to the
        // road and the cars resolves to the base table whatever the sky does.
        TEST_ASSERT_EQUAL_UINT16(palette::toRgb565(palette::rgb(palette::Role::Asphalt)),
                                 palette::toRgb565(palette::rgb(value, palette::Role::Asphalt)));
    }

    // Day is what F2 shipped, so the default tone cannot change an old frame.
    for (palette::Role role : landscape) {
        const palette::Rgb base = palette::rgb(role);
        const palette::Rgb day = palette::rgb(palette::Tone::Day, role);
        TEST_ASSERT_EQUAL_UINT8(base.r, day.r);
        TEST_ASSERT_EQUAL_UINT8(base.g, day.g);
        TEST_ASSERT_EQUAL_UINT8(base.b, day.b);
    }

    // And two tones that resolved the same would be one tone with two names.
    for (int a = 0; a < palette::kToneCount; ++a) {
        for (int b = a + 1; b < palette::kToneCount; ++b) {
            bool differs = false;
            for (palette::Role role : landscape) {
                const palette::Rgb left = palette::rgb(static_cast<palette::Tone>(a), role);
                const palette::Rgb right = palette::rgb(static_cast<palette::Tone>(b), role);
                differs = differs || left.r != right.r || left.g != right.g || left.b != right.b;
            }
            TEST_ASSERT_TRUE(differs);
        }
    }
}

void test_the_ten_circuits_spread_the_four_tones(void) {
    bool used[palette::kToneCount] = {};

    for (int i = 0; i < circuits::kCount; ++i) {
        const int tone = static_cast<int>(circuits::kCircuits[i].tone);
        TEST_ASSERT_TRUE(tone >= 0);
        TEST_ASSERT_TRUE(tone < palette::kToneCount);
        used[tone] = true;
    }

    // Four skies over ten circuits: a tone nobody runs is a table nobody sees.
    for (int tone = 0; tone < palette::kToneCount; ++tone) {
        TEST_ASSERT_TRUE(used[tone]);
    }
}

// --- The rivals' sizes -------------------------------------------------------

void test_the_rival_tiers_are_five_and_shrink_in_order(void) {
    TEST_ASSERT_EQUAL_INT(rival::kTierCount, generated::kRivalTiers);
    TEST_ASSERT_EQUAL_INT(5, rival::kTierCount);

    for (int tier = 0; tier < rival::kTierCount; ++tier) {
        // The art in `tools/art_rivals.py` is the tier's size: a tier cannot
        // shrink without its picture.
        TEST_ASSERT_EQUAL_INT(rival::kSizes[tier].width, generated::kRivalWidth[tier]);
        TEST_ASSERT_EQUAL_INT(rival::kSizes[tier].height, generated::kRivalHeight[tier]);
        if (tier > 0) {
            TEST_ASSERT_TRUE(generated::kRivalWidth[tier] < generated::kRivalWidth[tier - 1]);
            TEST_ASSERT_TRUE(generated::kRivalHeight[tier] < generated::kRivalHeight[tier - 1]);
        }
    }

    // A full-width row gets the nearest tier, a sliver the farthest, and the
    // choice never goes back up as the road narrows.
    TEST_ASSERT_EQUAL_INT(0, rival::tierFor(100));
    TEST_ASSERT_EQUAL_INT(rival::kTierCount - 1, rival::tierFor(0));
    int previous = -1;
    for (int percent = 100; percent >= 0; --percent) {
        const int tier = rival::tierFor(percent);
        TEST_ASSERT_TRUE(tier >= previous);
        previous = tier;
    }
}

// --- The player's car --------------------------------------------------------

void test_the_car_frames_are_thirty_two_by_twenty_two_and_steer(void) {
    // The scene blits these frames, so the sizes the sprite descriptors use and
    // the bytes the tool packed have to be the same drawing.
    TEST_ASSERT_EQUAL_INT(32, generated::kCarWidth);
    TEST_ASSERT_EQUAL_INT(22, generated::kCarHeight);

    const std::size_t bytes =
        static_cast<std::size_t>(generated::kCarWidth * generated::kCarHeight / 2);
    TEST_ASSERT_EQUAL_UINT32(static_cast<std::uint32_t>(bytes),
                             static_cast<std::uint32_t>(sizeof(generated::kCarCentre)));
    TEST_ASSERT_EQUAL_UINT32(static_cast<std::uint32_t>(bytes),
                             static_cast<std::uint32_t>(sizeof(generated::kCarLeft)));
    TEST_ASSERT_EQUAL_UINT32(static_cast<std::uint32_t>(bytes),
                             static_cast<std::uint32_t>(sizeof(generated::kCarRight)));

    // A steering frame that matched the straight one would never show the car
    // leaning; the right frame has to be the left one's reflection.
    int leaning = 0;
    for (std::size_t i = 0; i < bytes; ++i) {
        if (generated::kCarCentre[i] != generated::kCarLeft[i]) {
            ++leaning;
        }
    }
    TEST_ASSERT_TRUE(leaning > 0);

    int mirrored = 0;
    for (int row = 0; row < generated::kCarHeight; ++row) {
        const int stride = generated::kCarWidth / 2;
        for (int col = 0; col < generated::kCarWidth; ++col) {
            const std::uint8_t left =
                generated::kCarLeft[row * stride + col / 2];
            const std::uint8_t right =
                generated::kCarRight[row * stride + (generated::kCarWidth - 1 - col) / 2];
            const int leftIndex = (col & 1) != 0 ? (left >> 4) : (left & 0x0F);
            const int rightIndex = ((generated::kCarWidth - 1 - col) & 1) != 0
                                       ? (right >> 4)
                                       : (right & 0x0F);
            if (leftIndex == rightIndex) {
                ++mirrored;
            }
        }
    }
    TEST_ASSERT_EQUAL_INT(generated::kCarWidth * generated::kCarHeight, mirrored);
}

// --- The HUD's geometry ------------------------------------------------------

void test_hud_columns_fit_the_narrowest_canvas(void) {
    // The map ends at the frame margin, and the stacked TIME/SCORE column ends
    // before it starts: those two are what pay for the wide map.
    TEST_ASSERT_EQUAL_INT(hud::kNarrowestWidth - hud::kMargin,
                          hud::mapX(hud::kNarrowestWidth) + hud::mapWidth(hud::kNarrowestWidth));
    TEST_ASSERT_TRUE(hud::kInfoX + hud::kScoreWidth <= hud::mapX(hud::kNarrowestWidth) - 1);
    TEST_ASSERT_TRUE(hud::kInfoX + hud::kTimeWidth <= hud::mapX(hud::kNarrowestWidth) - 1);

    // Left cluster: the gauge in the corner, the speed under it, and the tower
    // between the speed's unit and the info column.
    TEST_ASSERT_TRUE(hud::kTachX + hud::kTachWidth <= hud::kGearX);
    TEST_ASSERT_TRUE(hud::tachBarY(hud::kTachBars - 1) >= hud::kMargin);
    // Diagonal first, then flat: the two halves must not be one ramp.
    TEST_ASSERT_TRUE(hud::tachBarY(0) > hud::tachBarY(hud::kTachDiagonalBars - 1));
    TEST_ASSERT_EQUAL_INT(hud::tachBarY(hud::kTachDiagonalBars - 1),
                          hud::tachBarY(hud::kTachBars - 1));
    TEST_ASSERT_TRUE(hud::kSpeedX + hud::kSpeedWidth + hud::kSpeedShadow < hud::kGearX);
    TEST_ASSERT_TRUE(hud::kUnitX + hud::cellWidth(hud::kUnitCells, 1) < hud::kGearX);
    TEST_ASSERT_TRUE(hud::kGearX + hud::kGearWidth < hud::kInfoX);

    // The reference's own proportion: the map is a wide box, not a square.
    TEST_ASSERT_TRUE(hud::kMapWidth >= 2 * hud::kMapHeight + 20);
}

void test_hud_band_stays_above_the_road(void) {
    TEST_ASSERT_TRUE(hud::kBandHeight < hud::kNarrowestHeight * road::kHorizonPercent / 100);
    // TIME above SCORE, both scale-2 numbers, inside the band.
    TEST_ASSERT_TRUE(hud::kTimeLabelY + hud::kGlyphHeight <= hud::kTimeValueY);
    TEST_ASSERT_TRUE(hud::kTimeValueY + hud::kGlyphHeight * hud::kValueScale <=
                     hud::kScoreLabelY);
    TEST_ASSERT_TRUE(hud::kScoreLabelY + hud::kGlyphHeight <= hud::kScoreValueY);
    TEST_ASSERT_TRUE(hud::kScoreValueY + hud::kGlyphHeight * hud::kValueScale <=
                     hud::kBandHeight);
    TEST_ASSERT_TRUE(hud::kSpeedY + hud::kGlyphHeight * hud::kValueScale <= hud::kBandHeight);
    TEST_ASSERT_TRUE(hud::tachBarY(0) + hud::kTachBarHeight <= hud::kSpeedY);
    TEST_ASSERT_TRUE(hud::kGearHighLabelY + hud::kGlyphHeight <= hud::kBandHeight);
}

void test_hud_columns_still_fit_a_wide_canvas(void) {
    // The map is placed from the frame's right edge and the info column is
    // fixed, so a wider frame becomes gap between them, not a stretched number.
    constexpr int kWide = 320;
    TEST_ASSERT_EQUAL_INT(kWide - hud::kMargin,
                          hud::mapX(kWide) + hud::mapWidth(kWide));
    TEST_ASSERT_TRUE(hud::mapX(kWide) - (hud::kInfoX + hud::kScoreWidth) >
                     hud::mapX(hud::kNarrowestWidth) - (hud::kInfoX + hud::kScoreWidth));
}

// --- What the band actually draws -------------------------------------------

/// A box wound up to HI's ceiling: the tachometer's full case.
GearBox gearedToTop() {
    GearBox box;
    Driving up;
    up.shiftUp = true;
    box.step(up, kFrameMs);
    Driving pedal;
    pedal.throttle = true;
    for (int i = 0; i < 3000; ++i) {
        box.step(pedal, kFrameMs);
    }
    return box;
}

void test_hud_paints_the_band_and_fifteen_thin_bars(void) {
    Race race;
    race.start(gCircuit);
    GearBox box;

    RecordingTarget target;
    hud::paint(target, 240, race, box, mapShape(), 0);

    // The band comes first, across the whole width, and it is opaque black.
    TEST_ASSERT_TRUE(target.rects.size() >= static_cast<std::size_t>(1 + hud::kTachBars));
    TEST_ASSERT_EQUAL_INT(0, target.rects[0].x);
    TEST_ASSERT_EQUAL_INT(0, target.rects[0].y);
    TEST_ASSERT_EQUAL_INT(240, target.rects[0].w);
    TEST_ASSERT_EQUAL_INT(hud::kBandHeight, target.rects[0].h);
    TEST_ASSERT_TRUE(target.rects[0].ink == hud::Ink::Black);

    // Then the bars, where the layout says they go, all dim at a standstill.
    for (int bar = 0; bar < hud::kTachBars; ++bar) {
        const RecordingTarget::Rect& rect = target.rects[1 + bar];
        TEST_ASSERT_EQUAL_INT(hud::kTachX + bar * (hud::kTachBarWidth + hud::kTachBarGap),
                              rect.x);
        TEST_ASSERT_EQUAL_INT(hud::tachBarY(bar), rect.y);
        TEST_ASSERT_EQUAL_INT(hud::kTachBarWidth, rect.w);
        TEST_ASSERT_EQUAL_INT(hud::kTachBarHeight, rect.h);
        TEST_ASSERT_TRUE(rect.ink == hud::Ink::Gray);
    }

    // The row is a staircase, not a straight bar: each bar starts above the one
    // to its left, which is the reference's gauge read as a gauge.
    TEST_ASSERT_EQUAL_INT(hud::tachBarY(0) - hud::kTachRise, target.rects[2].y);
    TEST_ASSERT_TRUE(target.rects[1 + hud::kTachBars - 1].y < target.rects[1].y);

    // And the readouts exist, at the columns the layout proves: the speed under
    // the gauge, the tower beside it, TIME and SCORE to the right.
    TEST_ASSERT_EQUAL_INT(hud::kGearX, target.texts[findText(target, "LOW")].x);
    TEST_ASSERT_EQUAL_INT(hud::kGearX, target.texts[findText(target, "HI")].x);
    // The speed is drawn twice -- a shadow behind the digits -- so the reading
    // is the red one, at the column the layout names.
    int speed = -1;
    for (std::size_t i = 0; i < target.texts.size(); ++i) {
        if (target.texts[i].text == "0" && target.texts[i].ink == hud::Ink::Red) {
            speed = static_cast<int>(i);
        }
    }
    TEST_ASSERT_TRUE(speed >= 0);
    TEST_ASSERT_EQUAL_INT(hud::kSpeedX, target.texts[speed].x);
    TEST_ASSERT_EQUAL_INT(hud::kValueScale, target.texts[speed].scale);
    TEST_ASSERT_EQUAL_INT(hud::kUnitX, target.texts[findText(target, "KM/H")].x);
    TEST_ASSERT_TRUE(findText(target, "TIME") >= 0);
    TEST_ASSERT_TRUE(findText(target, "SCORE") >= 0);
    TEST_ASSERT_TRUE(findText(target, "30") >= 0);
}

void test_hud_tachometer_lights_from_the_left_and_warms_at_the_top(void) {
    Race race;
    race.start(gCircuit);
    const GearBox box = gearedToTop();

    RecordingTarget target;
    hud::paint(target, 240, race, box, mapShape(), 0);

    int cyan = 0;
    int warm = 0;
    int dim = 0;
    for (int bar = 0; bar < hud::kTachBars; ++bar) {
        const hud::Ink ink = target.rects[1 + bar].ink;
        if (ink == hud::Ink::Cyan) {
            ++cyan;
        } else if (ink == hud::Ink::Accent) {
            ++warm;
            // The warm zone is the top of the sweep, so it can only be trailing
            // bars: one lit early would be a warning light, not a redline.
            TEST_ASSERT_EQUAL_INT(hud::kTachScaleBars - 1, bar);
        } else if (ink == hud::Ink::Gray) {
            ++dim;
        }
    }
    // The scale lights up to `kTachScaleBars`; the rest is the dark over-rev
    // zone the reference shows even at full speed.
    TEST_ASSERT_EQUAL_INT(hud::kTachScaleBars - hud::kTachWarmBars, cyan);
    TEST_ASSERT_EQUAL_INT(hud::kTachWarmBars, warm);
    TEST_ASSERT_EQUAL_INT(hud::kTachBars - hud::kTachScaleBars, dim);

    TEST_ASSERT_TRUE(findText(target, "300") >= 0);
}

void test_hud_gear_tower_lights_the_gear_in_use(void) {
    Race race;
    race.start(gCircuit);

    // Both gear words are always on the band in the reference; the lit block is
    // what says which one is engaged.
    GearBox low;
    RecordingTarget lowTarget;
    hud::paintBand(lowTarget, 240, race, low);

    // The tower is two triangles: the LOW one points down (its widest row is at
    // the top, at the tower's own x) and the HI one points up (widest at the
    // bottom). The lit one is red wherever it is.
    const RecordingTarget::Rect* lowLit =
        findRect(lowTarget, hud::kGearX, hud::kGearLowBlockY);
    TEST_ASSERT_TRUE(lowLit != nullptr);
    TEST_ASSERT_EQUAL_INT(hud::kGearWidth, lowLit->w);
    TEST_ASSERT_EQUAL_INT(2, lowLit->h);
    TEST_ASSERT_TRUE(lowLit->ink == hud::Ink::Red);

    bool lowHiDim = false;
    bool lowHiLit = false;
    for (const RecordingTarget::Rect& rect : lowTarget.rects) {
        if (rect.y < hud::kGearHighBlockY || rect.y >= hud::kGearHighBlockY + 6) {
            continue;
        }
        lowHiDim = lowHiDim || rect.ink == hud::Ink::Gray;
        lowHiLit = lowHiLit || rect.ink == hud::Ink::Red;
    }
    TEST_ASSERT_TRUE(lowHiDim);
    TEST_ASSERT_FALSE(lowHiLit);

    const GearBox high = gearedToTop();
    RecordingTarget highTarget;
    hud::paintBand(highTarget, 240, race, high);

    // The tower swaps when the gear does, and only the blocks move: the labels
    // keep their rows, which is what keeps the column from jumping.
    bool highLowDim = false;
    bool highLowLit = false;
    bool highHiLit = false;
    for (const RecordingTarget::Rect& rect : highTarget.rects) {
        const bool inLow = rect.y >= hud::kGearLowBlockY && rect.y < hud::kGearLowBlockY + 6;
        const bool inHigh = rect.y >= hud::kGearHighBlockY &&
                            rect.y < hud::kGearHighBlockY + 6;
        if (inLow) {
            highLowDim = highLowDim || rect.ink == hud::Ink::Gray;
            highLowLit = highLowLit || rect.ink == hud::Ink::Red;
        }
        if (inHigh) {
            highHiLit = highHiLit || rect.ink == hud::Ink::Red;
        }
    }
    TEST_ASSERT_TRUE(highLowDim);
    TEST_ASSERT_FALSE(highLowLit);
    TEST_ASSERT_TRUE(highHiLit);
    TEST_ASSERT_EQUAL_INT(lowTarget.texts[findText(lowTarget, "LOW")].y,
                          highTarget.texts[findText(highTarget, "LOW")].y);
    TEST_ASSERT_EQUAL_INT(lowTarget.texts[findText(lowTarget, "HI")].y,
                          highTarget.texts[findText(highTarget, "HI")].y);
}

void test_hud_speed_is_a_big_number_over_a_shadow(void) {
    Race race;
    race.start(gCircuit);
    GearBox box;

    RecordingTarget target;
    hud::paintBand(target, 240, race, box);

    int shadow = -1;
    int number = -1;
    for (std::size_t i = 0; i < target.texts.size(); ++i) {
        const RecordingTarget::Text& text = target.texts[i];
        if (text.text != "0" || text.scale != hud::kValueScale) {
            continue;
        }
        if (text.ink == hud::Ink::Black) {
            shadow = static_cast<int>(i);
        } else if (text.ink == hud::Ink::Red) {
            number = static_cast<int>(i);
        }
    }
    TEST_ASSERT_TRUE(shadow >= 0);
    TEST_ASSERT_TRUE(number >= 0);
    // The shadow is drawn first, one pixel down and right, so the digits cover
    // it and only its edge shows: a shadow in front would be a second number.
    TEST_ASSERT_TRUE(shadow < number);
    TEST_ASSERT_EQUAL_INT(hud::kSpeedX, target.texts[number].x);
    TEST_ASSERT_EQUAL_INT(hud::kSpeedY, target.texts[number].y);
    TEST_ASSERT_EQUAL_INT(hud::kSpeedX + hud::kSpeedShadow, target.texts[shadow].x);
    TEST_ASSERT_EQUAL_INT(hud::kSpeedY + hud::kSpeedShadow, target.texts[shadow].y);
}

void test_hud_keeps_the_clock_at_zero_when_the_time_is_up(void) {
    // The band no longer says TIME UP -- the scene's banner does, as the
    // reference does. What the band must still do is show the dead clock.
    Race race;
    race.start(gCircuit);
    GearBox box;
    race.timeLeftMs = 0;
    race.state = RaceState::TimedOut;

    RecordingTarget target;
    hud::paint(target, 240, race, box, mapShape(), 0);
    TEST_ASSERT_TRUE(findText(target, "00") >= 0);
    TEST_ASSERT_EQUAL_INT(-1, findText(target, "TIME UP"));
}

void test_hud_pause_covers_the_map(void) {
    const minimap::Shape map = mapShape();

    // PAUSE is drawn over the circuit, not over a readout: the map is the one
    // thing the reference keeps silent, and covering it says "frozen" without
    // hiding a number the driver might be watching.
    RecordingTarget paused;
    hud::paintMinimap(paused, 240, map, 0, true);
    const int pause = findText(paused, "PAUSE");
    TEST_ASSERT_TRUE(pause >= 0);
    TEST_ASSERT_TRUE(paused.texts[pause].x >= hud::mapX(240));
    TEST_ASSERT_TRUE(paused.texts[pause].x + hud::cellWidth(5, 1) <=
                     hud::mapX(240) + hud::mapWidth(240));

    RecordingTarget running;
    hud::paintMinimap(running, 240, map, 0);
    TEST_ASSERT_EQUAL_INT(-1, findText(running, "PAUSE"));
}

void test_hud_info_column_stays_put_on_a_wider_frame(void) {
    Race race;
    race.start(gCircuit);
    GearBox box;

    RecordingTarget narrow;
    RecordingTarget wide;
    hud::paint(narrow, 240, race, box, mapShape(), 0);
    hud::paint(wide, 320, race, box, mapShape(), 0);

    // TIME and SCORE share one fixed column; the extra width goes to the gap
    // between that column and the map.
    const int narrowScore = findText(narrow, "SCORE");
    const int wideScore = findText(wide, "SCORE");
    TEST_ASSERT_TRUE(narrowScore >= 0);
    TEST_ASSERT_TRUE(wideScore >= 0);
    TEST_ASSERT_EQUAL_INT(hud::kInfoX, narrow.texts[narrowScore].x);
    TEST_ASSERT_EQUAL_INT(hud::kInfoX, wide.texts[wideScore].x);
    TEST_ASSERT_EQUAL_INT(hud::kInfoX, narrow.texts[findText(narrow, "TIME")].x);
}

// --- The map's finish line ---------------------------------------------------

void test_hud_minimap_marks_the_start_finish_line(void) {
    const minimap::Shape map = mapShape();
    RecordingTarget target;
    hud::paintMinimap(target, 240, map, 7);

    // The marker is at index 0 of the walk: `Minimap.h` samples before stepping,
    // so point 0 is where the lap starts and where it comes back to.
    const hud::MapFrame frame = hud::mapFrame(240, map);
    const int lineX = hud::mapColumn(frame, map.x[0], 240);
    const int lineY = hud::mapRow(frame, map.y[0]);

    // A five-pixel bar ACROSS the lap, not a blob: the middle pixel and both
    // ends are white, and the bar is perpendicular to the direction the lap
    // leaves the line in.
    const minimap::StartMarker start = minimap::startMarker(map);
    const int alongX = start.dx == 0 ? 0 : (start.dx > 0 ? 1 : -1);
    const int alongY = start.dy == 0 ? 0 : (start.dy > 0 ? 1 : -1);
    for (int step = -2; step <= 2; ++step) {
        const RecordingTarget::Rect* mark =
            findRect(target, lineX - alongY * step, lineY + alongX * step);
        TEST_ASSERT_TRUE(mark != nullptr);
        TEST_ASSERT_EQUAL_INT(1, mark->w);
        TEST_ASSERT_EQUAL_INT(1, mark->h);
        TEST_ASSERT_TRUE(mark->ink == hud::Ink::White);
    }

    // The car's dot is at its own outline point, and the loop is the band's orange.
    const int dotX = hud::mapColumn(frame, map.x[7], 240);
    const int dotY = hud::mapRow(frame, map.y[7]);
    const RecordingTarget::Rect* dot = findRect(target, dotX - 1, dotY - 1);
    TEST_ASSERT_TRUE(dot != nullptr);
    TEST_ASSERT_TRUE(dot->ink == hud::Ink::Cyan);
    TEST_ASSERT_TRUE(!target.lines.empty());
    TEST_ASSERT_TRUE(target.lines[0].ink == hud::Ink::Orange);
}

} // namespace

void setUp(void) {}
void tearDown(void) {}

int main(int, char**) {
    UNITY_BEGIN();

    RUN_TEST(test_low_pulls_harder_than_high);
    RUN_TEST(test_low_holds_its_ceiling);
    RUN_TEST(test_high_is_the_only_way_past_low);
    RUN_TEST(test_downshift_drops_to_the_low_ceiling);
    RUN_TEST(test_held_shift_fires_once);
    RUN_TEST(test_brake_stops_and_never_reverses);
    RUN_TEST(test_acceleration_does_not_depend_on_the_frame_rate);
    RUN_TEST(test_coasting_slows_down);
    RUN_TEST(test_halt_keeps_the_gear);
    RUN_TEST(test_reset_returns_to_a_standing_start);

    RUN_TEST(test_start_uses_the_circuits_clock);
    RUN_TEST(test_advance_banks_distance_and_clock);
    RUN_TEST(test_first_lap_refills_the_clock);
    RUN_TEST(test_second_lap_finishes_the_circuit);
    RUN_TEST(test_finished_race_freezes_clock_and_score);
    RUN_TEST(test_timeout_stops_the_race);
    RUN_TEST(test_seconds_left_rounds_up);
    RUN_TEST(test_every_generated_circuit_has_a_startable_clock);

    RUN_TEST(test_the_three_levels_run_five_circuits_each_and_overlap);
    RUN_TEST(test_a_circuit_s_slot_inside_a_level_is_where_the_race_starts_from);
    RUN_TEST(test_the_ten_circuits_are_ten_different_roads);
    RUN_TEST(test_the_clock_and_the_traffic_tighten_with_the_circuit_index);
    RUN_TEST(test_the_title_names_the_three_levels_and_fits_the_narrow_frame);
    RUN_TEST(test_the_title_marks_the_selected_level_and_prints_its_range);
    RUN_TEST(test_the_minimap_walks_the_circuit_into_a_landscape_box);
    RUN_TEST(test_the_minimap_outline_is_a_closed_walk_that_the_car_follows);
    RUN_TEST(test_every_tone_is_on_the_rgb332_grid_and_day_is_the_base);
    RUN_TEST(test_the_ten_circuits_spread_the_four_tones);
    RUN_TEST(test_the_rival_tiers_are_five_and_shrink_in_order);
    RUN_TEST(test_the_car_frames_are_thirty_two_by_twenty_two_and_steer);

    RUN_TEST(test_hud_columns_fit_the_narrowest_canvas);
    RUN_TEST(test_hud_band_stays_above_the_road);
    RUN_TEST(test_hud_columns_still_fit_a_wide_canvas);
    RUN_TEST(test_hud_paints_the_band_and_fifteen_thin_bars);
    RUN_TEST(test_hud_tachometer_lights_from_the_left_and_warms_at_the_top);
    RUN_TEST(test_hud_gear_tower_lights_the_gear_in_use);
    RUN_TEST(test_hud_speed_is_a_big_number_over_a_shadow);
    RUN_TEST(test_hud_keeps_the_clock_at_zero_when_the_time_is_up);
    RUN_TEST(test_hud_pause_covers_the_map);
    RUN_TEST(test_hud_info_column_stays_put_on_a_wider_frame);
    RUN_TEST(test_hud_minimap_marks_the_start_finish_line);

    return UNITY_END();
}
