#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "geometry.hpp"

namespace sunny {

struct ButtonState {
  bool down = false;
  bool pressed = false;
  bool released = false;
};

// Values follow Win32 virtual-key codes.
enum class Key : uint8_t {
  kBackspace = 0x08, kTab = 0x09, kEnter = 0x0D, kShift = 0x10,
  kControl = 0x11, kAlt = 0x12, kEscape = 0x1B, kSpace = 0x20,
  kLeft = 0x25, kUp = 0x26, kRight = 0x27, kDown = 0x28,
  kA = 'A', kD = 'D', kS = 'S', kW = 'W',
};

enum class MouseButton : uint8_t { kLeft, kRight, kMiddle };

struct MouseButtonState : ButtonState {
  // Logical coordinates of the press edge, if it occurred inside the canvas.
  std::optional<Point> press_position;
};

class Input {
 public:
  const ButtonState& keyboard(Key key) const {
    return keys_[static_cast<uint8_t>(key)];
  }

  const MouseButtonState& mouse(MouseButton button) const {
    return buttons_[static_cast<uint8_t>(button)];
  }

  std::optional<Point> cursor() const { return cursor_; }

 private:
  friend class Win32Input;
  std::array<ButtonState, 256> keys_{};
  std::array<MouseButtonState, 3> buttons_{};
  std::optional<Point> cursor_;
};

}  // namespace sunny
