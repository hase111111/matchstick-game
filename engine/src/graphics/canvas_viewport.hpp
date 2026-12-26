//! @file canvas_viewport.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <algorithm>

namespace sunny {

struct CanvasViewport {
  float x;
  float y;
  float width;
  float height;
  float scale;
};

inline CanvasViewport FitCanvas(float width, float height,
                                float canvas_width, float canvas_height) {
  const float scale = std::min(width / canvas_width, height / canvas_height);
  const float fitted_width = canvas_width * scale;
  const float fitted_height = canvas_height * scale;
  return {(width - fitted_width) / 2, (height - fitted_height) / 2,
          fitted_width, fitted_height, scale};
}

}  // namespace sunny
