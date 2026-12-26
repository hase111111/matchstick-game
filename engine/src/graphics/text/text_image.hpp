//! @file text_image.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <vector>

#include "core/integer_types.hpp"
#include "graphics/geometry/point.hpp"
#include "graphics/image/texture_view.hpp"
#include "text_metrics.hpp"

namespace sunny {

struct TextImage {
  TextMetrics metrics;
  // Position of the layout's top-left within the pixel buffer.
  Point origin;
  uint32 width;
  uint32 height;
  std::vector<uint8> pixels;

  TextureView View() const { return {width, height, pixels}; }
};

}  // namespace sunny
