#include "scenes/SuperPixelrootScene.h"

#include <core/Engine.h>
#include <audio/AudioMusicTypes.h>
#include <audio/AudioTypes.h>

#include "generated/audio/smb_overworld.h"
#include "generated/audio/smb_underground.h"
#include "generated/audio/smb_star.h"
#include "generated/audio/smb_castle.h"
#include "generated/audio/smb_underwater.h"
#include "generated/audio/smb_clear.h"
#include "generated/audio/smb_death.h"
#include "generated/audio/smb_gameover.h"
#include "generated/audio/smb_sfx.h"

namespace pr32 = pixelroot32;

// Provided by the platform file (platforms/*.h). Never create a second Engine.
extern pr32::core::Engine engine;

namespace superpixelroot {

namespace {

/// One background music cue: generated track, its tempo and whether the
/// hurry-up tempo applies (only in-level area cues speed up).
struct MusicTrackEntry {
    rules::MusicCue cue;
    float bpm;
    const pr32::audio::MusicTrack* track;
    bool areaMusic;
};

constexpr MusicTrackEntry kMusicTracks[] = {
    {rules::MusicCue::Overworld, pr32::generated::music_SMB_Overworld::kBpm,
     &pr32::generated::music_SMB_Overworld::kTrack, true},
    {rules::MusicCue::Underground, pr32::generated::music_SMB_Underground::kBpm,
     &pr32::generated::music_SMB_Underground::kTrack, true},
    {rules::MusicCue::Star, pr32::generated::music_SMB_Star::kBpm,
     &pr32::generated::music_SMB_Star::kTrack, true},
    {rules::MusicCue::Castle, pr32::generated::music_SMB_Castle::kBpm,
     &pr32::generated::music_SMB_Castle::kTrack, true},
    {rules::MusicCue::Underwater, pr32::generated::music_SMB_Underwater::kBpm,
     &pr32::generated::music_SMB_Underwater::kTrack, true},
    {rules::MusicCue::Clear, pr32::generated::music_SMB_Clear::kBpm,
     &pr32::generated::music_SMB_Clear::kTrack, false},
    {rules::MusicCue::Death, pr32::generated::music_SMB_Death::kBpm,
     &pr32::generated::music_SMB_Death::kTrack, false},
    {rules::MusicCue::GameOver, pr32::generated::music_SMB_GameOver::kBpm,
     &pr32::generated::music_SMB_GameOver::kTrack, false},
};

}  // namespace

// ---------------------------------------------------------------------------
// Audio delay scheduler (fires delayed SFX sequence steps)
// ---------------------------------------------------------------------------

void SuperPixelrootScene::SfxScheduler::schedule(float delaySec, const pr32::audio::AudioEvent& event) {
    if (count_ >= kCapacity) return;
    int32_t ms = static_cast<int32_t>(delaySec * 1000.0f);
    if (ms < 1) ms = 1;
    slots_[count_].remainingMs = ms;
    slots_[count_].event = event;
    ++count_;
}

void SuperPixelrootScene::SfxScheduler::update(unsigned long deltaMs) {
    if (count_ == 0 || engine_ == nullptr) return;
    int32_t step = static_cast<int32_t>(deltaMs);
    if (step <= 0) return;
    if (step > 100) step = 100;
    uint8_t i = 0;
    while (i < count_) {
        slots_[i].remainingMs -= step;
        if (slots_[i].remainingMs > 0) {
            ++i;
            continue;
        }
        engine_->playEvent(slots_[i].event);
        --count_;
        slots_[i] = slots_[count_];
    }
}

// ---------------------------------------------------------------------------
// Audio mapping
// ---------------------------------------------------------------------------

void SuperPixelrootScene::playSfx(rules::Sfx sfx) {
    const auto id = static_cast<generated_sfx::SfxId>(static_cast<uint8_t>(sfx));
    pr32::audio::playSfxBank<generated_sfx::SfxBank>(engine.getAudioEngine(), id, sfxScheduler);
}

void SuperPixelrootScene::applyMusicCue(rules::MusicCue cue) {
    if (cue == rules::MusicCue::None) return;
    currentMusicCue_ = cue;
    auto& mp = engine.getMusicPlayer();
    mp.stop();
    if (cue == rules::MusicCue::Stop) return;
    for (const MusicTrackEntry& e : kMusicTracks) {
        if (e.cue == cue) {
            mp.setBPM(e.bpm);
            mp.play(*e.track);
            return;
        }
    }
}

void SuperPixelrootScene::syncMusicPause() {
    auto& mp = engine.getMusicPlayer();
    if (world.paused) {
        if (!musicPaused_) {
            musicPaused_ = true;
            mp.pause();
        }
    } else if (musicPaused_) {
        musicPaused_ = false;
        mp.resume();
    }
}

void SuperPixelrootScene::syncHurryTempo() {
    // S10: only the in-level background music (area cues) speeds up once the
    // timer is below 100 units; clear/death/game-over/stopped music stays at
    // normal tempo.
    bool areaMusic = false;
    for (const MusicTrackEntry& e : kMusicTracks) {
        if (e.cue == currentMusicCue_) {
            areaMusic = e.areaMusic;
            break;
        }
    }
    const float factor = (areaMusic && world.hurryUp())
        ? rules::World::kHurryTempoFactor : 1.0f;
    if (factor != appliedTempoFactor_) {
        appliedTempoFactor_ = factor;
        engine.getMusicPlayer().setTempoFactor(factor);
    }
}

}  // namespace superpixelroot
