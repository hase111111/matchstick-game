//! @file pcm_audio.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <windows.h>
#include <mmreg.h>

#include <filesystem>
#include <vector>

#include "sound.hpp"

namespace sunny {

struct Sound::Data {
  static std::unique_ptr<Data> DecodeMp3(const std::filesystem::path& path);

  WAVEFORMATEX format{};
  std::vector<BYTE> samples;
};

}  // namespace sunny
