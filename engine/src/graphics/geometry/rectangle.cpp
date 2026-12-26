//! @file rectangle.cpp
//! @copyright 2026 Taisei Hasegawa

#include "rectangle.hpp"

#include "triangle.hpp"

namespace sunny {

void Rectangle::Draw(DrawContext& draw) const {
  const Point top_right{top_left.x + width, top_left.y};
  const Point bottom_left{top_left.x, top_left.y + height};
  const Point bottom_right{top_right.x, bottom_left.y};
  Triangle{top_left, top_right, bottom_left, color}.Draw(draw);
  Triangle{top_right, bottom_right, bottom_left, color}.Draw(draw);
}

}  // namespace sunny
