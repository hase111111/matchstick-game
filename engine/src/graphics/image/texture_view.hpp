//! @file texture_view.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <span>

#include "core/integer_types.hpp"

namespace sunny {

struct TextureView {
  uint32 width;
  uint32 height;
  // 左上を原点とする、隙間なしのストレートアルファ RGBA8 sRGB。
  std::span<const uint8> pixels;
};

}  // namespace sunny
