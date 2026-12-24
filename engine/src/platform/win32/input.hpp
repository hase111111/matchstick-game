#pragma once

#include <windows.h>

#include <sunny/input.hpp>

#include "graphics/canvas_viewport.hpp"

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
  std::optional<Point> ToLogical(HWND window, POINT point) const;
  void SetMouseButton(HWND window, MouseButton button, bool down, LPARAM position);
  void ReleaseMouseButtons();

  float canvas_width_;
  float canvas_height_;
  Input input_;
};

}  // namespace sunny
