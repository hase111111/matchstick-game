//! @file line.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include "core/vector2.hpp"
#include "graphics/color.hpp"

namespace sunny {

class DrawContext;

struct Line {
  constexpr Line(Vector2 start, Vector2 end) : start(start), end(end) {}

  //! @brief 始点と終点から線分を作る。
  //! @param[in] start 始点の論理座標。
  //! @param[in] end 終点の論理座標。
  //! @return 指定した2点を結ぶ線分。
  [[nodiscard]] static constexpr Line Create(Vector2 start, Vector2 end) {
    return Line{start, end};
  }

  //! @brief 始点、長さ、角度から線分を作る。
  //! @param[in] start 始点の論理座標。
  //! @param[in] length 論理ピクセル単位の長さ。
  //! @param[in] angle_radians 右向きを0とし、時計回りを正とするラジアン角。
  //! @return 指定した始点から角度の方向へ伸びる線分。
  [[nodiscard]] static Line Create(Vector2 start, float length, float angle_radians);

  //! @brief 点が端点を含む線分上にあるかを判定する。描画時の線幅は含まない。
  [[nodiscard]] bool Contain(Vector2 point) const;

  void Draw(DrawContext& draw, float thickness, Color color) const;

  Vector2 start{};
  Vector2 end{};
};

}  // namespace sunny
