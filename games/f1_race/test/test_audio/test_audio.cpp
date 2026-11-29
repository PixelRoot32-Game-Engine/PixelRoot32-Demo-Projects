/*
 * The voice budget: the one audio rule that can be checked without ears.
 *
 * A crash and an engine note want the same four SFX voices, and the engine wants
 * one of them every few frames for as long as the car is moving. Nothing in the
 * engine arbitrates between them by intent -- its subpool steals blindly -- so
 * the only way a crash is guaranteed to be heard is if the demo refuses its own
 * ambient sound while an essential one is ringing. That is a table and two
 * clocks, which is exactly the kind of rule this suite can run in microseconds.
 *
 * The engine note is re-fired rather than held as one looped voice: a looping
 * SFX event returns no handle (`AudioEngine::playEvent` returns `void`), so a
 * demo could start it and never name it again to stop it. Re-firing costs one
 * admission test per note, and that test is the one that keeps the crash loud.
 */
#include <cstdint>

#include <unity.h>

#include "game/rules/AudioCues.h"

namespace {

using f1::audio_cues::Cue;
using f1::audio_cues::CuePriority;
using f1::audio_cues::CueVerdict;

std::int32_t verdictOf(Cue cue, const f1::audio_cues::SfxBudget& budget) {
    return static_cast<std::int32_t>(f1::audio_cues::admitCue(cue, budget));
}

std::int32_t tierOf(Cue cue) {
    return static_cast<std::int32_t>(f1::audio_cues::priorityOf(cue));
}

namespace cues = f1::audio_cues;

// --- The partition -----------------------------------------------------------

void test_a_crash_is_essential_and_the_engine_is_ambient(void) {
    // Given the two sounds that can compete for a voice,
    // When  their tiers are asked for,
    // Then  the ones the player must never miss are Essential and the one that
    //       can afford to be skipped is Ambient. Everything else in the table
    //       is the same claim about the same two tiers.
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CuePriority::Essential),
                            tierOf(Cue::Crash));
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CuePriority::Essential),
                            tierOf(Cue::Lap));
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CuePriority::Essential),
                            tierOf(Cue::Finish));
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CuePriority::Ambient),
                            tierOf(Cue::Engine));
}

void test_an_essential_cue_plays_with_every_voice_taken(void) {
    // Given a step that has already demanded all four SFX voices,
    f1::audio_cues::SfxBudget spent;
    spent.frameVoiceLoad = cues::kSfxVoiceCount;

    // When  a crash and an engine note ask for a voice,
    // Then  the crash is admitted anyway -- the engine's own steal picks a loser
    //       and that is the accepted case -- while the engine is refused.
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CueVerdict::Play),
                            verdictOf(Cue::Crash, spent));
    TEST_ASSERT_EQUAL_INT32(
        static_cast<std::int32_t>(CueVerdict::RefusedNoVoice),
        verdictOf(Cue::Engine, spent));
}

// --- The quiet window --------------------------------------------------------

void test_a_crash_is_heard_even_while_the_engine_is_still_ringing(void) {
    // Given the engine admitted this step,
    f1::audio_cues::SfxBudget budget;
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CueVerdict::Play),
                            verdictOf(Cue::Engine, budget));
    budget = cues::chargeCue(budget, Cue::Engine);

    // When  a crash lands on the same step,
    // Then  the crash is admitted and the engine is not -- this is the whole
    //       point of the split: a crash cannot be masked by the engine.
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CueVerdict::Play),
                            verdictOf(Cue::Crash, budget));
    budget = cues::chargeCue(budget, Cue::Crash);
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CueVerdict::RefusedQuiet),
                            verdictOf(Cue::Engine, budget));
}

