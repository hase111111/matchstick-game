//! @file win32_input.cpp
//! @copyright 2026 Taisei Hasegawa

#include "win32_input.hpp"

#include <windowsx.h>

#include "core/integer_types.hpp"

namespace sunny {
namespace {

void SetButton(ButtonState& state, bool down) {
  if (state.down == down) {
    return;
  }
  state.down = down;
  state.pressed |= down;
  state.released |= !down;
}

}  // namespace

CanvasViewport Win32Input::Viewport(HWND window) const {
  RECT client{};
  GetClientRect(window, &client);
  return FitCanvas(client.right, client.bottom, canvas_width_, canvas_height_);
}

std::optional<Vector2> Win32Input::ToLogical(HWND window, POINT point) const {
  const auto viewport = Viewport(window);
  if (viewport.scale <= 0 || point.x < viewport.x || point.y < viewport.y ||
      point.x >= viewport.x + viewport.width || point.y >= viewport.y + viewport.height) {
    return std::nullopt;
  }
  return Vector2{(point.x - viewport.x) / viewport.scale,
               (point.y - viewport.y) / viewport.scale};
}

void Win32Input::SetMouseButton(HWND window, MouseButton button, bool down, LPARAM position) {
  auto& state = input_.buttons_[static_cast<uint8>(button)];
  if (down && !state.down) {
    state.press_position = ToLogical(window, {GET_X_LPARAM(position), GET_Y_LPARAM(position)});
    SetCapture(window);
  }
  SetButton(state, down);
  if (!down && GetCapture() == window &&
      !input_.mouse(MouseButton::kLeft).down &&
      !input_.mouse(MouseButton::kRight).down &&
      !input_.mouse(MouseButton::kMiddle).down) {
    ReleaseCapture();
  }
}

void Win32Input::ReleaseMouseButtons() {
  for (auto& button : input_.buttons_) {
    SetButton(button, false);
  }
}

bool Win32Input::HandleMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
      if (wparam < input_.keys_.size()) {
        SetButton(input_.keys_[wparam], message == WM_KEYDOWN || message == WM_SYSKEYDOWN);
      }
      // Keep normal system-key behavior, including Alt+F4.
      return message == WM_KEYDOWN || message == WM_KEYUP;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
      SetMouseButton(window, MouseButton::kLeft, message == WM_LBUTTONDOWN, lparam);
      return true;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
      SetMouseButton(window, MouseButton::kRight, message == WM_RBUTTONDOWN, lparam);
      return true;
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
      SetMouseButton(window, MouseButton::kMiddle, message == WM_MBUTTONDOWN, lparam);
      return true;
    case WM_KILLFOCUS:
      for (auto& key : input_.keys_) {
        SetButton(key, false);
      }
      ReleaseMouseButtons();
      if (GetCapture() == window) {
        ReleaseCapture();
      }
      return false;
    case WM_CAPTURECHANGED:
      ReleaseMouseButtons();
      return false;
    default:
      return false;
  }
}

const Input& Win32Input::Snapshot(HWND window) {
  POINT cursor{};
  input_.cursor_ = GetCursorPos(&cursor) && ScreenToClient(window, &cursor)
                       ? ToLogical(window, cursor)
                       : std::nullopt;
  return input_;
}

void Win32Input::ClearEdges() {
  for (auto& key : input_.keys_) {
    key.pressed = key.released = false;
  }
  for (auto& button : input_.buttons_) {
    button.pressed = button.released = false;
    button.press_position.reset();
  }
}

}  // namespace sunny
