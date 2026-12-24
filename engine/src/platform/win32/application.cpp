#include <sunny/application.hpp>

#include "graphics/vulkan/presenter.hpp"
#include "platform/win32/input.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

namespace sunny {
namespace {

constexpr wchar_t window_class_name[] = L"SunnyEngineWindow";

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
  if (message == WM_NCCREATE) {
    const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
    SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
  }
  auto* input = reinterpret_cast<Win32Input*>(GetWindowLongPtrW(window, GWLP_USERDATA));
  if (input && input->HandleMessage(window, message, wparam, lparam)) {
    return 0;
  }
  if (message == WM_CLOSE) {
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(window, message, wparam, lparam);
}

class FixedUpdate {
 public:
  static constexpr double kStepSeconds = 1.0 / 60.0;

  void Advance(double elapsed, HWND window, Win32Input& input, const GameUpdate& update) {
    constexpr double kMaxCatchUpSeconds = 0.25;
    accumulated_ += std::min(elapsed, kMaxCatchUpSeconds);
    while (accumulated_ >= kStepSeconds) {
      update(input.Snapshot(window), kStepSeconds);
      input.ClearEdges();
      accumulated_ -= kStepSeconds;
    }
  }

  void Reset() { accumulated_ = 0; }

 private:
  double accumulated_ = 0;
};

bool draw_client(VulkanPresenter& presenter, HWND window) {
  RECT client{};
  if (!GetClientRect(window, &client)) {
    std::fprintf(stderr, "GetClientRect failed (%lu).\n", GetLastError());
    return false;
  }
  return presenter.draw({static_cast<uint32_t>(client.right), static_cast<uint32_t>(client.bottom)});
}

bool verify_presentation(VulkanPresenter& presenter, HWND window) {
  const auto previous_frames = presenter.presented_frames();
  for (int attempt = 0; attempt < 3; ++attempt) {
    if (!draw_client(presenter, window)) {
      return false;
    }
    if (presenter.presented_frames() != previous_frames) {
      return true;
    }
  }
  std::fputs("The smoke test could not present a frame.\n", stderr);
  return false;
}

bool verify_input(HWND window, Win32Input& input, const Sprite& target, const GameUpdate& update) {
  const auto viewport = input.Viewport(window);
  const auto x = std::lround(viewport.x + target.x * viewport.scale);
  const auto y = std::lround(viewport.y + target.y * viewport.scale);
  const auto position = MAKELPARAM(x, y);
  SendMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, position);
  SendMessageW(window, WM_KEYDOWN, 'A', 0);
  SendMessageW(window, WM_KEYDOWN, 'A', 0);
  FixedUpdate ticks;
  int updates = 0;
  bool valid = true;
  const auto observe = [&](const Input& snapshot, double step_seconds) {
    const auto& mouse = snapshot.mouse(MouseButton::kLeft);
    const auto& key = snapshot.keyboard(Key::kA);
    if (updates == 0) {
      valid = mouse.down && mouse.pressed && mouse.press_position &&
              std::abs(mouse.press_position->x - target.x) < 1.0f &&
              std::abs(mouse.press_position->y - target.y) < 1.0f &&
              key.down && key.pressed;
    } else if (updates == 1) {
      valid &= mouse.down && !mouse.pressed && key.down && !key.pressed;
    } else {
      valid &= !mouse.down && mouse.released && !key.down && key.released;
    }
    valid &= step_seconds == FixedUpdate::kStepSeconds;
    ++updates;
    update(snapshot, step_seconds);
  };
  constexpr double step = FixedUpdate::kStepSeconds;
  ticks.Advance(step / 2, window, input, observe);
  valid &= updates == 0;
  ticks.Advance(step / 2, window, input, observe);
  ticks.Advance(step, window, input, observe);
  SendMessageW(window, WM_LBUTTONUP, 0, position);
  SendMessageW(window, WM_KEYUP, 'A', 0);
  ticks.Advance(step, window, input, observe);
  if (!valid || updates != 3) {
    std::fputs("The fixed update or resized window input check failed.\n", stderr);
    return false;
  }
  return true;
}

int run_window(VulkanPresenter& presenter, HWND window, Win32Input& input,
               const SpriteScene& scene, const GameUpdate& update, bool smoke_test) {
  ShowWindow(window, SW_SHOWNORMAL);
  if (smoke_test) {
    if (!verify_presentation(presenter, window)) {
      return 1;
    }
    if (!SetWindowPos(window, nullptr, 0, 0, 800, 500, SWP_NOMOVE | SWP_NOZORDER)) {
      std::fprintf(stderr, "SetWindowPos failed (%lu).\n", GetLastError());
      return 1;
    }
    if (!verify_presentation(presenter, window)) {
      return 1;
    }
    if (update && !scene.sprites.empty() &&
        !verify_input(window, input, scene.sprites.back(), update)) {
      return 1;
    }
    ShowWindow(window, SW_MINIMIZE);
    if (!IsIconic(window)) {
      std::fputs("The smoke test window did not minimize.\n", stderr);
      return 1;
    }
    ShowWindow(window, SW_RESTORE);
    if (IsIconic(window) || !verify_presentation(presenter, window)) {
      return 1;
    }
    std::puts("Sunny Engine passed presentation, resize, restore, and fixed-step input checks.");
    return 0;
  }

  using Clock = std::chrono::steady_clock;
  auto previous = Clock::now();
  FixedUpdate ticks;
  for (;;) {
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
      if (message.message == WM_QUIT) {
        return static_cast<int>(message.wParam);
      }
      TranslateMessage(&message);
      DispatchMessageW(&message);
    }
    if (IsIconic(window)) {
      if (!WaitMessage()) {
        std::fprintf(stderr, "WaitMessage failed (%lu).\n", GetLastError());
        return 1;
      }
      previous = Clock::now();
      ticks.Reset();
      input.ClearEdges();
    } else {
      const auto now = Clock::now();
      if (update) {
        ticks.Advance(std::chrono::duration<double>(now - previous).count(), window, input, update);
      }
      previous = now;
      if (!draw_client(presenter, window)) {
        return 1;
      }
    }
  }
}

}  // namespace

