//! @file sound.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <memory>
#include <optional>

#include "audio/sound_play_options.hpp"
#include "audio/sound_playback.hpp"

namespace sunny {

class AudioContext;

//! @brief デコード済みの音声素材。複数の再生で共有できる。
class Sound {
 public:
  ~Sound();
  Sound(const Sound&) = delete;
  Sound& operator=(const Sound&) = delete;

  //! @brief 独立した再生を開始する。音量は 0.0～1.0。失敗時は nullopt を返す。
  std::optional<SoundPlayback> Play(AudioContext& audio, SoundPlayOptions options = {}) const;

 private:
  friend class AudioDevice;
  friend class ResourceLoader;
  friend class SoundPlayback;
  struct Data;
  explicit Sound(std::unique_ptr<Data> data);

  std::shared_ptr<const Data> data_;
};

}  // namespace sunny
