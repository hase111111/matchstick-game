//! @file arc.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include "core/vector2.hpp"
#include "graphics/color.hpp"

namespace sunny {

class DrawContext;

struct Arc {
  constexpr Arc(Vector2 center, float radius, float start_radians, float sweep_radians)
      : center(center), radius(radius), start_radians(start_radians), sweep_radians(sweep_radians) {}

  //! @brief 中心、外半径、開始角、掃引角から円弧を作る。
  //! @param[in] center 中心の論理座標。
  //! @param[in] radius 論理ピクセル単位の外半径。
  //! @param[in] start_radians 右向きを0とし、時計回りを正とするラジアン角。
  //! @param[in] sweep_radians 開始角からのラジアン角。正は時計回り、負は反時計回り。
  //! @return 指定した位置と角度の円弧。
  [[nodiscard]] static constexpr Arc Create(
      Vector2 center, float radius, float start_radians, float sweep_radians) {
    return Arc{center, radius, start_radians, sweep_radians};
  }

  //! @brief 外半径から内側に向かって線幅を取って円弧を描画する。
  //! @param[in,out] draw 描画コマンドの記録先。
  //! @param[in] thickness 論理ピクセル単位の線幅。
  //! @param[in] color 円弧の色。
  void Draw(DrawContext& draw, float thickness, Color color) const;

  //! @brief 点が端点を含む円弧上にあるかを判定する。描画時の線幅は含まない。
  [[nodiscard]] bool Contain(Vector2 point) const;

  Vector2 center{};
  float radius{};
  float start_radians{};
  float sweep_radians{};
};

}  // namespace sunny
