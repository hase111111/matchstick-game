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
  // 0 の場合は対応する論理解像度を初期クライアントサイズに使う。
  int32 client_width = 0;
  int32 client_height = 0;
  // GPU が対応している場合に 4× MSAA を使用する。
  bool msaa_4x = false;
};

}  // namespace sunny
