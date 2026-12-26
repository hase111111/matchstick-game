//! @file audio_context.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <memory>

namespace sunny {

class AudioDevice;

//! @brief OnStart または OnUpdate の呼び出し中に音声の再生に使う。
class AudioContext {
 public:
  AudioContext(const AudioContext&) = delete;
  AudioContext& operator=(const AudioContext&) = delete;

 private:
  friend class Sound;
  friend class SunnyEngine;

  explicit AudioContext(std::unique_ptr<AudioDevice>& device) : device_(device) {}
  std::unique_ptr<AudioDevice>& device_;
};

}  // namespace sunny
