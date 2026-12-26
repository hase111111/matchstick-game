//! @file line.cpp
//! @copyright 2026 Taisei Hasegawa

#include "line.hpp"

#include <cmath>

#include "triangle.hpp"

namespace sunny {

void Line::Draw(DrawContext& draw) const {
  const float dx = end.x - start.x;
  const float dy = end.y - start.y;
  const float length = std::hypot(dx, dy);
  if (length == 0 || thickness <= 0) {
    return;
  }
  const float offset_x = -dy * (thickness / (2 * length));
  const float offset_y = dx * (thickness / (2 * length));
  const Point a{start.x + offset_x, start.y + offset_y};
  const Point b{end.x + offset_x, end.y + offset_y};
  const Point c{start.x - offset_x, start.y - offset_y};
  const Point d{end.x - offset_x, end.y - offset_y};
  Triangle{a, b, c, color}.Draw(draw);
  Triangle{b, d, c, color}.Draw(draw);
}

}  // namespace sunny
