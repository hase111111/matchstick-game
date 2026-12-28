//! @file arc.cpp
//! @copyright 2026 Taisei Hasegawa

#include "arc.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "circle.hpp"
#include "intersects.hpp"
#include "triangle.hpp"

namespace sunny {

bool Arc::Contain(Vector2 point) const {
  return Intersects(point, *this);
}

void Arc::Draw(DrawContext& draw, float thickness, Color color) const {
  if (!std::isfinite(radius) || radius <= 0.0f ||
      !std::isfinite(thickness) || thickness <= 0.0f ||
      !std::isfinite(start_radians) || !std::isfinite(sweep_radians) || sweep_radians == 0.0f) {
    return;
  }

  constexpr float kFullTurn = 2.0f * std::numbers::pi_v<float>;
  const float sweep = std::abs(sweep_radians);
  if (sweep >= kFullTurn) {
    Circle{center, radius}.DrawFrame(draw, thickness, color);
    return;
  }

  constexpr int kSegmentsPerTurn = 64;
  const int segments = std::max(1, static_cast<int>(std::ceil(sweep / kFullTurn * kSegmentsPerTurn)));
  const float start = std::remainder(start_radians, kFullTurn);
  const float inner_radius = std::max(0.0f, radius - thickness);
  Vector2 direction{std::cos(start), std::sin(start)};
  Vector2 outer = center + radius * direction;
  Vector2 inner = center + inner_radius * direction;
  for (int i = 1; i <= segments; ++i) {
    const float angle = start + sweep_radians * (static_cast<float>(i) / segments);
    direction = {std::cos(angle), std::sin(angle)};
    const Vector2 next_outer = center + radius * direction;
    const Vector2 next_inner = center + inner_radius * direction;
    Triangle{outer, next_outer, inner}.Draw(draw, color);
    if (inner_radius > 0.0f) {
      Triangle{next_outer, next_inner, inner}.Draw(draw, color);
    }
    outer = next_outer;
    inner = next_inner;
  }
}

}  // namespace sunny
