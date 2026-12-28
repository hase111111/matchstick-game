//! @file rectangle.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include "core/vector2.hpp"
#include "graphics/color.hpp"

namespace sunny {

class DrawContext;

struct Rectangle {
  constexpr Rectangle(Vector2 top_left, float width, float height)
      : top_left(top_left), width(width), height(height) {}

  //! @brief 左上の座標と寸法から長方形を作る。
  //! @param[in] top_left 左上の論理座標。
  //! @param[in] width 論理ピクセル単位の幅。
  //! @param[in] height 論理ピクセル単位の高さ。
  //! @return 指定した位置と寸法の長方形。
  [[nodiscard]] static constexpr Rectangle Create(Vector2 top_left, float width, float height) {
    return Rectangle{top_left, width, height};
  }

  //! @brief 左上と右下の座標から長方形を作る。
  //! @param[in] top_left 左上の論理座標。
  //! @param[in] bottom_right 右下の論理座標。各成分は左上の対応する成分以上とする。
  //! @return 2点の座標差を幅と高さにした長方形。
  [[nodiscard]] static constexpr Rectangle Create(Vector2 top_left, Vector2 bottom_right) {
    const Vector2 size = bottom_right - top_left;
    return Create(top_left, size.x, size.y);
  }

  //! @brief 点が境界を含む長方形の内部にあるかを判定する。
  [[nodiscard]] bool Contain(Vector2 point) const;

  void Draw(DrawContext& draw, Color color) const;

  //! @brief 図形の内側に枠を描画する。枠で内部が埋まる場合は塗りつぶす。
  //! @param[in,out] draw 描画コマンドの記録先。
  //! @param[in] thickness 論理ピクセル単位の線幅。正の有限値を指定する。
  //! @param[in] color 枠の色。
  void DrawFrame(DrawContext& draw, float thickness, Color color) const;

  Vector2 top_left{};
  float width{};
  float height{};
};

}  // namespace sunny
