//! @file texture_view.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <cstdint>
#include <span>

namespace sunny {

struct TextureView {
  uint32_t width;
  uint32_t height;
  // 左上を原点とする、隙間なしのストレートアルファ RGBA8 sRGB。
  std::span<const uint8_t> pixels;
};

}  // namespace sunny
