/*
 * How the native binary decides where to open.
 *
 * The demo boots on the title, which is what a player gets. But the profile
 * window only starts once a race is running, and the native window is not
 * something a script can press Start in -- so the binary needs a way to enter a
 * race from its command line. That parse is a rule like any other: no engine, no
 * argv beyond plain strings, and the whole grammar here.
 *
 * The flags are parsed rather than compiled in because every alternative (an
 * env var read inside the scene, a key held at boot) puts the decision where
 * nobody can test it.
 */
#include <cstdint>
#include <initializer_list>

#include <unity.h>

#include "game/rules/Launch.h"

namespace {

using namespace f1;

/// Parses a command line built from `args`, with the binary's own name first.
launch::Request parseLine(std::initializer_list<const char*> args) {
    const char* argv[8] = {"f1_race"};
    int argc = 1;
    for (const char* arg : args) {
        if (argc < 8) {
            argv[argc++] = arg;
        }
    }
    return launch::parse(argc, argv);
}

// --- Where the demo opens ----------------------------------------------------

void test_the_demo_opens_on_the_title_by_default(void) {
    const launch::Request request = parseLine({});
    TEST_ASSERT_FALSE(request.race);
    TEST_ASSERT_EQUAL_INT(0, request.level);
}

void test_race_starts_the_first_level_on_the_road(void) {
    const launch::Request request = parseLine({"--race"});
    TEST_ASSERT_TRUE(request.race);
    TEST_ASSERT_EQUAL_INT(0, request.level);
}

// --- Picking a level ---------------------------------------------------------

void test_level_picks_a_level_and_implies_a_race(void) {
    // The level is written the way the title writes it, 1-based, and comes out
    // 0-based like every other index in the demo.
    const launch::Request second = parseLine({"--level", "2"});
    TEST_ASSERT_TRUE(second.race);
    TEST_ASSERT_EQUAL_INT(1, second.level);

    const launch::Request third = parseLine({"--level", "3"});
    TEST_ASSERT_TRUE(third.race);
    TEST_ASSERT_EQUAL_INT(levels::kLevelCount - 1, third.level);
}

void test_a_level_number_outside_the_table_is_clamped(void) {
    // A number the table cannot hold is a typo, not a reason to refuse to start:
    // the tool is here to profile, and the nearest level profiles the same code.
    const launch::Request below = parseLine({"--level", "0"});
    TEST_ASSERT_TRUE(below.race);
    TEST_ASSERT_EQUAL_INT(0, below.level);

    const launch::Request negative = parseLine({"--level", "-4"});
    TEST_ASSERT_TRUE(negative.race);
    TEST_ASSERT_EQUAL_INT(0, negative.level);

    const launch::Request above = parseLine({"--level", "9"});
    TEST_ASSERT_TRUE(above.race);
    TEST_ASSERT_EQUAL_INT(levels::kLevelCount - 1, above.level);
}

void test_a_level_flag_without_a_usable_number_is_ignored(void) {
    // Nothing to pick means nothing was asked for: opening on the title is the
    // honest answer, not level 1 with a race nobody requested.
    const launch::Request missing = parseLine({"--level"});
    TEST_ASSERT_FALSE(missing.race);

    const launch::Request text = parseLine({"--level", "night"});
    TEST_ASSERT_FALSE(text.race);
}

// --- Arguments that are not ours ---------------------------------------------

void test_arguments_the_tool_does_not_know_are_left_alone(void) {
    // The window, SDL and any wrapper may put their own words on the line; the
    // parser reads its two flags and steps over the rest.
    const launch::Request onlyJunk = parseLine({"--fullscreen", "-v"});
    TEST_ASSERT_FALSE(onlyJunk.race);

    const launch::Request racePlusJunk = parseLine({"--fullscreen", "--race", "-v"});
    TEST_ASSERT_TRUE(racePlusJunk.race);
    TEST_ASSERT_EQUAL_INT(0, racePlusJunk.level);
}

} // namespace

void setUp(void) {}
void tearDown(void) {}

int main(int, char**) {
    UNITY_BEGIN();

    RUN_TEST(test_the_demo_opens_on_the_title_by_default);
    RUN_TEST(test_race_starts_the_first_level_on_the_road);
    RUN_TEST(test_level_picks_a_level_and_implies_a_race);
    RUN_TEST(test_a_level_number_outside_the_table_is_clamped);
    RUN_TEST(test_a_level_flag_without_a_usable_number_is_ignored);
    RUN_TEST(test_arguments_the_tool_does_not_know_are_left_alone);

    return UNITY_END();
}
