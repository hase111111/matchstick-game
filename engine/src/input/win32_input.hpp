//! @file win32_input.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <windows.h>

#include "graphics/canvas_viewport.hpp"
#include "input.hpp"

namespace sunny {

class Win32Input {
 public:
  Win32Input(float canvas_width, float canvas_height)
      : canvas_width_(canvas_width), canvas_height_(canvas_height) {}

  bool HandleMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
  const Input& Snapshot(HWND window);
  void ClearEdges();
  CanvasViewport Viewport(HWND window) const;

 private:
  std::optional<Vector2> ToLogical(HWND window, POINT point) const;
  void SetMouseButton(HWND window, MouseButton button, bool down, LPARAM position);
  void ReleaseMouseButtons();

  float canvas_width_;
  float canvas_height_;
  Input input_;
};

}  // namespace sunny
