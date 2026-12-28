//! @file draw_frame.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <array>
#include <cstddef>

#include "triangle.hpp"

namespace sunny {

//! @brief 対応する外周と内周の頂点を結んで枠を描画する。
template <std::size_t Count>
void DrawFrameBetweenContours(DrawContext& draw, const std::array<Vector2, Count>& outer,
                              const std::array<Vector2, Count>& inner, Color color) {
  for (std::size_t i = 0; i < Count; ++i) {
    const auto next = (i + 1) % Count;
    Triangle{outer[i], outer[next], inner[i]}.Draw(draw, color);
    Triangle{outer[next], inner[next], inner[i]}.Draw(draw, color);
  }
}

}  // namespace sunny
