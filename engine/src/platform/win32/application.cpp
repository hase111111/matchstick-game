#include <sunny/application.hpp>

#include "graphics/vulkan/presenter.hpp"

#include <cstdio>

namespace sunny {
namespace {

constexpr wchar_t window_class_name[] = L"SunnyEngineWindow";

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
  if (message == WM_CLOSE) {
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(window, message, wparam, lparam);
}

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

int run_window(VulkanPresenter& presenter, HWND window, bool smoke_test) {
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
    ShowWindow(window, SW_MINIMIZE);
    if (!IsIconic(window)) {
      std::fputs("The smoke test window did not minimize.\n", stderr);
      return 1;
    }
    ShowWindow(window, SW_RESTORE);
    if (IsIconic(window) || !verify_presentation(presenter, window)) {
      return 1;
    }
    std::puts("Sunny Engine completed drawing before resize, after resize, and after restore.");
    return 0;
  }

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
    } else if (!draw_client(presenter, window)) {
      return 1;
    }
  }
}

}  // namespace

int run(const wchar_t* title, int width, int height, const SpriteScene& scene, bool smoke_test) {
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
  RECT bounds{0, 0, width, height};
  AdjustWindowRect(&bounds, style, FALSE);
  const HWND window = CreateWindowExW(
    0, window_class_name, title, style, CW_USEDEFAULT, CW_USEDEFAULT,
    bounds.right - bounds.left, bounds.bottom - bounds.top,
    nullptr, nullptr, application, nullptr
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
      ? run_window(presenter, window, smoke_test)
      : 1;
  }

  DestroyWindow(window);
  UnregisterClassW(window_class_name, application);
  return result;
}

}  // namespace sunny
