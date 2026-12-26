//! @file button_state.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

namespace sunny {

struct ButtonState {
  bool down = false;
  bool pressed = false;
  bool released = false;
};

}  // namespace sunny
