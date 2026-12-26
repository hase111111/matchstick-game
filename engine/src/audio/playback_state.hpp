//! @file playback_state.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <windows.h>
#include <xaudio2.h>

#include <memory>

#include "audio/sound.hpp"
#include "audio/sound_playback.hpp"

namespace sunny {

struct SoundPlayback::State {
  explicit State(const std::shared_ptr<const Sound::Data>& data) : data(data) {}
  ~State() { Stop(); }

  bool IsPlaying() const {
    if (!voice) {
      return false;
    }
    XAUDIO2_VOICE_STATE state{};
    voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
    return state.BuffersQueued != 0;
  }

  void Stop() {
    if (voice) {
      voice->DestroyVoice();
      voice = nullptr;
    }
  }

  std::shared_ptr<const Sound::Data> data;
  IXAudio2SourceVoice* voice = nullptr;
};

}  // namespace sunny
