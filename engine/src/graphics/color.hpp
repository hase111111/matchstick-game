//! @file color.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

namespace sunny {

//! @brief 0 から 1 のリニア RGB とストレートアルファ。
struct Color {
  float red;
  float green;
  float blue;
  float alpha = 1;
};

}  // namespace sunny
