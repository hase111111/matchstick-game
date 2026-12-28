//! @file circle.cpp
//! @copyright 2026 Taisei Hasegawa

#include "circle.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "draw_frame.hpp"
#include "intersects.hpp"
#include "triangle.hpp"

namespace sunny {
namespace {

constexpr std::size_t kSegments = 64;
constexpr float kAngleStep = 2.0f * std::numbers::pi_v<float> / kSegments;

}  // namespace

bool Circle::Contain(Vector2 point) const {
  return Intersects(point, *this);
}

void Circle::Draw(DrawContext& draw, Color color) const {
  if (!std::isfinite(radius) || radius <= 0.0f) {
    return;
  }

  const Vector2 first = center + Vector2{radius, 0.0f};
  Vector2 previous = first;
  for (std::size_t i = 1; i < kSegments; ++i) {
    const float angle = i * kAngleStep;
    const Vector2 next = center + radius * Vector2{std::cos(angle), std::sin(angle)};
    Triangle{center, previous, next}.Draw(draw, color);
    previous = next;
  }
  Triangle{center, previous, first}.Draw(draw, color);
}

void Circle::DrawFrame(DrawContext& draw, float thickness, Color color) const {
  if (!std::isfinite(thickness) || thickness <= 0.0f ||
      !std::isfinite(radius) || radius <= 0.0f) {
    return;
  }
  if (thickness >= radius) {
    Draw(draw, color);
    return;
  }

  const float inner_radius = radius - thickness;
  std::array<Vector2, kSegments> outer;
  std::array<Vector2, kSegments> inner;
  for (std::size_t i = 0; i < kSegments; ++i) {
    const float angle = i * kAngleStep;
    const Vector2 direction{std::cos(angle), std::sin(angle)};
    outer[i] = center + radius * direction;
    inner[i] = center + inner_radius * direction;
  }
  DrawFrameBetweenContours(draw, outer, inner, color);
}

}  // namespace sunny
