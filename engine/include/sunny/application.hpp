/** @file application.hpp
 *  @copyright Taisei Hasegawa
 */
#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

#include "input.hpp"
#include "sprite.hpp"

namespace sunny {

class SunnyEngine;

/** @brief エンジンが所有し、実行中に呼び出すゲーム処理。 */
class IGameBase {
 public:
  virtual ~IGameBase() = default;
  virtual bool OnStart(SunnyEngine& engine) = 0;
  virtual void OnUpdate(const Input& input, double step_seconds) = 0;
  virtual void OnDraw(SunnyEngine& engine) = 0;
};

struct WindowConfig {
  std::wstring title;
  int width = 0;
  int height = 0;
};

class SunnyEngine {
 public:
  explicit SunnyEngine(std::unique_ptr<IGameBase> game);
  ~SunnyEngine();
  SunnyEngine(const SunnyEngine&) = delete;
  SunnyEngine& operator=(const SunnyEngine&) = delete;

  /** @brief ウィンドウと Vulkan デバイスを初期化する。 */
  bool Initialize(const WindowConfig& config);
  /** @brief OnStart を呼び、ゲームを一度実行する。 */
  int Run(bool smoke_test = false);

  /** @brief OnStart 内で PNG を読み込み、描画用のインデックスを返す。 */
  std::optional<std::size_t> LoadTexture(const std::filesystem::path& path);
  /** @brief OnStart 内で RGBA8 ピクセルをコピーして登録する。 */
  std::optional<std::size_t> LoadTexture(TextureView texture);
  /** @brief OnDraw 内でこのフレームの図形とスプライトを追加する。 */
  void Submit(std::span<const Sprite> sprites, std::span<const Triangle> triangles = {});

 private:
  struct State;
  std::unique_ptr<State> state_;
  std::unique_ptr<IGameBase> game_;
};

}  // namespace sunny
