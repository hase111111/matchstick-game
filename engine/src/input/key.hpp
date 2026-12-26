//! @file key.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include "core/integer_types.hpp"

namespace sunny {

// Values follow Win32 virtual-key codes.
enum class Key : uint8 {
  kBackspace = 0x08, kTab = 0x09, kEnter = 0x0D, kShift = 0x10,
  kControl = 0x11, kAlt = 0x12, kEscape = 0x1B, kSpace = 0x20,
  kLeft = 0x25, kUp = 0x26, kRight = 0x27, kDown = 0x28,
  kA = 'A', kD = 'D', kS = 'S', kW = 'W',
};

}  // namespace sunny
