//! @file sunny_engine.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <memory>

#include "core/integer_types.hpp"
#include "i_game_base.hpp"
#include "resources/resource_loader.hpp"
#include "window_config.hpp"

namespace sunny {

class SunnyEngine {
 public:
  explicit SunnyEngine(std::unique_ptr<IGameBase> game);
  ~SunnyEngine();
  SunnyEngine(const SunnyEngine&) = delete;
  SunnyEngine& operator=(const SunnyEngine&) = delete;

  //! @brief ウィンドウと Vulkan デバイスを初期化する。
  bool Initialize(const WindowConfig& config);
  //! @brief OnStart を呼び、ゲームを一度実行する。
  int32 Run(bool smoke_test = false);

 private:
  struct State;
  std::unique_ptr<State> state_;
  ResourceLoader resources_;
  std::unique_ptr<IGameBase> game_;
};

}  // namespace sunny
