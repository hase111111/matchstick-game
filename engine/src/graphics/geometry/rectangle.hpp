//! @file rectangle.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include "graphics/color.hpp"
#include "point.hpp"

namespace sunny {

class DrawContext;

struct Rectangle {
  Point top_left;
  float width;
  float height;
  Color color;

  void Draw(DrawContext& draw) const;
};

}  // namespace sunny
