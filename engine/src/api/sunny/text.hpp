#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "sprite.hpp"

namespace sunny {

struct TextStyle {
  std::wstring font_family = L"Segoe UI";
  std::wstring locale = L"";
  float size = 24.0f;
};

struct TextMetrics {
  float width;
  float width_with_trailing_spaces;
  float height;
};

//! @brief 書式を保持し、指定された文字列を描画する共有リソース。
class Font {
 public:
  ~Font();
  Font(const Font&) = delete;
  Font& operator=(const Font&) = delete;

  //! @brief レイアウトの左上を論理座標で指定して描画する。
  void Draw(DrawContext& draw, std::wstring_view text, Point top_left) const;

 private:
  friend class ResourceLoader;
  explicit Font(const TextStyle& style);
  struct State;
  std::unique_ptr<State> state_;
};

struct TextImage {
  TextMetrics metrics;
  // Position of the layout's top-left within the pixel buffer.
  Point origin;
  uint32_t width;
  uint32_t height;
  std::vector<uint8_t> pixels;

  TextureView View() const { return {width, height, pixels}; }
};

std::optional<TextMetrics> MeasureText(std::wstring_view text, const TextStyle& style);
std::optional<TextImage> RasterizeText(std::wstring_view text, const TextStyle& style);

}  // namespace sunny
