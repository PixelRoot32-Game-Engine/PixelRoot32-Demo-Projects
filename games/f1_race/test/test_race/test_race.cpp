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
#include <cstdio>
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
#include "game/render/CircuitScreen.h"
#include "game/rules/Intro.h"
#include "game/rules/Outro.h"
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

// --- The finish between two circuits ----------------------------------------
//
// The end of a circuit used to be a banner over a frozen car. It is a sequence
// instead: the car drives away from the line until the road has swallowed it,
// and only then does the plaque name the next circuit. Both halves live in
// `Outro`, which is why they can run here in microseconds.

void test_the_finish_lets_the_car_drive_away(void) {
    Outro outro;
    TEST_ASSERT_TRUE(outro.phase == Outro::Phase::Idle);
    TEST_ASSERT_FALSE(outro.active());
    TEST_ASSERT_FALSE(outro.done());

    outro.start();
    TEST_ASSERT_TRUE(outro.phase == Outro::Phase::DriveAway);
    TEST_ASSERT_TRUE(outro.active());
    TEST_ASSERT_FALSE(outro.done());
    // The drive starts where the player's own car stands: the nearest road row.
    TEST_ASSERT_EQUAL_UINT32(static_cast<std::uint32_t>(Outro::kStartSegments) << 8,
                             outro.carAheadQ8());

    // Every frame of the drive puts the car further down the road, and the only
    // way out of the phase is the end of its own clock.
    std::uint32_t previous = outro.carAheadQ8();
    bool monotone = true;
    int frames = 0;
    while (!outro.done() && frames < 1000) {
        outro.step(kFrameMs);
        const std::uint32_t ahead = outro.carAheadQ8();
        if (!outro.done() && ahead < previous) {
            monotone = false;
        }
        previous = ahead;
        ++frames;
    }
    TEST_ASSERT_TRUE(monotone);
    TEST_ASSERT_TRUE(outro.done());
    // Gone from the road, not merely small: the presentation must not share the
    // frame with a car that is still standing on it.
    TEST_ASSERT_TRUE(outro.carAheadQ8() >= static_cast<std::uint32_t>(Outro::kEndSegments) << 8);

    // Eased, not linear: a quarter of the clock buys well under a quarter of the
    // distance, because the projection shrinks a car as 1/distance and a linear
    // ramp would spend every size step in the first tenth of a second.
    Outro eased;
    eased.start();
    eased.step(Outro::kDriveAwayMs / 4);
    const int quarter = static_cast<int>(eased.carAheadQ8() >> 8);
    const int linearQuarter =
        Outro::kStartSegments + (Outro::kEndSegments - Outro::kStartSegments) / 4;
    TEST_ASSERT_TRUE(quarter > Outro::kStartSegments);
    TEST_ASSERT_TRUE(quarter < linearQuarter);

    // The boundaries are exact: one millisecond short is still driving, and the
    // millisecond that lands on the boundary ends it.
    Outro exact;
    exact.start();
    exact.step(Outro::kDriveAwayMs - 1);
    TEST_ASSERT_FALSE(exact.done());
    exact.step(1);
    TEST_ASSERT_TRUE(exact.done());
    TEST_ASSERT_EQUAL_INT(Outro::kDriveAwayMs, exact.ms);

    // A stepped-past boundary is clamped, so a slow frame cannot wrap the clock.
    exact.step(Outro::kDriveAwayMs * 10);
    TEST_ASSERT_TRUE(exact.done());
    TEST_ASSERT_EQUAL_INT(Outro::kDriveAwayMs, exact.ms);

    exact.clear();
    TEST_ASSERT_TRUE(exact.phase == Outro::Phase::Idle);
    TEST_ASSERT_FALSE(exact.active());
    TEST_ASSERT_FALSE(exact.done());
    TEST_ASSERT_EQUAL_INT(0, exact.ms);
}

