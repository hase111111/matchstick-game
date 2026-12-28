//! @file rectangle.cpp
//! @copyright 2026 Taisei Hasegawa

#include "rectangle.hpp"

#include <array>
#include <cmath>

#include "draw_frame.hpp"
#include "intersects.hpp"
#include "triangle.hpp"

namespace sunny {

bool Rectangle::Contain(Vector2 point) const {
  return Intersects(point, *this);
}

void Rectangle::Draw(DrawContext& draw, Color color) const {
  const Vector2 top_right{top_left.x + width, top_left.y};
  const Vector2 bottom_left{top_left.x, top_left.y + height};
  const Vector2 bottom_right{top_right.x, bottom_left.y};
  Triangle{top_left, top_right, bottom_left}.Draw(draw, color);
  Triangle{top_right, bottom_right, bottom_left}.Draw(draw, color);
}

void Rectangle::DrawFrame(DrawContext& draw, float thickness, Color color) const {
  if (!std::isfinite(thickness) || thickness <= 0.0f ||
      !std::isfinite(width) || !std::isfinite(height) || width == 0.0f || height == 0.0f) {
    return;
  }
  if (thickness >= std::abs(width) / 2.0f || thickness >= std::abs(height) / 2.0f) {
    Draw(draw, color);
    return;
  }

  const auto [left, top] = top_left;
  const float right = left + width;
  const float bottom = top + height;
  const float inset_x = std::copysign(thickness, width);
  const float inset_y = std::copysign(thickness, height);
  const std::array<Vector2, 4> outer{{{left, top}, {right, top}, {right, bottom}, {left, bottom}}};
  const std::array<Vector2, 4> inner{{
      {left + inset_x, top + inset_y},
      {right - inset_x, top + inset_y},
      {right - inset_x, bottom - inset_y},
      {left + inset_x, bottom - inset_y},
  }};
  DrawFrameBetweenContours(draw, outer, inner, color);
}

}  // namespace sunny