void test_charging_an_essential_cue_closes_the_window_for_exactly_its_length(void) {
    // Given a crash that has just been charged,
    f1::audio_cues::SfxBudget budget;
    budget = cues::chargeCue(budget, Cue::Crash);
    TEST_ASSERT_EQUAL_UINT16(cues::kEssentialQuietMs, budget.ambientQuietMs);

    // When  one millisecond less than the window has passed,
    budget = cues::ageBudget(budget, cues::kEssentialQuietMs - 1u);

    // Then  the engine is still refused, and one millisecond later it is not:
    //       the window is exact, not merely approximately long.
    TEST_ASSERT_EQUAL_UINT16(1, budget.ambientQuietMs);
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CueVerdict::RefusedQuiet),
                            verdictOf(Cue::Engine, budget));

    budget = cues::ageBudget(budget, 1);
    TEST_ASSERT_EQUAL_UINT16(0, budget.ambientQuietMs);
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CueVerdict::Play),
                            verdictOf(Cue::Engine, budget));
}

void test_the_ambient_tier_holds_one_voice_at_a_time(void) {
    // Given an engine note that has just been charged,
    f1::audio_cues::SfxBudget budget;
    budget = cues::chargeCue(budget, Cue::Engine);
    TEST_ASSERT_EQUAL_UINT16(cues::kAmbientHoldMs, budget.ambientBusyMs);

    // When  the gearbox asks for the next note inside the hold,
    // Then  it is refused, and it is refused for being busy rather than for
    //       being quiet -- the two reasons have to stay distinguishable or a
    //       crash and a refire would look the same in a debug log.
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CueVerdict::RefusedBusy),
                            verdictOf(Cue::Engine, budget));

    budget = cues::ageBudget(budget, cues::kAmbientHoldMs);
    TEST_ASSERT_EQUAL_INT32(static_cast<std::int32_t>(CueVerdict::Play),
                            verdictOf(Cue::Engine, budget));
}

// --- The engine note ---------------------------------------------------------

void test_the_tier_hold_never_swallows_a_refire_the_gearbox_asked_for(void) {
    // Given every speed the car can show, as a share of HI's top,
    for (int percent = 0; percent <= 100; ++percent) {
        // When  the engine's own refire period is asked for,
        const std::uint16_t refire = cues::engineRefireMs(percent);

        // Then  it is strictly longer than the tier's hold, so the Ambient cap
        //       can only ever bound the tier -- never silence a legitimate
        //       note. A shorter period would make the engine stutter at the
        //       top of the range, which is where it is least acceptable.
        TEST_ASSERT_GREATER_THAN_UINT16(cues::kAmbientHoldMs, refire);
        TEST_ASSERT_GREATER_THAN_UINT16(cues::kEngineNoteMs, refire);
    }
}

void test_the_engine_note_is_shorter_than_the_hold_that_covers_it(void) {
    // Given the one Ambient cue the demo has,
    // When  its length is compared with the tier's hold,
    // Then  the hold outlives the note, which is what makes "one live Ambient
    //       voice" true by construction rather than by counting.
    TEST_ASSERT_GREATER_THAN_UINT16(cues::kEngineNoteMs, cues::kAmbientHoldMs);
}

void test_the_refire_period_falls_as_the_car_goes_faster(void) {
    // Given a standstill and the top of the range,
    // When  both periods are asked for,
    // Then  idling fires slower than the top end, nothing between is faster
    //       than the top end, and the two ends are the authored numbers.
    TEST_ASSERT_EQUAL_UINT16(cues::kEngineRefireIdleMs, cues::engineRefireMs(0));
    TEST_ASSERT_EQUAL_UINT16(cues::kEngineRefireTopMs, cues::engineRefireMs(100));

    std::uint16_t previous = cues::engineRefireMs(0);
    for (int percent = 1; percent <= 100; ++percent) {
        const std::uint16_t refire = cues::engineRefireMs(percent);
        TEST_ASSERT_TRUE(refire <= previous);
        previous = refire;
    }
}

