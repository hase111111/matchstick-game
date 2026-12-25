/** @file application.cpp
 *  @copyright Taisei Hasegawa
 */
#include <sunny/application.hpp>
#include <sunny/png.hpp>

#include "graphics/vulkan/presenter.hpp"
#include "platform/win32/input.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <utility>
#include <vector>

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

  void Advance(double elapsed, HWND window, Win32Input& input, const auto& update) {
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

bool verify_presentation(VulkanPresenter& presenter, const auto& draw) {
  const auto previous_frames = presenter.presented_frames();
  for (int attempt = 0; attempt < 3; ++attempt) {
    if (!draw()) {
      return false;
    }
    if (presenter.presented_frames() != previous_frames) {
      return true;
    }
  }
  std::fputs("The smoke test could not present a frame.\n", stderr);
  return false;
}

bool verify_input(HWND window, Win32Input& input, const Sprite& target, const auto& update) {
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
               const SpriteScene& scene, const auto& update, const auto& draw, bool smoke_test) {
  ShowWindow(window, SW_SHOWNORMAL);
  if (smoke_test) {
    if (!verify_presentation(presenter, draw)) {
      return 1;
    }
    if (!SetWindowPos(window, nullptr, 0, 0, 800, 500, SWP_NOMOVE | SWP_NOZORDER)) {
      std::fprintf(stderr, "SetWindowPos failed (%lu).\n", GetLastError());
      return 1;
    }
    if (!verify_presentation(presenter, draw)) {
      return 1;
    }
    if (!scene.sprites.empty() &&
        !verify_input(window, input, scene.sprites.back(), update)) {
      return 1;
    }
    ShowWindow(window, SW_MINIMIZE);
    if (!IsIconic(window)) {
      std::fputs("The smoke test window did not minimize.\n", stderr);
      return 1;
    }
    ShowWindow(window, SW_RESTORE);
    if (IsIconic(window) || !verify_presentation(presenter, draw)) {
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
      ticks.Advance(std::chrono::duration<double>(now - previous).count(), window, input, update);
      previous = now;
      if (!draw()) {
        return 1;
      }
    }
  }
}

}  // namespace

struct SunnyEngine::State {
  enum class Phase { kReady, kStarting, kRunning, kDrawing, kFinished };

  State(int width, int height)
      : input(static_cast<float>(width), static_cast<float>(height)),
        surface(std::make_unique<VulkanSurface>()),
        presenter(std::make_unique<VulkanPresenter>(
            *surface, VkExtent2D{static_cast<uint32_t>(width), static_cast<uint32_t>(height)}, scene)) {}

  ~State() {
    presenter.reset();
    surface.reset();
    if (window) {
      DestroyWindow(window);
    }
    if (class_registered) {
      UnregisterClassW(window_class_name, application);
    }
  }

  HINSTANCE application = GetModuleHandleW(nullptr);
  bool class_registered = false;
  HWND window = nullptr;
  Win32Input input;
  SpriteScene scene{};
  std::unique_ptr<VulkanSurface> surface;
  std::unique_ptr<VulkanPresenter> presenter;
  std::vector<PngImage> pending_textures;
  std::size_t texture_count = 0;
  std::vector<Sprite> sprites;
  std::vector<Triangle> triangles;
  Phase phase = Phase::kReady;
  bool valid_frame = true;
};

SunnyEngine::SunnyEngine(std::unique_ptr<IGameBase> game) : game_(std::move(game)) {}
SunnyEngine::~SunnyEngine() = default;

