//! @file sound_playback.cpp
//! @copyright 2026 Taisei Hasegawa

#include "sound_playback.hpp"

#include "audio/playback_state.hpp"

namespace sunny {

SoundPlayback::SoundPlayback(const std::shared_ptr<State>& state) : state_(state) {}

bool SoundPlayback::IsPlaying() const {
  const auto state = state_.lock();
  return state && state->IsPlaying();
}

void SoundPlayback::Stop() {
  if (const auto state = state_.lock()) {
    state->Stop();
  }
}

bool SoundPlayback::SetVolume(float volume) {
  const auto state = state_.lock();
  return volume >= 0.0f && volume <= 1.0f && state && state->IsPlaying() &&
         SUCCEEDED(state->voice->SetVolume(volume));
}

}  // namespace sunny
