//! @file audio_device.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <windows.h>
#include <xaudio2.h>

#include <memory>
#include <optional>
#include <vector>

#include "audio/sound.hpp"
#include "audio/sound_playback.hpp"
#include "platform/win32/com_apartment.hpp"
#include "platform/win32/com_release.hpp"

namespace sunny {

class AudioDevice {
 public:
  ~AudioDevice();
  bool Initialize();
  std::optional<SoundPlayback> Play(const std::shared_ptr<const Sound::Data>& data,
                                    SoundPlayOptions options);
  void CollectFinished();

 private:
  ComApartment apartment_;
  std::unique_ptr<IXAudio2, ComRelease> engine_;
  IXAudio2MasteringVoice* output_ = nullptr;
  std::vector<std::shared_ptr<SoundPlayback::State>> playbacks_;
};

}  // namespace sunny
