//! @file text.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <optional>
#include <string_view>

#include "text_image.hpp"
#include "text_metrics.hpp"
#include "text_style.hpp"

namespace sunny {

std::optional<TextMetrics> MeasureText(std::wstring_view text, const TextStyle& style);
std::optional<TextImage> RasterizeText(std::wstring_view text, const TextStyle& style);

}  // namespace sunny
