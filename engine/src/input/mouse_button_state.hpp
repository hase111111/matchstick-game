//! @file mouse_button_state.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <optional>

#include "button_state.hpp"
#include "core/vector2.hpp"

namespace sunny {

struct MouseButtonState : ButtonState {
  // Logical coordinates of the press edge, if it occurred inside the canvas.
  std::optional<Vector2> press_position;
};

}  // namespace sunny