void test_start_ends_the_departure_at_once(void) {
    Outro outro;
    outro.skip();
    TEST_ASSERT_TRUE_MESSAGE(outro.phase == Outro::Phase::Idle,
                             "an idle outro has nothing to skip");

    outro.start();
    outro.step(Outro::kDriveAwayMs / 2);
    outro.skip();
    // The car is gone and the next circuit's screen can take the frame.
    TEST_ASSERT_TRUE(outro.done());
    TEST_ASSERT_EQUAL_INT(Outro::kDriveAwayMs, outro.ms);
    TEST_ASSERT_EQUAL_UINT32(static_cast<std::uint32_t>(Outro::kEndSegments) << 8,
                             outro.carAheadQ8());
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

// --- The circuit's own screen ------------------------------------------------

void test_the_presentation_hold_arms_the_lights_when_it_ends(void) {
    Intro intro;
    TEST_ASSERT_FALSE(intro.active());

    intro.start();
    TEST_ASSERT_TRUE(intro.active());
    intro.step(Intro::kMs - 1);
    TEST_ASSERT_TRUE(intro.active());
    intro.step(1);
    TEST_ASSERT_FALSE(intro.active());
    TEST_ASSERT_EQUAL_INT(0, intro.ms);

    // A slow frame cannot go negative or wrap.
    intro.start();
    intro.step(Intro::kMs * 10);
    TEST_ASSERT_FALSE(intro.active());
    TEST_ASSERT_EQUAL_INT(0, intro.ms);

    // START says "seen it": the lights may arm on the same frame.
    intro.start();
    intro.skip();
    TEST_ASSERT_FALSE(intro.active());
}

void test_the_circuit_screen_draws_the_frame_the_loop_and_the_name(void) {
    minimap::Shape map{};
    minimap::build(circuits::kCircuits[2], map);

    RecordingTarget target;
    screen::paint(target, 240, 240, map, 3);

    // The screen is black before anything else, and it is the whole canvas.
    TEST_ASSERT_TRUE(target.rects.size() > 1);
    TEST_ASSERT_EQUAL_INT(0, target.rects[0].x);
    TEST_ASSERT_EQUAL_INT(0, target.rects[0].y);
    TEST_ASSERT_EQUAL_INT(240, target.rects[0].w);
    TEST_ASSERT_EQUAL_INT(240, target.rects[0].h);
    TEST_ASSERT_TRUE(target.rects[0].ink == hud::Ink::Black);

    // The checkered frame: white cells of one tile on a black field, and only on
    // the border -- no white cell falls inside the field the loop lives in.
    const int frameW = (240 * screen::kFrameWidthPercent / 100) / screen::kCell * screen::kCell;
    const int frameH = (240 * screen::kFrameHeightPercent / 100) / screen::kCell * screen::kCell;
    const int frameX = (240 - frameW) / 2;
    const int frameY = 240 * screen::kFrameTopPercent / 100;
    // The capture centres the whole block on both axes; the frame lives at the
    // middle of the canvas, not above it.
    TEST_ASSERT_EQUAL_INT((240 - frameH) / 2, frameY);
    const int border = screen::kBorderCells * screen::kCell;
    int checks = 0;
    for (const RecordingTarget::Rect& rect : target.rects) {
        if (!(rect.ink == hud::Ink::White)) {
            continue;
        }
        ++checks;
        TEST_ASSERT_EQUAL_INT(screen::kCell, rect.w);
        TEST_ASSERT_EQUAL_INT(screen::kCell, rect.h);
        const int lx = rect.x - frameX;
        const int ly = rect.y - frameY;
        TEST_ASSERT_TRUE(lx >= 0 && lx < frameW && ly >= 0 && ly < frameH);
        const bool onBorder = lx < border || lx >= frameW - border || ly < border ||
                              ly >= frameH - border;
        TEST_ASSERT_TRUE(onBorder);
        // The check alternates: neighbouring cells never both white.
        TEST_ASSERT_EQUAL_INT(1, ((lx / screen::kCell) + (ly / screen::kCell)) & 1);
    }
    TEST_ASSERT_TRUE(checks > 20);

    // The loop is the band's own shape, in the band's salmon, as one polyline.
    int lines = 0;
    for (const RecordingTarget::Line& line : target.lines) {
        if (line.ink == hud::Ink::Orange) {
            ++lines;
        }
    }
    TEST_ASSERT_EQUAL_INT(minimap::kPoints, lines);

    // The name, in the capture's green, centred and inside the frame.
    TEST_ASSERT_EQUAL_INT(1, target.texts.size());
    TEST_ASSERT_EQUAL_STRING("CIRCUIT No.3", target.texts[0].text.c_str());
    TEST_ASSERT_TRUE(target.texts[0].ink == hud::Ink::Green);
    TEST_ASSERT_EQUAL_INT(1, target.texts[0].scale);
    TEST_ASSERT_TRUE(target.texts[0].y > frameY + border);
    TEST_ASSERT_TRUE(target.texts[0].y + hud::kGlyphHeight <= frameY + frameH - border);
    TEST_ASSERT_TRUE(target.texts[0].x >= frameX + border);
    TEST_ASSERT_TRUE(target.texts[0].x + hud::cellWidth(12) <= frameX + frameW - border);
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
//
// The layout is the ROM's own nametable (`03_tools/rig.py dump --nt 0`), so these
// tests are written in its coordinates: nametable rows 2..6 carry the F-1
// logotype over the chequered banner, 9..13 the RACE logotype, 16/18/20 the level
// lines, 23 the TOP line and 26 the licence.

/// The extent of the rectangles of one ink whose top edge falls in [y0, y1).
struct InkBox {
    bool empty = true;
    int minX = 0;
    int maxX = 0;
    int minY = 0;
    int maxY = 0;
};

InkBox inkBox(const RecordingTarget& target, hud::Ink ink, int y0, int y1) {
    InkBox box;
    for (const RecordingTarget::Rect& rect : target.rects) {
        if (rect.ink != ink || rect.y < y0 || rect.y >= y1) {
            continue;
        }
        if (box.empty) {
            box = InkBox{false, rect.x, rect.x + rect.w, rect.y, rect.y + rect.h};
            continue;
        }
        box.minX = rect.x < box.minX ? rect.x : box.minX;
        box.maxX = rect.x + rect.w > box.maxX ? rect.x + rect.w : box.maxX;
        box.minY = rect.y < box.minY ? rect.y : box.minY;
        box.maxY = rect.y + rect.h > box.maxY ? rect.y + rect.h : box.maxY;
    }
    return box;
}

/// True when `x` is inside the notch the ROM cuts into the banner on `row`: the
/// flag opens one cell wider on each side per row below the top.
bool inNotch(int width, int row, int x) {
    const int half = title::kNotchHalfTop + row * title::kNotchTaper;
    const int centre = width / 2 + title::kBlockOffset;
    return x > centre - half && x < centre + half;
}

void test_the_title_clears_the_frame_and_stays_inside_it(void) {
    for (int level = 0; level < levels::kLevelCount; ++level) {
        RecordingTarget target;
        title::paint(target, hud::kNarrowestWidth, hud::kNarrowestHeight, level);

        // The screen has to be cleared first, or the title would be drawn over
        // whatever was last on the panel.
        TEST_ASSERT_TRUE(!target.rects.empty());
        TEST_ASSERT_EQUAL_INT(0, target.rects[0].x);
        TEST_ASSERT_EQUAL_INT(0, target.rects[0].y);
        TEST_ASSERT_EQUAL_INT(hud::kNarrowestWidth, target.rects[0].w);
        TEST_ASSERT_EQUAL_INT(hud::kNarrowestHeight, target.rects[0].h);
        TEST_ASSERT_TRUE(target.rects[0].ink == hud::Ink::Black);

        for (const RecordingTarget::Rect& rect : target.rects) {
            TEST_ASSERT_TRUE(rect.x >= 0);
            TEST_ASSERT_TRUE(rect.y >= 0);
            TEST_ASSERT_TRUE(rect.x + rect.w <= hud::kNarrowestWidth);
            TEST_ASSERT_TRUE(rect.y + rect.h <= hud::kNarrowestHeight);
        }
        for (const RecordingTarget::Text& text : target.texts) {
            const int cells = static_cast<int>(text.text.size());
            TEST_ASSERT_TRUE(text.x >= 0);
            TEST_ASSERT_TRUE(text.x + hud::fontWidth(cells, text.scale) <=
                              hud::kNarrowestWidth);
            TEST_ASSERT_TRUE(text.y + hud::kGlyphHeight * text.scale <=
                              hud::kNarrowestHeight);
        }
    }
}

void test_the_title_draws_the_rom_banner_with_its_notch(void) {
    RecordingTarget target;
    title::paint(target, hud::kNarrowestWidth, hud::kNarrowestHeight, 0);

    // Four rows of 8-px squares at the ROM's rows 3..6, white on the black the
    // screen is already painted with.
    const int top = title::kBannerY;
    const int bottom = title::kBannerY + title::kBannerHeight;
    int squares = 0;
    for (int row = 0; row < title::kBannerRows; ++row) {
        const int y = top + row * title::kTile;
        int leftCells = 0;
        int rightCells = 0;
        for (const RecordingTarget::Rect& rect : target.rects) {
            if (rect.ink != hud::Ink::White || rect.y != y) {
                continue;
            }
            TEST_ASSERT_EQUAL_INT(title::kTile, rect.h);
            // A chequered flag is a checkerboard: squares in a row sit on one
            // parity of cell, and the next row sits on the other one.
            TEST_ASSERT_EQUAL_INT(0, (rect.x / title::kTile + row) % 2);
            // And the notch stays clear, widening row by row.
            TEST_ASSERT_TRUE(!inNotch(hud::kNarrowestWidth, row, rect.x));
            TEST_ASSERT_TRUE(!inNotch(hud::kNarrowestWidth, row, rect.x + rect.w - 1));
            if (rect.x + rect.w <= hud::kNarrowestWidth / 2) {
                ++leftCells;
            } else if (rect.x >= hud::kNarrowestWidth / 2) {
                ++rightCells;
            }
            ++squares;
        }
        // The flag survives on both sides of the notch on the narrowest canvas:
        // the logotype opens it but never eats a whole half.
        TEST_ASSERT_TRUE(leftCells >= 1);
        TEST_ASSERT_TRUE(rightCells >= 1);
    }
    for (const RecordingTarget::Rect& rect : target.rects) {
        if (rect.ink == hud::Ink::White) {
            TEST_ASSERT_TRUE(rect.y >= top && rect.y + rect.h <= bottom);
        }
    }
    TEST_ASSERT_TRUE(squares > 0);
}

void test_the_title_logotypes_are_the_roms_tiles_not_text(void) {
    RecordingTarget target;
    title::paint(target, hud::kNarrowestWidth, hud::kNarrowestHeight, 0);

    // The two logotypes are block art, so neither word is ever printed.
    TEST_ASSERT_EQUAL_INT(-1, findText(target, "F-1"));
    TEST_ASSERT_EQUAL_INT(-1, findText(target, "RACE"));
    TEST_ASSERT_EQUAL_INT(-1, findText(target, "SKILL LEVEL"));

    // "F-1": nametable rows 2..6, eleven cells wide, centred on the frame.
    const InkBox f1 = inkBox(target, hud::Ink::Cyan, title::kF1Y,
                             title::kF1Y + title::kF1Rows * title::kTile);
    TEST_ASSERT_TRUE(!f1.empty);
    TEST_ASSERT_EQUAL_INT(title::artX(title::kF1Cells, hud::kNarrowestWidth), f1.minX);
    TEST_ASSERT_EQUAL_INT(
        title::artX(title::kF1Cells, hud::kNarrowestWidth) + title::kF1Cells * title::kTile,
        f1.maxX);
    TEST_ASSERT_EQUAL_INT(title::kF1Y, f1.minY);
    TEST_ASSERT_EQUAL_INT(title::kF1Y + title::kF1Rows * title::kTile, f1.maxY);

    // "RACE": nametable rows 9..13, twenty-three cells wide.
    const InkBox race = inkBox(target, hud::Ink::Cyan, title::kRaceY,
                               title::kRaceY + title::kRaceRows * title::kTile);
    TEST_ASSERT_TRUE(!race.empty);
    TEST_ASSERT_EQUAL_INT(title::artX(title::kRaceCells, hud::kNarrowestWidth), race.minX);
    TEST_ASSERT_EQUAL_INT(title::artX(title::kRaceCells, hud::kNarrowestWidth) +
                              title::kRaceCells * title::kTile,
                          race.maxX);
    TEST_ASSERT_EQUAL_INT(title::kRaceY, race.minY);
    TEST_ASSERT_EQUAL_INT(title::kRaceY + title::kRaceRows * title::kTile, race.maxY);

    // Nothing between the two blocks: the ROM leaves two tile rows of black.
    TEST_ASSERT_TRUE(inkBox(target, hud::Ink::Cyan,
                            title::kF1Y + title::kF1Rows * title::kTile, title::kRaceY)
                         .empty);
}

void test_the_title_prints_three_skill_levels_and_marks_the_chosen(void) {
    RecordingTarget target;
    title::paint(target, hud::kNarrowestWidth, hud::kNarrowestHeight, 1);

    const int textX = title::centredInBlock(title::kLevelCells, 1, hud::kNarrowestWidth);
    for (int i = 0; i < levels::kLevelCount; ++i) {
        char label[20];
        std::snprintf(label, sizeof(label), "SKILL LEVEL %d", i + 1);
        const int line = findText(target, label);
        TEST_ASSERT_TRUE(line >= 0);
        TEST_ASSERT_EQUAL_INT(textX, target.texts[line].x);
        TEST_ASSERT_EQUAL_INT(title::kLevelY + i * title::kLevelStep, target.texts[line].y);
        TEST_ASSERT_EQUAL_INT(1, target.texts[line].scale);
        // One ink per line, as the ROM paints the whole block in $26.
        TEST_ASSERT_TRUE(target.texts[line].ink == hud::Ink::Red);
    }

    // The selector is the ROM's 8x8 star, one cell left of the line it marks,
    // and it appears once -- beside the chosen line, not beside the others.
    const int chosenY = title::kLevelY + title::kLevelStep + title::kCursorDrop;
    const InkBox star = inkBox(target, hud::Ink::Accent, 0, hud::kNarrowestHeight);
    TEST_ASSERT_TRUE(!star.empty);
    TEST_ASSERT_EQUAL_INT(textX - title::kCursorGap, star.minX);
    TEST_ASSERT_EQUAL_INT(textX - title::kCursorGap + title::kCursor - 1, star.maxX);
    TEST_ASSERT_EQUAL_INT(chosenY, star.minY);
    TEST_ASSERT_EQUAL_INT(chosenY + title::kCursor - 1, star.maxY);

    // Moving the cursor moves the star and nothing else.
    RecordingTarget second;
    title::paint(second, hud::kNarrowestWidth, hud::kNarrowestHeight, 2);
    const InkBox moved = inkBox(second, hud::Ink::Accent, 0, hud::kNarrowestHeight);
    TEST_ASSERT_TRUE(!moved.empty);
    TEST_ASSERT_EQUAL_INT(star.minX, moved.minX);
    TEST_ASSERT_EQUAL_INT(chosenY + title::kLevelStep, moved.minY);
}

void test_the_title_prints_the_session_top_and_the_licence(void) {
    session::forgetTopScore();

    RecordingTarget target;
    title::paint(target, hud::kNarrowestWidth, hud::kNarrowestHeight, 0);

    const int textX = title::centredInBlock(title::kLevelCells, 1, hud::kNarrowestWidth);
    const int label = findText(target, "TOP-");
    TEST_ASSERT_TRUE(label >= 0);
    TEST_ASSERT_EQUAL_INT(textX + title::kLabelInset, target.texts[label].x);
    TEST_ASSERT_EQUAL_INT(title::kTopY, target.texts[label].y);

    // The score starts where the ROM writes its first digit, five cells past the
    // label, and it is the session's own value.
    const int zero = findText(target, "0");
    TEST_ASSERT_TRUE(zero >= 0);
    TEST_ASSERT_EQUAL_INT(textX + title::kScoreInset, target.texts[zero].x);
    TEST_ASSERT_EQUAL_INT(title::kTopY, target.texts[zero].y);

    session::recordScore(12345);
    RecordingTarget scored;
    title::paint(scored, hud::kNarrowestWidth, hud::kNarrowestHeight, 0);
    const int value = findText(scored, "12345");
    TEST_ASSERT_TRUE(value >= 0);
    TEST_ASSERT_EQUAL_INT(textX + title::kScoreInset, scored.texts[value].x);

    // The licence keeps the ROM's row and its white.
    const int licence = findText(target, "1984 NINTENDO");
    TEST_ASSERT_TRUE(licence >= 0);
    TEST_ASSERT_EQUAL_INT(title::kCopyrightY, target.texts[licence].y);
    TEST_ASSERT_TRUE(target.texts[licence].ink == hud::Ink::White);
    TEST_ASSERT_EQUAL_INT(title::centred(title::kCopyrightCells, 1, hud::kNarrowestWidth),
                          target.texts[licence].x);

    session::forgetTopScore();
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
                                       palette::Role::Kerb, palette::Role::Hill};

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

    // The first tone is the default, so `rgb(role)` and `rgb(Tone::Green, role)`
    // have to agree.
    for (palette::Role role : landscape) {
        const palette::Rgb base = palette::rgb(role);
        const palette::Rgb day = palette::rgb(palette::Tone::Green, role);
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

void test_the_car_frames_are_forty_by_thirty_two_and_steer(void) {
    // The scene blits these frames, so the sizes the sprite descriptors use and
    // the bytes the tool packed have to be the same drawing.
    TEST_ASSERT_EQUAL_INT(40, generated::kCarWidth);
    TEST_ASSERT_EQUAL_INT(32, generated::kCarHeight);
    // The frame is the ROM's own assembly: five columns by four rows of 8x8
    // sprites, which is how the OAM dump lays the car out.
    TEST_ASSERT_EQUAL_INT(5, generated::kCarWidth / 8);
    TEST_ASSERT_EQUAL_INT(4, generated::kCarHeight / 8);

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

/// True when `glyph` was drawn at the cell `(x, y)` the band uses.
bool hasCell(const RecordingTarget& target, const char* glyph, int x, int y) {
    for (const RecordingTarget::Text& text : target.texts) {
        if (text.text == glyph && text.x == x && text.y == y) {
            return true;
        }
    }
    return false;
}

/// True when every character of `word` sits on its own cell from `x`, `y`.
bool hasCells(const RecordingTarget& target, const char* word, int x, int y) {
    int cell = 0;
    for (const char* cursor = word; *cursor != '\0'; ++cursor, ++cell) {
        const char one[2] = {*cursor, '\0'};
        if (!hasCell(target, one, x + cell * hud::kCellAdvance, y)) {
            return false;
        }
    }
    return true;
}

void test_hud_columns_fit_the_narrowest_canvas(void) {
    // The map ends at the frame margin and the readouts end before it starts:
    // those two are what pay for the map.
    // The band is inset from the frame and the map ends at the band's own margin,
    // which is the original's composition: the black field stops short of both
    // edges and the map touches its right side.
    TEST_ASSERT_EQUAL_INT(hud::bandRight(hud::kNarrowestWidth) - hud::kMargin,
                          hud::mapX(hud::kNarrowestWidth) + hud::mapWidth(hud::kNarrowestWidth));
    TEST_ASSERT_EQUAL_INT(hud::kNarrowestWidth * 16 / 256, hud::bandLeft(hud::kNarrowestWidth));
    TEST_ASSERT_TRUE(hud::bandLeft(hud::kNarrowestWidth) > 0);
    TEST_ASSERT_TRUE(hud::kScoreLabelX + hud::cellWidth(5) < hud::mapX(hud::kNarrowestWidth));
    TEST_ASSERT_TRUE(hud::kValueCentreX + hud::cellWidth(3) / 2 <= hud::mapX(hud::kNarrowestWidth));

    // The gauge climbs and then runs flat, and the ramp ends before the speed's
    // own columns, which is how the original fits both in the left corner.
    TEST_ASSERT_TRUE(hud::tachBarY(0) > hud::tachBarY(hud::kTachDiagonalBars - 1));
    TEST_ASSERT_EQUAL_INT(hud::tachBarY(hud::kTachDiagonalBars - 1),
                          hud::tachBarY(hud::kTachBars - 1));
    TEST_ASSERT_TRUE(hud::kTachX + hud::kTachDiagonalBars * hud::kTachPitch <=
                     hud::kSpeedRight - hud::kSpeedDigits * hud::kSpeedDigitWidth);
    // The map keeps a block, not a ribbon, at both ends of the range: the
    // original's nine-by-four box is 2.25:1 and this never leaves 1.75:1..3:1.
    TEST_ASSERT_TRUE(hud::mapWidth(240) >= hud::kMapHeight * 7 / 4);
    TEST_ASSERT_TRUE(hud::mapWidth(320) <= hud::kMapHeight * 3);
    TEST_ASSERT_TRUE(hud::mapWidth(320) >= hud::mapWidth(240));
}

void test_hud_band_stays_above_the_road(void) {
    TEST_ASSERT_TRUE(hud::kBandBottom < hud::kNarrowestHeight * road::kHorizonPercent / 100);
    // The original's band is four tile rows at y = 16, with sky above it.
    TEST_ASSERT_EQUAL_INT(16, hud::kBandTop);
    TEST_ASSERT_EQUAL_INT(32, hud::kBandHeight);
    // TIME over SCORE, and both inside the band.
    TEST_ASSERT_TRUE(hud::kTimeLabelY + hud::kGlyphHeight <= hud::kTimeValueY);
    TEST_ASSERT_TRUE(hud::kTimeValueY + hud::kGlyphHeight <= hud::kScoreLabelY);
    TEST_ASSERT_TRUE(hud::kScoreLabelY + hud::kGlyphHeight <= hud::kScoreValueY);
    TEST_ASSERT_TRUE(hud::kScoreValueY + hud::kGlyphHeight <= hud::kBandBottom);
    TEST_ASSERT_TRUE(hud::kSpeedY + hud::kSpeedDigitHeight <= hud::kBandBottom);
    TEST_ASSERT_TRUE(hud::kHighLabelY + hud::kGlyphHeight <= hud::kBandBottom);
    TEST_ASSERT_TRUE(hud::tachBarY(0) >= hud::kBandTop);
    TEST_ASSERT_TRUE(hud::tachBarY(0) + hud::kTachBarHeight <= hud::kBandBottom);
}

void test_hud_columns_still_fit_a_wide_canvas(void) {
    // The map is placed from the frame's right edge and the readouts keep their
    // columns, so a wider frame becomes map and then gap, not a stretched number.
    constexpr int kWide = 320;
    TEST_ASSERT_EQUAL_INT(hud::bandRight(kWide) - hud::kMargin,
                          hud::mapX(kWide) + hud::mapWidth(kWide));
    TEST_ASSERT_TRUE(hud::mapX(kWide) > hud::mapX(hud::kNarrowestWidth));
    TEST_ASSERT_TRUE(hud::mapWidth(kWide) >= hud::mapWidth(hud::kNarrowestWidth));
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

void test_hud_paints_the_band_and_sixteen_bars(void) {
    Race race;
    race.start(gCircuit);
    GearBox box;

    RecordingTarget target;
    hud::paint(target, 240, race, box, mapShape(), 0);

    // The band comes first, inset from both frame edges and below the sky strip.
    TEST_ASSERT_TRUE(target.rects.size() >= static_cast<std::size_t>(1 + hud::kTachBars));
    TEST_ASSERT_EQUAL_INT(hud::bandLeft(240), target.rects[0].x);
    TEST_ASSERT_EQUAL_INT(hud::kBandTop, target.rects[0].y);
    TEST_ASSERT_EQUAL_INT(hud::bandWidth(240), target.rects[0].w);
    TEST_ASSERT_EQUAL_INT(hud::kBandHeight, target.rects[0].h);
    TEST_ASSERT_TRUE(target.rects[0].ink == hud::Ink::Black);

    // Then the bars, where the layout says they go, all dim at a standstill.
    for (int bar = 0; bar < hud::kTachBars; ++bar) {
        const RecordingTarget::Rect& rect = target.rects[1 + bar];
        TEST_ASSERT_EQUAL_INT(hud::column(240, hud::kTachX) + bar * hud::kTachPitch, rect.x);
        TEST_ASSERT_EQUAL_INT(hud::tachBarY(bar), rect.y);
        TEST_ASSERT_EQUAL_INT(hud::kTachBarWidth, rect.w);
        TEST_ASSERT_EQUAL_INT(hud::kTachBarHeight, rect.h);
        TEST_ASSERT_TRUE(rect.ink == hud::Ink::Gray);
    }

    // The row is a staircase, not a straight bar: the leftmost bar starts four
    // pixels below its neighbour, and the ramp is over by the fifth.
    TEST_ASSERT_EQUAL_INT(hud::tachBarY(0) - hud::kTachRise, target.rects[2].y);
    TEST_ASSERT_TRUE(target.rects[1 + hud::kTachBars - 1].y < target.rects[1].y);
    TEST_ASSERT_EQUAL_INT(hud::kTachFlatY, target.rects[1 + hud::kTachDiagonalBars].y);

    // And the readouts exist on their own cells: the gear words, TIME and
    // SCORE, and the unit's two lines.
    TEST_ASSERT_TRUE(hasCells(target, "LOW", hud::column(240, hud::kGearX), hud::kLowLabelY));
    TEST_ASSERT_TRUE(hasCells(target, "HI", hud::column(240, hud::kGearX), hud::kHighLabelY));
    // The unit is art, not text: some pixel of its block has to be drawn at the
    // unit's column, and none of it may run past the block's own width.
    int unitRuns = 0;
    for (const RecordingTarget::Rect& rect : target.rects) {
        if (rect.y < hud::kUnitY || rect.y >= hud::kUnitY + hud::kUnitHeight) {
            continue;
        }
        const int unitX = hud::column(240, hud::kUnitX);
        if (rect.x < unitX || rect.x + rect.w > unitX + hud::kUnitWidth) {
            continue;
        }
        if (rect.ink == hud::Ink::Cyan && rect.h == 1) {
            ++unitRuns;
        }
    }
    TEST_ASSERT_TRUE(unitRuns > 0);
    TEST_ASSERT_TRUE(hasCells(target, "TIME", hud::column(240, hud::kTimeLabelX), hud::kTimeLabelY));
    TEST_ASSERT_TRUE(hasCells(target, "SCORE", hud::column(240, hud::kScoreLabelX), hud::kScoreLabelY));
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
            // bars; one lit early would be a warning light, not a redline.
            TEST_ASSERT_TRUE(bar >= hud::kTachScaleBars - hud::kTachWarmBars);
        } else if (ink == hud::Ink::Gray) {
            ++dim;
        }
    }
    // The scale lights up to `kTachScaleBars`; the rest is the dark over-rev
    // zone the original shows even at full speed.
    TEST_ASSERT_EQUAL_INT(hud::kTachScaleBars - hud::kTachWarmBars, cyan);
    TEST_ASSERT_EQUAL_INT(hud::kTachWarmBars, warm);
    TEST_ASSERT_EQUAL_INT(hud::kTachBars - hud::kTachScaleBars, dim);
}

void test_hud_speed_digits_are_two_tiles_tall_and_right_aligned(void) {
    Race race;
    race.start(gCircuit);
    const GearBox box = gearedToTop();

    RecordingTarget target;
    hud::paintBand(target, 240, race, box);

    // At the top of HI the reading is three digits, so all three columns carry a
    // top segment; the leftmost digit starts where the layout's right edge minus
    // three tiles lands.
    int tops = 0;
    for (const RecordingTarget::Rect& rect : target.rects) {
        if (rect.y == hud::kSpeedY && rect.h == 1 && rect.w == 6 &&
            rect.ink == hud::Ink::Orange) {
            TEST_ASSERT_TRUE(rect.x >= hud::column(240, hud::kSpeedRight) - hud::kSpeedDigits * hud::kSpeedDigitWidth);
            TEST_ASSERT_TRUE(rect.x < hud::column(240, hud::kSpeedRight));
            ++tops;
        }
    }
    TEST_ASSERT_EQUAL_INT(hud::kSpeedDigits, tops);
    // Two tiles tall, measured on the segment extremes: the top row and the
    // bottom one are both drawn for a digit that has them.
    TEST_ASSERT_TRUE(findRect(target, hud::column(240, hud::kSpeedRight) - 8 + 1, hud::kSpeedY) != nullptr);
    TEST_ASSERT_TRUE(findRect(target, hud::column(240, hud::kSpeedRight) - 8 + 1,
                              hud::kSpeedY + hud::kSpeedDigitHeight - 1) != nullptr);
}

void test_hud_gear_tower_lights_the_gear_in_use(void) {
    Race race;
    race.start(gCircuit);

    // Both gear words are always on the band in the original; the lit trapezoid
    // is what says which one is engaged.
    GearBox low;
    RecordingTarget lowTarget;
    hud::paintBand(lowTarget, 240, race, low);

    // LOW's trapezoid points down: its widest row is at the top. The lit one is
    // the salmon the original uses, not a generic red.
    const RecordingTarget::Rect* lowLit =
        findRect(lowTarget, hud::column(240, hud::kGearX), hud::kLowTrapezoidY);
    TEST_ASSERT_TRUE(lowLit != nullptr);
    TEST_ASSERT_EQUAL_INT(hud::kTrapezoidWidest, lowLit->w);
    TEST_ASSERT_EQUAL_INT(1, lowLit->h);
    TEST_ASSERT_TRUE(lowLit->ink == hud::Ink::Orange);
    // And it narrows row by row into a trapezoid, not a rectangle.
    TEST_ASSERT_EQUAL_INT(hud::kTrapezoidWidest - 2,
                          findRect(lowTarget, hud::column(240, hud::kGearX) + 1,
                                   hud::kLowTrapezoidY + 1)->w);

    bool highDim = false;
    bool highLit = false;
    for (const RecordingTarget::Rect& rect : lowTarget.rects) {
        if (rect.x < hud::column(240, hud::kGearX) ||
            rect.x >= hud::column(240, hud::kGearX) + hud::kGearWidth) {
            continue;
        }
        if (rect.y < hud::kHighTrapezoidY ||
            rect.y >= hud::kHighTrapezoidY + hud::kTrapezoidRows) {
            continue;
        }
        highDim = highDim || rect.ink == hud::Ink::Gray;
        highLit = highLit || rect.ink == hud::Ink::Orange;
    }
    TEST_ASSERT_TRUE(highDim);
    TEST_ASSERT_FALSE(highLit);

    const GearBox high = gearedToTop();
    RecordingTarget highTarget;
    hud::paintBand(highTarget, 240, race, high);

    bool lowDim = false;
    bool lowLitHigh = false;
    bool highLitNow = false;
    for (const RecordingTarget::Rect& rect : highTarget.rects) {
        if (rect.x < hud::column(240, hud::kGearX) ||
            rect.x >= hud::column(240, hud::kGearX) + hud::kGearWidth) {
            continue;
        }
        const bool inLow = rect.y >= hud::kLowTrapezoidY &&
                           rect.y < hud::kLowTrapezoidY + hud::kTrapezoidRows;
        const bool inHigh = rect.y >= hud::kHighTrapezoidY &&
                            rect.y < hud::kHighTrapezoidY + hud::kTrapezoidRows;
        if (inLow) {
            lowDim = lowDim || rect.ink == hud::Ink::Gray;
            lowLitHigh = lowLitHigh || rect.ink == hud::Ink::Orange;
        }
        if (inHigh) {
            highLitNow = highLitNow || rect.ink == hud::Ink::Orange;
        }
    }
    TEST_ASSERT_TRUE(lowDim);
    TEST_ASSERT_FALSE(lowLitHigh);
    TEST_ASSERT_TRUE(highLitNow);
    // Only the trapezoids move: the labels keep their rows.
    TEST_ASSERT_TRUE(hasCells(highTarget, "LOW", hud::column(240, hud::kGearX), hud::kLowLabelY));
    TEST_ASSERT_TRUE(hasCells(highTarget, "HI", hud::column(240, hud::kGearX), hud::kHighLabelY));
}

void test_hud_keeps_the_clock_at_zero_when_the_time_is_up(void) {
    // The band no longer says TIME UP -- the scene's banner does, as the
    // original does. What the band must still do is show the dead clock.
    Race race;
    race.start(gCircuit);
    GearBox box;
    race.timeLeftMs = 0;
    race.state = RaceState::TimedOut;

    RecordingTarget target;
    hud::paint(target, 240, race, box, mapShape(), 0);
    TEST_ASSERT_TRUE(hasCells(target, "00", hud::column(240, hud::kValueCentreX) - hud::cellWidth(2) / 2,
                              hud::kTimeValueY));
    TEST_ASSERT_EQUAL_INT(-1, findText(target, "TIME UP"));
}

void test_hud_pause_covers_the_map(void) {
    const minimap::Shape map = mapShape();

    // PAUSE is drawn over the circuit, not over a readout: the map is the one
    // thing the original keeps silent, and covering it says "frozen" without
    // hiding a number the driver might be watching.
    RecordingTarget paused;
    hud::paintMinimap(paused, 240, map, 0, true);
    const int pause = findText(paused, "PAUSE");
    TEST_ASSERT_TRUE(pause >= 0);
    TEST_ASSERT_TRUE(paused.texts[pause].x >= hud::mapX(240));
    TEST_ASSERT_TRUE(paused.texts[pause].x + hud::fontWidth(5, 1) <=
                     hud::mapX(240) + hud::mapWidth(240));

    RecordingTarget running;
    hud::paintMinimap(running, 240, map, 0);
    TEST_ASSERT_EQUAL_INT(-1, findText(running, "PAUSE"));
}

void test_hud_readouts_stay_put_on_a_wider_frame(void) {
    Race race;
    race.start(gCircuit);
    GearBox box;

    RecordingTarget narrow;
    RecordingTarget wide;
    hud::paint(narrow, 240, race, box, mapShape(), 0);
    hud::paint(wide, 320, race, box, mapShape(), 0);

    // The readouts keep the original's columns; the extra width goes to the map,
    // and then to the gap between the readouts and it.
    TEST_ASSERT_TRUE(hasCells(wide, "SCORE", hud::column(320, hud::kScoreLabelX), hud::kScoreLabelY));
    TEST_ASSERT_TRUE(hasCells(wide, "TIME", hud::column(320, hud::kTimeLabelX), hud::kTimeLabelY));
    TEST_ASSERT_TRUE(hasCells(narrow, "SCORE", hud::column(240, hud::kScoreLabelX), hud::kScoreLabelY));
    TEST_ASSERT_TRUE(hasCells(narrow, "TIME", hud::column(240, hud::kTimeLabelX), hud::kTimeLabelY));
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
    // ends are cyan -- the original's own finish marker -- and the bar is
    // perpendicular to the direction the lap leaves the line in.
    const minimap::StartMarker start = minimap::startMarker(map);
    const int alongX = start.dx == 0 ? 0 : (start.dx > 0 ? 1 : -1);
    const int alongY = start.dy == 0 ? 0 : (start.dy > 0 ? 1 : -1);
    for (int step = -2; step <= 2; ++step) {
        const RecordingTarget::Rect* mark =
            findRect(target, lineX - alongY * step, lineY + alongX * step);
        TEST_ASSERT_TRUE(mark != nullptr);
        TEST_ASSERT_EQUAL_INT(1, mark->w);
        TEST_ASSERT_EQUAL_INT(1, mark->h);
        TEST_ASSERT_TRUE(mark->ink == hud::Ink::Cyan);
    }

    // The car's dot is white at its own outline point, and the loop is the
    // band's orange.
    const int dotX = hud::mapColumn(frame, map.x[7], 240);
    const int dotY = hud::mapRow(frame, map.y[7]);
    const RecordingTarget::Rect* dot = findRect(target, dotX - 1, dotY - 1);
    TEST_ASSERT_TRUE(dot != nullptr);
    TEST_ASSERT_TRUE(dot->ink == hud::Ink::White);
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
    RUN_TEST(test_the_finish_lets_the_car_drive_away);
    RUN_TEST(test_start_ends_the_departure_at_once);
    RUN_TEST(test_the_presentation_hold_arms_the_lights_when_it_ends);
    RUN_TEST(test_the_circuit_screen_draws_the_frame_the_loop_and_the_name);

    RUN_TEST(test_the_three_levels_run_five_circuits_each_and_overlap);
    RUN_TEST(test_a_circuit_s_slot_inside_a_level_is_where_the_race_starts_from);
    RUN_TEST(test_the_ten_circuits_are_ten_different_roads);
    RUN_TEST(test_the_clock_and_the_traffic_tighten_with_the_circuit_index);
    RUN_TEST(test_the_title_clears_the_frame_and_stays_inside_it);
    RUN_TEST(test_the_title_draws_the_rom_banner_with_its_notch);
    RUN_TEST(test_the_title_logotypes_are_the_roms_tiles_not_text);
    RUN_TEST(test_the_title_prints_three_skill_levels_and_marks_the_chosen);
    RUN_TEST(test_the_title_prints_the_session_top_and_the_licence);
    RUN_TEST(test_the_minimap_walks_the_circuit_into_a_landscape_box);
    RUN_TEST(test_the_minimap_outline_is_a_closed_walk_that_the_car_follows);
    RUN_TEST(test_every_tone_is_on_the_rgb332_grid_and_day_is_the_base);
    RUN_TEST(test_the_ten_circuits_spread_the_four_tones);
    RUN_TEST(test_the_rival_tiers_are_five_and_shrink_in_order);
    RUN_TEST(test_the_car_frames_are_forty_by_thirty_two_and_steer);

    RUN_TEST(test_hud_columns_fit_the_narrowest_canvas);
    RUN_TEST(test_hud_band_stays_above_the_road);
    RUN_TEST(test_hud_columns_still_fit_a_wide_canvas);
    RUN_TEST(test_hud_paints_the_band_and_sixteen_bars);
    RUN_TEST(test_hud_tachometer_lights_from_the_left_and_warms_at_the_top);
    RUN_TEST(test_hud_gear_tower_lights_the_gear_in_use);
    RUN_TEST(test_hud_speed_digits_are_two_tiles_tall_and_right_aligned);
    RUN_TEST(test_hud_keeps_the_clock_at_zero_when_the_time_is_up);
    RUN_TEST(test_hud_pause_covers_the_map);
    RUN_TEST(test_hud_readouts_stay_put_on_a_wider_frame);
    RUN_TEST(test_hud_minimap_marks_the_start_finish_line);

    return UNITY_END();
}
