#include "game/audio/AudioDirector.h"

#if PIXELROOT32_ENABLE_AUDIO
#include "game/audio/CueSfx.h"
#include "game/audio/TitleTheme.h"
#endif

namespace f1 {

AudioDirector& AudioDirector::instance() {
    static AudioDirector director;
    return director;
}

#if PIXELROOT32_ENABLE_AUDIO
void AudioDirector::bind(pixelroot32::audio::AudioEngine* engine,
                         pixelroot32::audio::MusicPlayer* music) {
    engine_ = engine;
    music_ = music;
    if (engine_ != nullptr) {
        // The master is set here rather than per cue so the SFX factors below
        // stay relative to one another, and so `setEnabled` has one knob to turn.
        engine_->setMasterVolume(enabled_ ? kMasterVolume : 0.0f);
    }
    if (music_ != nullptr) {
        // Nothing in the sequencer honours a track's intended tempo unless
        // something says so, and the title's ten seconds are counted in beats at
        // this rate.
        music_->setBPM(title_theme::kBpm);
    }
}
#endif

void AudioDirector::playCue(audio_cues::Cue cue) {
    const std::size_t index = static_cast<std::size_t>(cue);
    if (index >= static_cast<std::size_t>(audio_cues::Cue::Count)) {
        return;
    }
#if PIXELROOT32_ENABLE_AUDIO
    if (!enabled_ || engine_ == nullptr) {
        return;
    }
    if (!audio_cues::cueAllowed(cooldownMs_[index])) {
        return;
    }
    // The shared gate: every Essential cue is admitted unconditionally and every
    // Ambient one can lose to it. This is the line that keeps a crash audible.
    if (audio_cues::admitCue(cue, budget_) != audio_cues::CueVerdict::Play) {
        return;
    }
    cooldownMs_[index] = audio_cues::cooldownMsFor(cue);
    budget_ = audio_cues::chargeCue(budget_, cue);

    // One factor per cue, applied here rather than in the table, so the tables
    // stay readable as sound design and the mix is one number.
    auto play = [this](pixelroot32::audio::AudioEvent event) {
        event.volume *= kSfxVolume;
        engine_->playEvent(event);
    };

    switch (cue) {
        case audio_cues::Cue::Crash:
            play(cue_sfx::kCrash);
            break;
        case audio_cues::Cue::Lap:
            play(cue_sfx::kLap);
            break;
        case audio_cues::Cue::Finish:
            play(cue_sfx::kFinishLead);
            play(cue_sfx::kFinishBody);
            break;
        case audio_cues::Cue::Beep:
            play(cue_sfx::kBeep);
            break;
        case audio_cues::Cue::Engine:
            // Never reached through this path: the engine is paced by the
            // gearbox and has an entry point of its own (`driveEngine`).
            break;
        case audio_cues::Cue::Count:
            break;
    }
#else
    (void)cue;
#endif
}

void AudioDirector::driveEngine(bool running, int percentOfTop) {
#if PIXELROOT32_ENABLE_AUDIO
    if (!enabled_ || engine_ == nullptr || !running) {
        // Not running is not enough to silence a note already started: the note
        // is short (kEngineNoteMs) and dies on its own, which is what makes a
        // crash's stall quiet without a stop call nobody could name.
        return;
    }
    const std::size_t index = static_cast<std::size_t>(audio_cues::Cue::Engine);
    if (!audio_cues::cueAllowed(cooldownMs_[index])) {
        return;
    }
    if (audio_cues::admitCue(audio_cues::Cue::Engine, budget_) !=
        audio_cues::CueVerdict::Play) {
        return;
    }
    // The period comes from the gearbox, so the next note is already scheduled
    // at the pitch this one was played at: a car that keeps accelerating is a
    // car whose engine keeps climbing.
    cooldownMs_[index] = audio_cues::engineRefireMs(percentOfTop);
    budget_ = audio_cues::chargeCue(budget_, audio_cues::Cue::Engine);

    pixelroot32::audio::AudioEvent event = cue_sfx::engineNote(percentOfTop);
    event.volume *= kSfxVolume;
    engine_->playEvent(event);
#else
    (void)running;
    (void)percentOfTop;
#endif
}

void AudioDirector::playTitle() {
#if PIXELROOT32_ENABLE_AUDIO
    if (music_ == nullptr || titlePlaying_) {
        return;
    }
    music_->play(title_theme::kTrack);
    titlePlaying_ = true;
#endif
}

void AudioDirector::stopTitle() {
#if PIXELROOT32_ENABLE_AUDIO
    if (music_ != nullptr && titlePlaying_) {
        music_->stop();
    }
    titlePlaying_ = false;
#endif
}

void AudioDirector::update(unsigned long dtMs) {
    for (auto& remaining : cooldownMs_) {
        remaining = audio_cues::ageCooldown(remaining, dtMs);
    }
    budget_ = audio_cues::ageBudget(budget_, dtMs);
}

void AudioDirector::reset() {
    for (auto& remaining : cooldownMs_) {
        remaining = 0;
    }
    budget_ = audio_cues::SfxBudget{};
}

void AudioDirector::setEnabled(bool enabled) {
    enabled_ = enabled;
#if PIXELROOT32_ENABLE_AUDIO
    if (engine_ != nullptr) {
        engine_->setMasterVolume(enabled_ ? kMasterVolume : 0.0f);
    }
#endif
}

} // namespace f1
