//! @file sound.cpp
//! @copyright 2026 Taisei Hasegawa

#include "sound.hpp"

#include <utility>

#include "audio/audio_context.hpp"
#include "audio/audio_device.hpp"
#include "audio/pcm_audio.hpp"

namespace sunny {

Sound::Sound(std::unique_ptr<Data> data) : data_(std::move(data)) {}
Sound::~Sound() = default;

std::optional<SoundPlayback> Sound::Play(AudioContext& audio, SoundPlayOptions options) const {
  if (!(options.volume >= 0.0f && options.volume <= 1.0f)) {
    return std::nullopt;
  }
  if (!audio.device_) {
    auto device = std::make_unique<AudioDevice>();
    if (!device->Initialize()) {
      return std::nullopt;
    }
    audio.device_ = std::move(device);
  }
  return audio.device_->Play(data_, options);
}

}  // namespace sunny