void test_the_engine_pitch_rises_with_speed(void) {
    // Given a standstill, LOW's ceiling and the top of the range,
    // When  the engine's pitch is asked for,
    // Then  it rises from idle to the top end and LOW's ceiling sits between
    //       them -- a gear change that buys speed is audible as a change of
    //       note, not only as a number on the band.
    TEST_ASSERT_EQUAL_INT32(cues::kEngineIdleHz, cues::engineHz(0));
    TEST_ASSERT_EQUAL_INT32(cues::kEngineTopHz, cues::engineHz(100));

    const int lowTop = 9 * 100 / 20;   // LOW's top as a share of HI's, GearBox
    const int lowHz = cues::engineHz(lowTop);
    TEST_ASSERT_GREATER_THAN_INT32(cues::kEngineIdleHz, lowHz);
    TEST_ASSERT_GREATER_THAN_INT32(lowHz, cues::kEngineTopHz);

    int previous = cues::engineHz(0);
    for (int percent = 1; percent <= 100; ++percent) {
        const int hz = cues::engineHz(percent);
        TEST_ASSERT_TRUE(hz >= previous);
        previous = hz;
    }
}

void test_a_share_outside_the_gauge_is_clamped_rather_than_extrapolated(void) {
    // Given a caller that hands in a percentage the HUD cannot produce,
    // When  the pitch and the period are asked for,
    // Then  both answer at the end of their range instead of running past it:
    //       an out-of-range reading must never be louder or faster than the
    //       top end it is supposed to describe.
    TEST_ASSERT_EQUAL_INT32(cues::engineHz(0), cues::engineHz(-40));
    TEST_ASSERT_EQUAL_INT32(cues::engineHz(100), cues::engineHz(250));
    TEST_ASSERT_EQUAL_UINT16(cues::engineRefireMs(0), cues::engineRefireMs(-40));
    TEST_ASSERT_EQUAL_UINT16(cues::engineRefireMs(100), cues::engineRefireMs(250));
}

// --- The one-shot clocks -----------------------------------------------------

void test_every_one_shot_has_a_nonzero_cooldown_and_the_engine_has_none(void) {
    // Given every cue in the table,
    // When  its cooldown row is read,
    // Then  every one-shot throttles itself while the engine's row is zero --
    //       the engine is paced by the gearbox (`engineRefireMs`), and a fixed
    //       row here would either swallow notes at the top end or leave gaps at
    //       the bottom.
    TEST_ASSERT_GREATER_THAN_UINT16(0, cues::cooldownMsFor(Cue::Crash));
    TEST_ASSERT_GREATER_THAN_UINT16(0, cues::cooldownMsFor(Cue::Lap));
    TEST_ASSERT_GREATER_THAN_UINT16(0, cues::cooldownMsFor(Cue::Finish));
    TEST_ASSERT_EQUAL_UINT16(0, cues::cooldownMsFor(Cue::Engine));

    // And the engine still has a period: zero here is not "no throttle".
    TEST_ASSERT_GREATER_THAN_UINT16(0, cues::engineRefireMs(0));
}

void test_a_cooldown_ages_to_zero_and_cannot_wrap_past_it(void) {
    // Given a cooldown and a step longer than it,
    // When  the step is aged in,
    // Then  the remainder lands exactly on zero. An unsigned subtraction would
    //       wrap to a huge number and silence the cue for about an hour.
    TEST_ASSERT_EQUAL_UINT16(484, cues::ageCooldown(500, 16));
    TEST_ASSERT_EQUAL_UINT16(0, cues::ageCooldown(30, 30));
    TEST_ASSERT_EQUAL_UINT16(0, cues::ageCooldown(30, 1000));
    TEST_ASSERT_TRUE(cues::cueAllowed(0));
    TEST_ASSERT_FALSE(cues::cueAllowed(1));
}

