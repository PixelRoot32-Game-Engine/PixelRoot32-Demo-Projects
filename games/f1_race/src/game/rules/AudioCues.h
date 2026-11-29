/**
 * @file AudioCues.h
 * @brief What the race sounds like, as a table and two clocks -- engine-free.
 *
 * Two sounds want the same four SFX voices: the engine, which wants one of them
 * every few frames for as long as the car moves, and a crash, which happens once
 * and matters more. The engine does not arbitrate by intent -- its SFX subpool
 * steals blindly when it is full -- so "a crash is never masked by the engine" is
 * only true if the demo refuses its own ambient sound while an essential one is
 * ringing. That is this header: a priority per cue, a shared step budget, and the
 * ageing rules that make the budget decrement instead of stick.
 *
 * The engine note is re-fired from the Ambient tier rather than held as one
 * looped voice because `AudioEngine::playEvent` returns `void`: a looping SFX
 * event gives its owner no handle to stop it again, so a demo that started one
 * could only ever be silenced by a steal. Re-firing costs one admission test per
 * note, and `engineRefireMs` is the gearbox's number, not a fixed cooldown row.
 *
 * Everything here is integers and no engine header, which is what lets
 * `host_test` compile it (see `platformio.ini`'s `build_src_filter`) and what
 * makes the budget checkable at all: on a board without a console, a wrong mix
 * says nothing.
 */
#pragma once

#include <cstdint>

