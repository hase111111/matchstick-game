//! @file line.cpp
//! @copyright 2026 Taisei Hasegawa

#include "line.hpp"

#include <cmath>

#include "intersects.hpp"
#include "triangle.hpp"

namespace sunny {

Line Line::Create(Vector2 start, float length, float angle_radians) {
  const Vector2 direction{std::cos(angle_radians), std::sin(angle_radians)};
  return Create(start, start + length * direction);
}

bool Line::Contain(Vector2 point) const {
  return Intersects(point, *this);
}

void Line::Draw(DrawContext& draw, float thickness, Color color) const {
  const Vector2 direction = end - start;
  const float length = direction.GetLength();
  if (length == 0 || thickness <= 0) {
    return;
  }
  const Vector2 offset = Vector2{-direction.y, direction.x} * (thickness / (2 * length));
  const Vector2 a = start + offset;
  const Vector2 b = end + offset;
  const Vector2 c = start - offset;
  const Vector2 d = end - offset;
  Triangle{a, b, c}.Draw(draw, color);
  Triangle{b, d, c}.Draw(draw, color);
}

}  // namespace sunny
