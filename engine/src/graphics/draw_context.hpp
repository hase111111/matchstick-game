//! @file draw_context.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <variant>
#include <vector>

#include "graphics/geometry/triangle.hpp"
#include "texture_draw.hpp"

namespace sunny {

using DrawCommand = std::variant<Triangle, TextureDraw>;

//! @brief OnDraw の呼び出し中に描画を順番に記録する。
class DrawContext {
 public:
  DrawContext(const DrawContext&) = delete;
  DrawContext& operator=(const DrawContext&) = delete;

 private:
  friend class SunnyEngine;
  friend class Texture;
  friend class Font;
  friend struct Triangle;

  explicit DrawContext(std::vector<DrawCommand>& commands) : commands_(commands) {}
  std::vector<DrawCommand>& commands_;
  bool valid_ = true;
};

}  // namespace sunny
