//! @file triangle.cpp
//! @copyright 2026 Taisei Hasegawa

#include "triangle.hpp"

#include <array>
#include <cmath>

#include "draw_frame.hpp"
#include "graphics/draw_context.hpp"
#include "intersects.hpp"

namespace sunny {

bool Triangle::Contain(Vector2 point) const {
  return Intersects(point, *this);
}

void Triangle::Draw(DrawContext& draw, Color color) const {
  draw.commands_.emplace_back(TriangleDraw{*this, color});
}

void Triangle::DrawFrame(DrawContext& draw, float thickness, Color color) const {
  if (!std::isfinite(thickness) || thickness <= 0.0f) {
    return;
  }

  const Vector2 ab = b - a;
  const Vector2 ac = c - a;
  const float twice_area = std::abs(ab.x * ac.y - ab.y * ac.x);
  if (!std::isfinite(twice_area) || twice_area == 0.0f) {
    return;
  }

  const float ab_length = ab.GetLength();
  const float ac_length = ac.GetLength();
  const float bc_length = (c - b).GetLength();
  const float perimeter = ab_length + ac_length + bc_length;
  const float inradius = twice_area / perimeter;
  if (thickness >= inradius) {
    Draw(draw, color);
    return;
  }

  // 内心に向けて縮小すると、三辺がそれぞれ同じ距離だけ内側に移動する。
  const Vector2 incenter = a + ab * (ac_length / perimeter) + ac * (ab_length / perimeter);
  const float fraction = thickness / inradius;
  const std::array outer{a, b, c};
  const std::array inner{
      a + (incenter - a) * fraction,
      b + (incenter - b) * fraction,
      c + (incenter - c) * fraction,
  };
  DrawFrameBetweenContours(draw, outer, inner, color);
}

}  // namespace sunny