bool SunnyEngine::Initialize(const WindowConfig& config) {
  if (state_ || !game_) {
    return false;
  }
  if (config.width <= 0 || config.height <= 0) {
    std::fputs("The logical screen dimensions must be positive.\n", stderr);
    return false;
  }

  auto state = std::make_unique<State>(config.width, config.height);
  WNDCLASSW window_class{};
  window_class.lpfnWndProc = window_proc;
  window_class.hInstance = state->application;
  window_class.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
  window_class.lpszClassName = window_class_name;
  if (RegisterClassW(&window_class) == 0) {
    std::fprintf(stderr, "RegisterClassW failed (%lu).\n", GetLastError());
    return false;
  }
  state->class_registered = true;

  constexpr DWORD style = WS_OVERLAPPEDWINDOW;
  RECT bounds{0, 0, config.width, config.height};
  AdjustWindowRect(&bounds, style, FALSE);
  state->window = CreateWindowExW(
    0, window_class_name, config.title.c_str(), style, CW_USEDEFAULT, CW_USEDEFAULT,
    bounds.right - bounds.left, bounds.bottom - bounds.top,
    nullptr, nullptr, state->application, &state->input
  );
  if (!state->window) {
    std::fprintf(stderr, "CreateWindowExW failed (%lu).\n", GetLastError());
    return false;
  }
  if (!state->surface->initialize(state->application, state->window) ||
      !state->presenter->initialize()) {
    return false;
  }
  state_ = std::move(state);
  return true;
}

std::optional<std::size_t> SunnyEngine::LoadTexture(const std::filesystem::path& path) {
  if (!state_ || state_->phase != State::Phase::kStarting) {
    return std::nullopt;
  }
  auto image = LoadPng(path);
  if (!image) {
    return std::nullopt;
  }
  state_->pending_textures.push_back(std::move(*image));
  return state_->pending_textures.size() - 1;
}

std::optional<std::size_t> SunnyEngine::LoadTexture(TextureView texture) {
  if (!state_ || state_->phase != State::Phase::kStarting) {
    return std::nullopt;
  }
  const uint64_t pixels = static_cast<uint64_t>(texture.width) * texture.height;
  if (pixels == 0 || pixels > std::numeric_limits<std::size_t>::max() / 4 ||
      texture.pixels.size() != pixels * 4) {
    std::fputs("Invalid RGBA8 sprite texture dimensions or pixel size.\n", stderr);
    return std::nullopt;
  }
  state_->pending_textures.push_back({texture.width, texture.height,
                                     {texture.pixels.begin(), texture.pixels.end()}});
  return state_->pending_textures.size() - 1;
}

void SunnyEngine::Submit(std::span<const Sprite> sprites, std::span<const Triangle> triangles) {
  if (!state_ || state_->phase != State::Phase::kDrawing) {
    return;
  }
  auto& state = *state_;
  for (const Sprite& sprite : sprites) {
    if (sprite.texture_index >= state.texture_count) {
      std::fputs("A sprite refers to a missing texture.\n", stderr);
      state.valid_frame = false;
      return;
    }
  }
  state.sprites.insert(state.sprites.end(), sprites.begin(), sprites.end());
  state.triangles.insert(state.triangles.end(), triangles.begin(), triangles.end());
}

int SunnyEngine::Run(bool smoke_test) {
  if (!state_ || state_->phase != State::Phase::kReady) {
    return 1;
  }
  auto& state = *state_;
  state.phase = State::Phase::kStarting;
  const bool started = game_->OnStart(*this);
  state.phase = State::Phase::kFinished;
  if (!started) {
    return 1;
  }

  {
    std::vector<TextureView> views;
    views.reserve(state.pending_textures.size());
    for (const auto& texture : state.pending_textures) {
      views.push_back(texture.View());
    }
    if (!state.presenter->load_textures(views)) {
      return 1;
    }
    state.texture_count = views.size();
  }
  state.pending_textures.clear();

  state.phase = State::Phase::kRunning;
  const auto update = [this](const Input& input, double seconds) {
    game_->OnUpdate(input, seconds);
  };
  const auto draw = [&] {
    state.sprites.clear();
    state.triangles.clear();
    state.valid_frame = true;
    state.phase = State::Phase::kDrawing;
    game_->OnDraw(*this);
    state.phase = State::Phase::kRunning;
    state.scene = {state.sprites, state.triangles};
    return state.valid_frame && draw_client(*state.presenter, state.window);
  };
  const int result = run_window(*state.presenter, state.window, state.input, state.scene,
                                update, draw, smoke_test);
  state.phase = State::Phase::kFinished;
  ShowWindow(state.window, SW_HIDE);
  return result;
}

}  // namespace sunny