int run(const wchar_t* title, int width, int height, const SpriteScene& scene,
        const GameUpdate& update, bool smoke_test) {
  if (width <= 0 || height <= 0) {
    std::fputs("The logical screen dimensions must be positive.\n", stderr);
    return 1;
  }
  for (const Sprite& sprite : scene.sprites) {
    if (sprite.texture_index >= scene.textures.size()) {
      std::fputs("A sprite refers to a missing texture.\n", stderr);
      return 1;
    }
  }
  const HINSTANCE application = GetModuleHandleW(nullptr);
  WNDCLASSW window_class{};
  window_class.lpfnWndProc = window_proc;
  window_class.hInstance = application;
  window_class.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
  window_class.lpszClassName = window_class_name;
  if (RegisterClassW(&window_class) == 0) {
    std::fprintf(stderr, "RegisterClassW failed (%lu).\n", GetLastError());
    return 1;
  }

  constexpr DWORD style = WS_OVERLAPPEDWINDOW;
  Win32Input input(static_cast<float>(width), static_cast<float>(height));
  RECT bounds{0, 0, width, height};
  AdjustWindowRect(&bounds, style, FALSE);
  const HWND window = CreateWindowExW(
    0, window_class_name, title, style, CW_USEDEFAULT, CW_USEDEFAULT,
    bounds.right - bounds.left, bounds.bottom - bounds.top,
    nullptr, nullptr, application, &input
  );
  if (window == nullptr) {
    std::fprintf(stderr, "CreateWindowExW failed (%lu).\n", GetLastError());
    UnregisterClassW(window_class_name, application);
    return 1;
  }

  int result = 0;
  {
    VulkanSurface surface;
    VulkanPresenter presenter(surface, {static_cast<uint32_t>(width), static_cast<uint32_t>(height)}, scene);
    result = surface.initialize(application, window) && presenter.initialize()
      ? run_window(presenter, window, input, scene, update, smoke_test)
      : 1;
  }

  DestroyWindow(window);
  UnregisterClassW(window_class_name, application);
  return result;
}

}  // namespace sunny
