//! @file window_config.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <string>

#include "core/integer_types.hpp"

namespace sunny {

struct WindowConfig {
  std::wstring title;
  int32 width = 0;
  int32 height = 0;
};

}  // namespace sunny
