//! @file input.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <array>
#include <optional>

#include "button_state.hpp"
#include "core/integer_types.hpp"
#include "graphics/geometry/point.hpp"
#include "key.hpp"
#include "mouse_button.hpp"
#include "mouse_button_state.hpp"

namespace sunny {

class Input {
 public:
  const ButtonState& keyboard(Key key) const {
    return keys_[static_cast<uint8>(key)];
  }

  const MouseButtonState& mouse(MouseButton button) const {
    return buttons_[static_cast<uint8>(button)];
  }

  std::optional<Point> cursor() const { return cursor_; }

 private:
  friend class Win32Input;
  std::array<ButtonState, 256> keys_{};
  std::array<MouseButtonState, 3> buttons_{};
  std::optional<Point> cursor_;
};

}  // namespace sunny
