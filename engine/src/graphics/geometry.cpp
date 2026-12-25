//! @file geometry.cpp
//! @copyright Taisei Hasegawa
#include <sunny/geometry.hpp>

#include "graphics/draw_context.hpp"

#include <cmath>

namespace sunny {

void Triangle::Draw(DrawContext& draw) const {
  draw.commands_.emplace_back(*this);
}

void Rectangle::Draw(DrawContext& draw) const {
  const Point top_right{top_left.x + width, top_left.y};
  const Point bottom_left{top_left.x, top_left.y + height};
  const Point bottom_right{top_right.x, bottom_left.y};
  Triangle{top_left, top_right, bottom_left, color}.Draw(draw);
  Triangle{top_right, bottom_right, bottom_left, color}.Draw(draw);
}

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
