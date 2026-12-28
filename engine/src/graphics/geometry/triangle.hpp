//! @file triangle.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include "core/vector2.hpp"
#include "graphics/color.hpp"

namespace sunny {

class DrawContext;

struct Triangle {
  constexpr Triangle(Vector2 a, Vector2 b, Vector2 c) : a(a), b(b), c(c) {}

  //! @brief 3つの頂点から三角形を作る。
  //! @param[in] a 第1頂点の論理座標。
  //! @param[in] b 第2頂点の論理座標。
  //! @param[in] c 第3頂点の論理座標。
  //! @return 指定した3点を頂点とする三角形。
  [[nodiscard]] static constexpr Triangle Create(Vector2 a, Vector2 b, Vector2 c) {
    return Triangle{a, b, c};
  }

  //! @brief 点が境界を含む三角形の内部にあるかを判定する。
  [[nodiscard]] bool Contain(Vector2 point) const;

  void Draw(DrawContext& draw, Color color) const;

  //! @brief 図形の内側に枠を描画する。枠で内部が埋まる場合は塗りつぶす。
  //! @param[in,out] draw 描画コマンドの記録先。
  //! @param[in] thickness 論理ピクセル単位の線幅。正の有限値を指定する。
  //! @param[in] color 枠の色。
  void DrawFrame(DrawContext& draw, float thickness, Color color) const;

  Vector2 a{};
  Vector2 b{};
  Vector2 c{};
};

}  // namespace sunny
