#pragma once

#include <platforms/EngineConfig.h>

#if PIXELROOT32_ENABLE_AUDIO

#include <pixelroot32/apu/AudioTypes.h>

#include "game/rules/AudioCues.h"   // engine-free, host-tested, and the timing facts

/**
 * @brief How each cue of the race sounds: one table, hand-authored, original.
 *
 * Nothing here is transcribed or sampled. Cues carry their own envelope -- no
 * `InstrumentPreset` pointers -- because the presets are shared engine globals
 * and a one-shot whose character came from a table this demo does not own could
 * change under it.
 *
 * The timings are NOT re-typed here: the crash's length comes from
 * `audio_cues::kEssentialQuietMs` and the engine note's from `kEngineNoteMs`, so
 * the sound and the rule that protects it cannot drift apart. That is the whole
 * reason the durations live in `rules/` while the events live here.
 *
 * @warning `AudioEvent`'s field order is easy to get wrong SILENTLY: `preset` is
 *          field 7, not the last, and `duration` (3) comes before `volume` (4).
 *          Every event needing a field past `duty` spells out `noisePeriod` and
 *          `preset` rather than skipping them.
 * @note NOISE `frequency` is the LFSR clock, not a pitch, so a NOISE sweep
 *       thins the tail rather than bending a note.
 */
namespace f1::cue_sfx {

using pixelroot32::audio::AudioEvent;
using pixelroot32::audio::SfxBreakpoint;
using pixelroot32::audio::SweepCurve;
using pixelroot32::audio::WaveType;

/// The crash's own length in seconds, from the rule that uses it as its window.
inline constexpr float kCrashSec = audio_cues::kEssentialQuietMs / 1000.0f;

/// The engine note's length in seconds, from the rule that paces it.
inline constexpr float kEngineNoteSec = audio_cues::kEngineNoteMs / 1000.0f;

/// A rival costs the player four seconds: the loudest thing in the demo, and the
/// only cue whose tail is exponential so it dies away instead of ramping down.
inline constexpr AudioEvent kCrash{
    WaveType::NOISE, 900.0f, kCrashSec, 0.75f, 0.0f, 0, nullptr,
    110.0f, kCrashSec, false, SweepCurve::Exponential};

/// The line was crossed. A two-point rise: recognisably an event, short enough
/// not to compete with the next corner. The table must be `constexpr` -- the
/// voice holds pointer + count, so a stack temporary would dangle.
inline constexpr SfxBreakpoint kLapPitch[] = {{0.00f, 660.0f}, {0.09f, 990.0f}};
inline constexpr AudioEvent kLap{
    WaveType::PULSE, 660.0f, 0.22f, 0.50f, 0.25f, 0, nullptr,
    0.0f, 0.0f, false, SweepCurve::Linear, nullptr, 0, kLapPitch, 2};

/// Both laps done, and the level is cleared. Three points, rising, over half a
/// second -- the longest cue in the demo, because it is the only one that ends
/// something.
inline constexpr SfxBreakpoint kFinishPitch[] = {
    {0.00f, 523.0f}, {0.14f, 659.0f}, {0.28f, 784.0f}};
inline constexpr AudioEvent kFinishLead{
    WaveType::PULSE, 523.0f, 0.55f, 0.55f, 0.50f, 0, nullptr,
    0.0f, 0.0f, false, SweepCurve::Linear, nullptr, 0, kFinishPitch, 3};

/// The thump under the finish's rise. The only cue that costs two voices
/// (`audio_cues::voiceCostFor`), and the second one is what makes it a fanfare
/// rather than a beep.
inline constexpr AudioEvent kFinishBody{
    WaveType::TRIANGLE, 131.0f, 0.42f, 0.50f, 0.0f, 0, nullptr, 98.0f, 0.42f};

/// One second of the start lights: a single high pulse, short enough that three
/// of them read as a count and not as an alarm.
inline constexpr AudioEvent kBeep{
    WaveType::PULSE, 880.0f, 0.10f, 0.45f, 0.50f, 0, nullptr,
    0.0f, 0.0f, false, SweepCurve::Linear};

/**
 * @brief The engine's next note, pitched by the driver's speed.
 * @param percentOfTop `GearBox::percentOfTop()`: the same number the tachometer
 *        shows, so the sound cannot disagree with the instrument.
 *
 * A triangle, not a pulse: no edge means it reads as a combustion note rather
 * than as a square-wave alarm. Each note bends UP by 5% over its length, which
 * is what makes four notes a second sound like firing and not like a drone --
 * the crossfade between one note's tail and the next onset is the character.
 *
 * Built at call time rather than tabulated: the frequency is data.
 */
inline AudioEvent engineNote(int percentOfTop) {
    const float hz = static_cast<float>(audio_cues::engineHz(percentOfTop));
    AudioEvent event{};
    event.type = WaveType::TRIANGLE;
    event.frequency = hz;
    event.duration = kEngineNoteSec;
    event.volume = 0.30f;
    event.sweepEndHz = hz * 1.05f;
    event.sweepDurationSec = kEngineNoteSec;
    event.sweepCurve = SweepCurve::Linear;
    return event;
}

} // namespace f1::cue_sfx

#endif // PIXELROOT32_ENABLE_AUDIO
