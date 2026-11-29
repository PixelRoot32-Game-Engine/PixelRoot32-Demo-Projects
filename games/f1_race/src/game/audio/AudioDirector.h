#pragma once

#include <cstddef>
#include <cstdint>

#include <platforms/EngineConfig.h>

#include "game/rules/AudioCues.h"

#if PIXELROOT32_ENABLE_AUDIO
#include <audio/AudioEngine.h>
#include <audio/MusicPlayer.h>
#endif

namespace f1 {

/**
 * @brief The one file in this demo that knows what an `AudioEngine` is.
 *
 * `game/rules/AudioCues.h` owns every table and decides which cue is allowed to
 * be heard; this class owns the two engine handles and turns those decisions
 * into calls the engine understands. The scene learns neither type -- it calls
 * `AudioDirector::instance()` and nothing else -- which is what keeps the
 * driving loop host-testable and the audio layer replaceable.
 *
 * Works with the flag off as well as on: with `PIXELROOT32_ENABLE_AUDIO=0`
 * every entry point is a no-op, so the scene needs no `#if` of its own and the
 * flag-off build is bit-for-bit what it was before audio existed.
 */
class AudioDirector {
public:
    /// One instance for the whole demo: two call sites holding two cooldown
    /// clocks for the same cue is the failure this prevents.
    static AudioDirector& instance();

    /**
     * @brief Wire the two engine handles this director will ever call.
     * @param engine The demo's `AudioEngine`; non-owning, must outlive this.
     * @param music The demo's `MusicPlayer`; non-owning, same contract.
     *
     * Also sets the master volume and the title theme's tempo, once: both are
     * cheap, and both are wrong when repeated per track.
     */
#if PIXELROOT32_ENABLE_AUDIO
    void bind(pixelroot32::audio::AudioEngine* engine,
              pixelroot32::audio::MusicPlayer* music);
#endif

    /**
     * @brief Play a one-shot cue, if it is not cooling down and the budget
     *        admits it.
     *
     * A no-op when muted, when the director was never bound (a flag-off build),
     * or when `audio_cues` refuses the cue -- and the refusals are the point:
     * this is where a crash outranks the engine, not merely by being louder.
     */
    void playCue(audio_cues::Cue cue);

    /**
     * @brief Ask for the next engine note, if the gearbox is due one.
     * @param running The car is in the driver's hands and the clock is alive.
     * @param percentOfTop `GearBox::percentOfTop()`, the tachometer's own number.
     *
     * Call once per frame. Refiring rather than holding one looped voice is a
     * deliberate choice: `AudioEngine::playEvent` returns `void`, so a looping
     * SFX event gives its owner no handle to stop it again.
     */
    void driveEngine(bool running, int percentOfTop);

    /// Start the title theme. Never restarts it from note 0 while it is already
    /// playing -- `MusicPlayer::play` begins at the first note, so a repeat call
    /// every frame would be a stutter, not a loop.
    void playTitle();

    /// Silence the title theme, and forget that it was playing.
    void stopTitle();

    /// One frame: ages every cooldown and both of the budget's tier clocks.
    void update(unsigned long dtMs);

    /// A new circuit: every clock back to zero so a cooldown earned on the last
    /// circuit cannot silence the first corner of the next one.
    void reset();

    /// @brief Mute or unmute the whole demo from one place.
    ///
    /// Silence is the engine's master volume rather than a gate on every call:
    /// music does not go through `playCue`, so gating cues alone would leave the
    /// title screen playing. Cues are gated too, so a muted demo does not spend
    /// voices on sounds nobody can hear.
    void setEnabled(bool enabled);

    [[nodiscard]] bool isEnabled() const { return enabled_; }

private:
    AudioDirector() = default;

    /// Above 1.0 the APU clips on a dense frame; this leaves the finish's two
    /// voices headroom over the engine's single one.
    static constexpr float kMasterVolume = 0.85f;

    /// Every cue at its own level; one factor, so the mix moves as a mix.
    static constexpr float kSfxVolume = 0.75f;

    bool enabled_ = true;

    /// Per-cue throttle, aged every frame. The engine's row is written from
    /// `audio_cues::engineRefireMs`, not from the table -- see `driveEngine`.
    std::uint16_t cooldownMs_[static_cast<std::size_t>(audio_cues::Cue::Count)] = {};

    /// The shared voice-admission gate every cue consults before playing and
    /// charges after. Aged in `update()`.
    audio_cues::SfxBudget budget_{};

#if PIXELROOT32_ENABLE_AUDIO
    pixelroot32::audio::AudioEngine* engine_ = nullptr;
    pixelroot32::audio::MusicPlayer* music_ = nullptr;
    bool titlePlaying_ = false;
#endif
};

} // namespace f1
