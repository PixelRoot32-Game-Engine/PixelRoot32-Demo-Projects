#pragma once

#include <platforms/EngineConfig.h>

#if PIXELROOT32_ENABLE_AUDIO

#include <cstddef>

#include <pixelroot32/apu/AudioMusicTypes.h>

/**
 * @brief The title screen's melody: original, two voices, about ten seconds.
 *
 * A fanfare, not a tune: the screen it plays over is a menu, and a menu needs
 * something that ends a phrase every bar so a player who is reading "SKILL
 * LEVEL 1..3" is not waiting for a chorus. Nothing is transcribed from any
 * existing game -- the shape is a rising C-major figure with a semitone lead-in
 * on the last bar, which is a cliché of the genre rather than of any one title.
 *
 * ## Length, at this tempo
 *
 * `MusicNote::duration` is in BEATS. At 96 BPM a beat is 0.625 s, so the lead's
 * 16 beats are 10.0 s -- the length the plan asked for, arrived at by arithmetic
 * rather than by trimming a recording.
 *
 * ## Voices
 *
 * Two: `kLead` on a pulse and `kBass` as the track's `secondVoice` on a
 * triangle. The bass is six beats long and does NOT divide the lead's sixteen,
 * so the two drift in and out of phase across a repeat instead of locking into
 * a four-bar loop with a seam -- free variation from four notes.
 *
 * The notes are `constexpr` and built by the helpers below rather than by the
 * engine's `makeNote`, which is `inline` and not `constexpr`: calling it would
 * move every note array into dynamically initialised memory instead of
 * `.rodata`, and this table lives in the flash budget of a board.
 */
namespace f1::title_theme {

using pixelroot32::audio::InstrumentPreset;
using pixelroot32::audio::MusicNote;
using pixelroot32::audio::MusicTrack;
using pixelroot32::audio::Note;
using pixelroot32::audio::WaveType;

/// 96 BPM: 16 beats of lead = 10.0 s exactly. Submitting another tempo would
/// make the melody a different length, which is why this is one constant the
/// director sends to the transport instead of a per-play argument.
inline constexpr float kBpm = 96.0f;

/// The melody's level against the rest of the mix. There is no music bus: a
/// note's own volume is the only thing music owns, so this is one factor
/// applied in the one helper every note is built by, and lowering it moves the
/// melody and nothing else.
inline constexpr float kMix = 0.55f;

/// `constexpr` counterpart to `makeNote`: same field order, same defaulting.
constexpr MusicNote note(const InstrumentPreset& preset, Note name,
                         std::uint8_t octave, float beats) {
    return MusicNote{name, octave, beats, preset.baseVolume * kMix, &preset};
}

/// `constexpr` counterpart to `makeRest`.
constexpr MusicNote rest(float beats) {
    return MusicNote{Note::Rest, 0, beats, 0.0f, nullptr};
}

inline constexpr InstrumentPreset kLeadInstrument = pixelroot32::audio::INSTR_PULSE_LEAD;

/// Bar 1 establishes the key, bar 2 answers down, bar 3 lifts to the sixth and
/// bar 4 lands on a semitone lead-in -- so a repeat restarts on a resolution
/// rather than on a cut.
inline constexpr MusicNote kLead[] = {
    note(kLeadInstrument, Note::G, 4, 1.0f),
    note(kLeadInstrument, Note::C, 5, 1.0f),
    note(kLeadInstrument, Note::E, 5, 1.0f),
    note(kLeadInstrument, Note::D, 5, 1.0f),
    note(kLeadInstrument, Note::C, 5, 1.0f),
    note(kLeadInstrument, Note::G, 4, 1.0f),
    note(kLeadInstrument, Note::A, 4, 2.0f),
    note(kLeadInstrument, Note::F, 4, 1.0f),
    note(kLeadInstrument, Note::A, 4, 1.0f),
    note(kLeadInstrument, Note::D, 5, 2.0f),
    note(kLeadInstrument, Note::B, 4, 1.0f),
    note(kLeadInstrument, Note::C, 5, 3.0f),
};

inline constexpr InstrumentPreset kBassInstrument = pixelroot32::audio::INSTR_TRIANGLE_BASS;

/// Six beats against the lead's sixteen: intentionally not a divisor, see the
/// file header. Root, fifth, sixth -- the harmony the lead walks over.
inline constexpr MusicNote kBass[] = {
    note(kBassInstrument, Note::C, 3, 2.0f),
    note(kBassInstrument, Note::G, 2, 2.0f),
    note(kBassInstrument, Note::A, 2, 2.0f),
};

inline constexpr MusicTrack kBassTrack = {
    kBass, sizeof(kBass) / sizeof(MusicNote), true, WaveType::TRIANGLE, 0.0f};

/// Loops: the screen holds until the player picks a level, so the alternative
/// to looping is silence after ten seconds.
inline constexpr MusicTrack kTrack = {
    kLead, sizeof(kLead) / sizeof(MusicNote), true, WaveType::PULSE,
    kLeadInstrument.duty, &kBassTrack, nullptr, nullptr};

} // namespace f1::title_theme

#endif // PIXELROOT32_ENABLE_AUDIO
