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
