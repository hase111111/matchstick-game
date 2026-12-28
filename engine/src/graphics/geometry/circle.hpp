//! @file circle.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include "core/vector2.hpp"
#include "graphics/color.hpp"

namespace sunny {

class DrawContext;

struct Circle {
  constexpr Circle(Vector2 center, float radius) : center(center), radius(radius) {}

  //! @brief 中心と半径から円を作る。
  //! @param[in] center 中心の論理座標。
  //! @param[in] radius 論理ピクセル単位の半径。
  //! @return 指定した中心と半径の円。
  [[nodiscard]] static constexpr Circle Create(Vector2 center, float radius) {
    return Circle{center, radius};
  }

  //! @brief 点が境界を含む円の内部にあるかを判定する。
  [[nodiscard]] bool Contain(Vector2 point) const;

  void Draw(DrawContext& draw, Color color) const;

  //! @brief 図形の内側に枠を描画する。枠で内部が埋まる場合は塗りつぶす。
  //! @param[in,out] draw 描画コマンドの記録先。
  //! @param[in] thickness 論理ピクセル単位の線幅。正の有限値を指定する。
  //! @param[in] color 枠の色。
  void DrawFrame(DrawContext& draw, float thickness, Color color) const;

  Vector2 center{};
  float radius{};
};

}  // namespace sunny
