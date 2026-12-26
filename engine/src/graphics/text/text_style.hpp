//! @file text_style.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <string>

namespace sunny {

struct TextStyle {
  std::wstring font_family = L"Segoe UI";
  std::wstring locale = L"";
  float size = 24.0f;
};

}  // namespace sunny
