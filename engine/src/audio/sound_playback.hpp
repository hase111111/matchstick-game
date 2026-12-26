//! @file sound_playback.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <memory>

namespace sunny {

//! @brief 1 回の再生を操作する。ハンドルを破棄しても再生は続く。
class SoundPlayback {
 public:
  SoundPlayback() = default;

  bool IsPlaying() const;
  void Stop();
  //! @brief 線形音量を 0.0～1.0 で指定する。無効な値や終了済みの再生では false を返す。
  bool SetVolume(float volume);

 private:
  friend class AudioDevice;
  struct State;
  explicit SoundPlayback(const std::shared_ptr<State>& state);

  std::weak_ptr<State> state_;
};

}  // namespace sunny
