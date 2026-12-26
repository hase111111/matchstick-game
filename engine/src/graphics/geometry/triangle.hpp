//! @file triangle.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include "graphics/color.hpp"
#include "point.hpp"

namespace sunny {

class DrawContext;

struct Triangle {
  Point a;
  Point b;
  Point c;
  Color color;

  void Draw(DrawContext& draw) const;
};

}  // namespace sunny
