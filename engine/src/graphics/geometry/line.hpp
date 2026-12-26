//! @file line.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include "graphics/color.hpp"
#include "point.hpp"

namespace sunny {

class DrawContext;

struct Line {
  Point start;
  Point end;
  float thickness;
  Color color;

  void Draw(DrawContext& draw) const;
};

}  // namespace sunny
