//! @file application.cpp
//! @copyright Taisei Hasegawa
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

constexpr wchar_t kWindowClassName[] = L"SunnyEngineWindow";

//! @brief Win32 メッセージを入力処理へ渡し、ウィンドウを閉じるときに終了を通知する。
LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
  if (message == WM_NCCREATE) {
    // 作成時に渡された入力管理を、このウィンドウの後続メッセージでも参照できるようにする。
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

//! @class FixedUpdate
//! @brief 経過時間を蓄積し、1/60 秒刻みで入力を渡してゲームを更新する。
class FixedUpdate {
 public:
  static constexpr double kStepSeconds = 1.0 / 60.0;

  void Advance(double elapsed, HWND window, Win32Input& input, const auto& update) {
    // 長い停止のあとに固定更新が一度に集中しないよう、加算する経過時間に上限を設ける。
    constexpr double kMaxCatchUpSeconds = 0.25;
    accumulated_ += std::min(elapsed, kMaxCatchUpSeconds);
    while (accumulated_ >= kStepSeconds) {
      // 押下・解放は、同じフレームで固定更新が複数回走っても一度だけ渡す。
      update(input.Snapshot(window), kStepSeconds);
      input.ClearEdges();
      accumulated_ -= kStepSeconds;
    }
  }

  void Reset() { accumulated_ = 0; }

 private:
  double accumulated_ = 0;
};

//! @brief 現在のクライアント領域のサイズを取得し、記録した描画命令を Vulkan で描画する。
bool DrawClient(VulkanPresenter& presenter, HWND window, std::span<const DrawCommand> draws) {
  RECT client{};
  if (!GetClientRect(window, &client)) {
    std::fprintf(stderr, "GetClientRect failed (%lu).\n", GetLastError());
    return false;
  }
  return presenter.Draw({static_cast<uint32_t>(client.right), static_cast<uint32_t>(client.bottom)}, draws);
}

//! @brief 最大3回の描画を試み、画面に提示したフレーム数が増えたことを確認する。
bool VerifyPresentation(VulkanPresenter& presenter, const auto& draw) {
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

//! @brief マウスとキーの入力を送信し、固定更新ごとの入力状態とクリック位置の座標変換を検証する。
bool VerifyInput(HWND window, Win32Input& input, TexturePlacement target, const auto& update) {
  // 描画位置をクライアント座標に変換し、クリック時に元の論理座標に戻るか確認する。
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

//! @brief ウィンドウを表示し、通常時はメッセージ処理・更新・描画を繰り返す。スモークテスト時は表示と入力を検証する。
int RunWindow(VulkanPresenter& presenter, HWND window, Win32Input& input,
               const std::vector<DrawCommand>& commands, const auto& update, const auto& draw, bool smoke_test) {
  ShowWindow(window, SW_SHOWNORMAL);
  if (smoke_test) {
    if (!VerifyPresentation(presenter, draw)) {
      return 1;
    }
    if (!SetWindowPos(window, nullptr, 0, 0, 800, 500, SWP_NOMOVE | SWP_NOZORDER)) {
      std::fprintf(stderr, "SetWindowPos failed (%lu).\n", GetLastError());
      return 1;
    }
    if (!VerifyPresentation(presenter, draw)) {
      return 1;
    }
    const auto target = std::find_if(commands.rbegin(), commands.rend(), [](const auto& command) {
      return std::holds_alternative<TextureDraw>(command);
    });
    if (target != commands.rend() &&
        !VerifyInput(window, input, std::get<TextureDraw>(*target).placement, update)) {
      return 1;
    }
    ShowWindow(window, SW_MINIMIZE);
    if (!IsIconic(window)) {
      std::fputs("The smoke test window did not minimize.\n", stderr);
      return 1;
    }
    ShowWindow(window, SW_RESTORE);
    if (IsIconic(window) || !VerifyPresentation(presenter, draw)) {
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
    // 最小化中は更新・描画を休止し、復帰時に待機時間や入力の変化を持ち越さない。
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
  enum class Phase { kReady, kRunning, kFinished };

  State(int width, int height)
      : input(static_cast<float>(width), static_cast<float>(height)),
        surface(std::make_unique<VulkanSurface>()),
        presenter(std::make_unique<VulkanPresenter>(
            *surface, VkExtent2D{static_cast<uint32_t>(width), static_cast<uint32_t>(height)})) {}

  ~State() {
    // 描画側、Vulkan サーフェス、Win32 ウィンドウの順に解放する。
    presenter.reset();
    surface.reset();
    if (window) {
      DestroyWindow(window);
    }
    if (class_registered) {
      UnregisterClassW(kWindowClassName, application);
    }
  }

  HINSTANCE application = GetModuleHandleW(nullptr);
  bool class_registered = false;
  HWND window = nullptr;
  Win32Input input;

  std::unique_ptr<VulkanSurface> surface;
  std::unique_ptr<VulkanPresenter> presenter;
  Phase phase = Phase::kReady;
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

  // エンジンの状態を作り、入力メッセージを受け取る WindowProc をウィンドウクラスに登録する。
  auto state = std::make_unique<State>(config.width, config.height);
  WNDCLASSW window_class{};
  window_class.lpfnWndProc = WindowProc;
  window_class.hInstance = state->application;
  window_class.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
  window_class.lpszClassName = kWindowClassName;
  if (RegisterClassW(&window_class) == 0) {
    std::fprintf(stderr, "RegisterClassW failed (%lu).\n", GetLastError());
    return false;
  }
  state->class_registered = true;

  // クライアント領域が指定サイズになるよう外枠の寸法を求め、ウィンドウを作成する。
  constexpr DWORD style = WS_OVERLAPPEDWINDOW;
  RECT bounds{0, 0, config.width, config.height};
  AdjustWindowRect(&bounds, style, FALSE);
  state->window = CreateWindowExW(
    0, kWindowClassName, config.title.c_str(), style, CW_USEDEFAULT, CW_USEDEFAULT,
    bounds.right - bounds.left, bounds.bottom - bounds.top,
    nullptr, nullptr, state->application, &state->input
  );
  if (!state->window) {
    std::fprintf(stderr, "CreateWindowExW failed (%lu).\n", GetLastError());
    return false;
  }
  if (!state->surface->Initialize(state->application, state->window) ||
      !state->presenter->Initialize()) {
    return false;
  }
  state_ = std::move(state);
  return true;
}

std::optional<std::shared_ptr<Texture>> ResourceLoader::LoadTexture(const std::filesystem::path& path) {
  auto image = LoadPng(path);
  if (!image) {
    return std::nullopt;
  }
  return std::shared_ptr<Texture>(new Texture(std::move(*image)));
}

std::optional<std::shared_ptr<Texture>> ResourceLoader::LoadTexture(TextureView texture) {
  const uint64_t pixels = static_cast<uint64_t>(texture.width) * texture.height;
  if (pixels == 0 || pixels > std::numeric_limits<std::size_t>::max() / 4 ||
      texture.pixels.size() != pixels * 4) {
    std::fputs("Invalid RGBA8 sprite texture dimensions or pixel size.\n", stderr);
    return std::nullopt;
  }
  return std::shared_ptr<Texture>(new Texture(
      {texture.width, texture.height, {texture.pixels.begin(), texture.pixels.end()}}));
}

std::optional<std::shared_ptr<Font>> ResourceLoader::LoadFont(const TextStyle& style) {
  if (!MeasureText(L"M", style)) {
    return std::nullopt;
  }
  return std::shared_ptr<Font>(new Font(style));
}

int SunnyEngine::Run(bool smoke_test) {
  if (!state_ || state_->phase != State::Phase::kReady) {
    return 1;
  }

  // 実行中に切り替え、リソースローダーを渡してゲームの開始処理を呼ぶ。
  auto& state = *state_;
  state.phase = State::Phase::kRunning;
  if (!game_->OnStart(resources_)) {
    state.phase = State::Phase::kFinished;
    return 1;
  }

  // ウィンドウループからゲームの固定更新とフレーム描画を呼び出すための処理を用意する。
  const auto update = [this](const Input& input, double seconds) {
    game_->OnUpdate(input, seconds, resources_);
  };
  std::vector<DrawCommand> commands;
  const auto draw = [&] {
    // 描画命令をフレームごとに記録し、OnDraw が戻ってからまとめて描画する。
    commands.clear();
    DrawContext context(commands);
    game_->OnDraw(context);
    return context.valid_ && DrawClient(*state.presenter, state.window, commands);
  };

  // ウィンドウループを実行し、戻ったら実行済みに切り替えてウィンドウを隠す。
  const int result = RunWindow(*state.presenter, state.window, state.input, commands,
                                update, draw, smoke_test);
  state.phase = State::Phase::kFinished;
  ShowWindow(state.window, SW_HIDE);
  return result;
}

}  // namespace sunny