namespace f1::audio_cues {

/// Every one-shot and ambient sound the race can make. `Engine` is a row here
/// even though its throttle comes from `engineRefireMs` and not from the
/// one-shot table: the partition, the voice cost and the admission gate are one
/// table, and splitting the engine out would be a second gate that could drift.
enum class Cue : std::uint8_t {
    Engine = 0,   ///< Ambient: the note that follows the gearbox.
    Crash,        ///< Essential: a rival has just cost the player four seconds.
    Lap,          ///< Essential: the line was crossed.
    Finish,       ///< Essential: both laps are done.
    Beep,         ///< Essential: one second of the start lights.
    Count
};

/// Two tiers, and only two: the demo has no cue in between. `Ambient` is the
/// only tier that can be REFUSED rather than merely throttled.
enum class CuePriority : std::uint8_t { Essential = 0, Ambient };

/// Why a cue was or was not admitted. Kept distinct so a log (or a test) can
/// tell "the mix is deliberately quiet" from "there was no voice left".
enum class CueVerdict : std::uint8_t {
    Play = 0,
    RefusedQuiet,     ///< An Essential cue played recently: its window is open.
    RefusedBusy,      ///< The Ambient tier's one voice is still held.
    RefusedNoVoice,   ///< Admitting it would pass the subpool.
};

/// A copy of `ApuCore::SFX_VOICE_COUNT`, which this header cannot include: the
/// rules layer has no engine headers (that is what `host_test` builds). Four is
/// the number the partition has had since the 8-voice pool was introduced.
inline constexpr std::uint8_t kSfxVoiceCount = 4;

/**
 * @brief How long an Essential cue keeps the Ambient tier quiet, in ms.
 *
 * Set to the crash's own length: the engine must not resume on top of a crash
 * that is still audible. Shorter and the mix apologises for the crash with a
 * motor note; longer and a player who crashed and recovered hears a dead engine
 * for no reason they can see.
 */
inline constexpr std::uint16_t kEssentialQuietMs = 350;

/// One engine note, in ms. Short enough that the fastest refire below leaves a
/// gap rather than a drone, long enough to read as a firing note.
inline constexpr std::uint16_t kEngineNoteMs = 45;

/**
 * @brief How long the Ambient tier holds its one voice after it plays, in ms.
 *
 * Slightly longer than the note itself, so the tier is capped at one live voice
 * by construction instead of by counting the subpool -- the engine reports
 * nothing about which slot a cue took. Strictly shorter than the fastest refire,
 * so the cap can only ever bound the tier: it can never swallow a note the
 * gearbox asked for.
 */
inline constexpr std::uint16_t kAmbientHoldMs = kEngineNoteMs + 5;

/// The engine at a standstill, in Hz: a slow putter, not a rumble.
inline constexpr int kEngineIdleHz = 52;

/// The engine at HI's ceiling, in Hz. Loud in pitch rather than in volume, so
/// the note cuts through the road noise without raising the mix.
inline constexpr int kEngineTopHz = 196;

/// Refire period at a standstill, in ms: the putter of a car waiting at the
/// line. The slowest the engine notes ever come.
inline constexpr std::uint16_t kEngineRefireIdleMs = 140;

/// Refire period at HI's ceiling, in ms: about eighteen notes a second, fast
/// enough to buzz and still slower than the tier's hold (see above).
inline constexpr std::uint16_t kEngineRefireTopMs = 55;

static_assert(kAmbientHoldMs > kEngineNoteMs,
              "the Ambient hold must outlive the note it covers, or two voices can be live");
static_assert(kEngineRefireTopMs > kAmbientHoldMs,
              "the fastest refire must outlive the hold, or the tier cap would stutter the engine");
static_assert(kEngineRefireIdleMs > kEngineRefireTopMs,
              "the engine must fire faster as the car goes faster, not slower");
static_assert(kEssentialQuietMs >= kAmbientHoldMs,
              "an Essential cue's window must cover the whole Ambient tier, hold included");
static_assert(kEngineTopHz > kEngineIdleHz,
              "the engine's pitch has to rise with speed, not fall");

/**
 * @brief How long this cue must wait before it may be heard again, in ms.
 *
 * Zero for `Engine` on purpose: a fixed row cannot follow a gearbox, so the
 * engine's clock is written from `engineRefireMs` every time it fires. Every
 * one-shot row is non-zero -- a zero row would throttle nothing, since
 * `cueAllowed(0)` is always true.
 */
inline std::uint16_t cooldownMsFor(Cue cue) {
    // Row per Cue, in milliseconds, in the order of the enum.
    static constexpr std::uint16_t kCooldownMs[static_cast<std::uint8_t>(Cue::Count)] = {
        /* Engine */ 0,
        /* Crash  */ 300,
        /* Lap    */ 250,
        /* Finish */ 1000,
        /* Beep   */ 200,
    };
    const std::uint8_t index = static_cast<std::uint8_t>(cue);
    // Clamped, not asserted: a cue no caller can produce still has to answer
    // something, and the mildest row is a safer wrong answer than reading past
    // the table.
    if (index >= static_cast<std::uint8_t>(Cue::Count)) {
        return kCooldownMs[0];
    }
    return kCooldownMs[index];
}

/// @return `true` only when `remainingMs == 0`.
inline bool cueAllowed(std::uint16_t remainingMs) { return remainingMs == 0; }

/// `remainingMs - dtMs`, saturating at zero -- a step whose `dtMs` outlives the
/// remaining cooldown must land exactly at zero, never wrap past it on an
/// unsigned type.
inline std::uint16_t ageCooldown(std::uint16_t remainingMs, unsigned long dtMs) {
    if (dtMs >= remainingMs) {
        return 0;
    }
    return static_cast<std::uint16_t>(remainingMs - dtMs);
}

/// @brief Which tier this cue belongs to. Clamped like `cooldownMsFor`.
inline CuePriority priorityOf(Cue cue) {
    static constexpr CuePriority kPriority[static_cast<std::uint8_t>(Cue::Count)] = {
        /* Engine */ CuePriority::Ambient,
        /* Crash  */ CuePriority::Essential,
        /* Lap    */ CuePriority::Essential,
        /* Finish */ CuePriority::Essential,
        /* Beep   */ CuePriority::Essential,
    };
    const std::uint8_t index = static_cast<std::uint8_t>(cue);
    if (index >= static_cast<std::uint8_t>(Cue::Count)) {
        return kPriority[0];
    }
    return kPriority[index];
}

/**
 * @brief How many of the four SFX voices this cue costs.
 *
 * The finish is layered -- a rising figure over a low thump -- so it costs two;
 * everything else is one voice. The cost exists so the step load models what
 * actually reaches the subpool, not how many calls were made.
 */
inline std::uint8_t voiceCostFor(Cue cue) {
    return cue == Cue::Finish ? 2 : 1;
}

/**
 * @brief The SFX subpool as this demo sees it, for one frame.
 *
 * ONE step-load counter and TWO ageing clocks, deliberately not a model of the
 * four physical slots: the engine reports nothing back about which slot a cue
 * landed on or when it was stolen, so a slot model would drift the first time it
 * guessed wrong.
 */
struct SfxBudget {
    /// Voices demanded so far THIS frame. Cleared every frame by `ageBudget` --
    /// it cannot see a crash that started three frames ago, and that gap is
    /// exactly what `ambientQuietMs` covers.
    std::uint8_t frameVoiceLoad = 0;
    /// Armed to `kEssentialQuietMs` by every admitted Essential cue. No Ambient
    /// cue is admitted while this reads non-zero.
    std::uint16_t ambientQuietMs = 0;
    /// Armed to `kAmbientHoldMs` by every admitted Ambient cue. The tier's voice
    /// cap: because the hold outlives the longest Ambient event, two Ambient
    /// voices can never be live at once.
    std::uint16_t ambientBusyMs = 0;
};

/**
 * @brief May this cue play, against the budget as it stands before this frame's
 *        cues are charged?
 *
 * @return `Essential` is always `Play`: at 4/4 a fifth Essential demand is still
 *         admitted and the engine's own blind steal picks the loser, an accepted
 *         case rather than one this function tries to prevent -- refusing a
 *         crash would be worse than losing a less important sound. `Ambient` is
 *         `RefusedQuiet` while the Essential window is open, then `RefusedBusy`
 *         while the tier's voice is held, then subject to the voice test that
 *         every cue shares.
 */
inline CueVerdict admitCue(Cue cue, const SfxBudget& budget) {
    const CuePriority priority = priorityOf(cue);
    if (priority == CuePriority::Essential) {
        return CueVerdict::Play;
    }
    if (budget.ambientQuietMs > 0) {
        return CueVerdict::RefusedQuiet;
    }
    if (budget.ambientBusyMs > 0) {
        return CueVerdict::RefusedBusy;
    }
    const std::uint16_t projected = static_cast<std::uint16_t>(
        budget.frameVoiceLoad + voiceCostFor(cue));
    if (projected > kSfxVoiceCount) {
        return CueVerdict::RefusedNoVoice;
    }
    return CueVerdict::Play;
}

/// Charge an admitted cue: its cost onto the frame's load, and its tier's clock
/// re-armed. The caller must have checked `admitCue`; this does not re-check.
inline SfxBudget chargeCue(SfxBudget budget, Cue cue) {
    budget.frameVoiceLoad = static_cast<std::uint8_t>(
        budget.frameVoiceLoad + voiceCostFor(cue));
    if (priorityOf(cue) == CuePriority::Essential) {
        budget.ambientQuietMs = kEssentialQuietMs;
    } else {
        budget.ambientBusyMs = kAmbientHoldMs;
    }
    return budget;
}

/// One frame of ageing: the step load is CLEARED, never aged, so a busy frame
/// cannot refuse the next frame's crash; the two tier clocks age towards zero.
inline SfxBudget ageBudget(SfxBudget budget, unsigned long dtMs) {
    budget.frameVoiceLoad = 0;
    budget.ambientQuietMs = ageCooldown(budget.ambientQuietMs, dtMs);
    budget.ambientBusyMs = ageCooldown(budget.ambientBusyMs, dtMs);
    return budget;
}

/**
 * @brief The engine's pitch for a share of HI's top, in Hz.
 * @param percentOfTop `GearBox::percentOfTop()`: 0 at a standstill, 100 at HI's
 *        ceiling. LOW's ceiling is about 45, which is why a shift is audible.
 *
 * Clamped at both ends: a reading the gauge cannot produce must never sound
 * faster than the top end it is supposed to describe.
 */
inline int engineHz(int percentOfTop) {
    const int percent = percentOfTop < 0 ? 0 : (percentOfTop > 100 ? 100 : percentOfTop);
    return kEngineIdleHz + percent * (kEngineTopHz - kEngineIdleHz) / 100;
}

/// @brief The engine's refire period for a share of HI's top, in ms.
///
/// Falls as the car goes faster, which is what a gearbox sounds like from the
/// outside: more firings per second, and a higher note for each one. Clamped
/// like `engineHz`.
inline std::uint16_t engineRefireMs(int percentOfTop) {
    const int percent = percentOfTop < 0 ? 0 : (percentOfTop > 100 ? 100 : percentOfTop);
    const int period =
        kEngineRefireIdleMs - percent * (kEngineRefireIdleMs - kEngineRefireTopMs) / 100;
    return static_cast<std::uint16_t>(period);
}

} // namespace f1::audio_cues