void test_one_step_clears_the_voice_load_and_ages_both_tier_clocks(void) {
    // Given a step where one of each tier played,
    f1::audio_cues::SfxBudget budget;
    budget = cues::chargeCue(budget, Cue::Crash);
    budget = cues::chargeCue(budget, Cue::Engine);
    TEST_ASSERT_EQUAL_UINT8(2, budget.frameVoiceLoad);

    // When  a frame with no elapsed time passes,
    budget = cues::ageBudget(budget, 0);

    // Then  the voice load -- demands of THIS step -- is gone, while the tier
    //       clocks are untouched. Ageing the load instead of clearing it would
    //       make a busy frame refuse the next frame's crash.
    TEST_ASSERT_EQUAL_UINT8(0, budget.frameVoiceLoad);
    TEST_ASSERT_EQUAL_UINT16(cues::kEssentialQuietMs, budget.ambientQuietMs);
    TEST_ASSERT_EQUAL_UINT16(cues::kAmbientHoldMs, budget.ambientBusyMs);

    // And a frame with time in it moves both clocks by exactly that.
    budget = cues::ageBudget(budget, 10);
    TEST_ASSERT_EQUAL_UINT16(cues::kEssentialQuietMs - 10, budget.ambientQuietMs);
    TEST_ASSERT_EQUAL_UINT16(cues::kAmbientHoldMs - 10, budget.ambientBusyMs);
}

void test_a_finish_costs_two_voices_and_the_rest_one_each(void) {
    // Given the one cue that is layered -- a rising figure over a low thump --
    // When  every cue's voice cost is read,
    // Then  only the finish costs two, so the step load models what actually
    //       reaches the subpool.
    TEST_ASSERT_EQUAL_UINT8(2, cues::voiceCostFor(Cue::Finish));
    TEST_ASSERT_EQUAL_UINT8(1, cues::voiceCostFor(Cue::Crash));
    TEST_ASSERT_EQUAL_UINT8(1, cues::voiceCostFor(Cue::Lap));
    TEST_ASSERT_EQUAL_UINT8(1, cues::voiceCostFor(Cue::Engine));
}

void test_a_cue_past_the_end_of_the_table_answers_safely(void) {
    // Given a cue number no caller can produce,
    // When  the table functions are asked for it,
    // Then  they clamp to the first row instead of reading past the table --
    //       the same choice `Wanted.h` makes for its own lookup, and for the
    //       same reason: a wrong-but-mild answer beats undefined behaviour.
    const Cue past = static_cast<Cue>(static_cast<std::uint8_t>(Cue::Count) + 3);
    TEST_ASSERT_EQUAL_INT32(tierOf(Cue::Engine), tierOf(past));
    TEST_ASSERT_EQUAL_UINT16(cues::cooldownMsFor(Cue::Engine),
                             cues::cooldownMsFor(past));
    TEST_ASSERT_EQUAL_UINT8(cues::voiceCostFor(Cue::Engine),
                            cues::voiceCostFor(past));
}

} // namespace

void setUp(void) {}
void tearDown(void) {}

int main(int, char**) {
    UNITY_BEGIN();

    RUN_TEST(test_a_crash_is_essential_and_the_engine_is_ambient);
    RUN_TEST(test_an_essential_cue_plays_with_every_voice_taken);
    RUN_TEST(test_a_crash_is_heard_even_while_the_engine_is_still_ringing);
    RUN_TEST(test_charging_an_essential_cue_closes_the_window_for_exactly_its_length);
    RUN_TEST(test_the_ambient_tier_holds_one_voice_at_a_time);
    RUN_TEST(test_the_tier_hold_never_swallows_a_refire_the_gearbox_asked_for);
    RUN_TEST(test_the_engine_note_is_shorter_than_the_hold_that_covers_it);
    RUN_TEST(test_the_refire_period_falls_as_the_car_goes_faster);
    RUN_TEST(test_the_engine_pitch_rises_with_speed);
    RUN_TEST(test_a_share_outside_the_gauge_is_clamped_rather_than_extrapolated);
    RUN_TEST(test_every_one_shot_has_a_nonzero_cooldown_and_the_engine_has_none);
    RUN_TEST(test_a_cooldown_ages_to_zero_and_cannot_wrap_past_it);
    RUN_TEST(test_one_step_clears_the_voice_load_and_ages_both_tier_clocks);
    RUN_TEST(test_a_finish_costs_two_voices_and_the_rest_one_each);
    RUN_TEST(test_a_cue_past_the_end_of_the_table_answers_safely);

    return UNITY_END();
}
