//! @file window_config.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <string>

namespace sunny {

struct WindowConfig {
  std::wstring title;
  int width = 0;
  int height = 0;
};

}  // namespace sunny
