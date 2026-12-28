//! @file font.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <memory>
#include <string_view>

#include "core/vector2.hpp"
#include "graphics/image/texture_filter.hpp"
#include "text_style.hpp"

namespace sunny {

class DrawContext;

//! @brief 書式を保持し、指定された文字列を描画する共有リソース。
class Font {
 public:
  ~Font();
  Font(const Font&) = delete;
  Font& operator=(const Font&) = delete;

  //! @brief レイアウトの左上を論理座標で指定して描画する。
  void Draw(DrawContext& draw, std::wstring_view text, Vector2 top_left) const;

 private:
  friend class ResourceLoader;
  Font(const TextStyle& style, TextureFilter filter);
  struct State;
  std::unique_ptr<State> state_;
};

}  // namespace sunny
