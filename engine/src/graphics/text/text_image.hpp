//! @file text_image.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <cstdint>
#include <vector>

#include "graphics/geometry/point.hpp"
#include "graphics/image/texture_view.hpp"
#include "text_metrics.hpp"

namespace sunny {

struct TextImage {
  TextMetrics metrics;
  // Position of the layout's top-left within the pixel buffer.
  Point origin;
  uint32_t width;
  uint32_t height;
  std::vector<uint8_t> pixels;

  TextureView View() const { return {width, height, pixels}; }
};

}  // namespace sunny
