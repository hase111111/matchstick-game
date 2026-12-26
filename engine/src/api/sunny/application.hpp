//! @file application.hpp
//! @copyright Taisei Hasegawa
#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

#include "input.hpp"
#include "sprite.hpp"
#include "text.hpp"

namespace sunny {

class SunnyEngine;

//! @brief ゲームにテクスチャとフォントの読み込みを提供する。
class ResourceLoader {
 public:
  ResourceLoader(const ResourceLoader&) = delete;
  ResourceLoader& operator=(const ResourceLoader&) = delete;

  //! @brief PNG を読み込む。GPU への転送は初回描画時に行う。
  std::optional<std::shared_ptr<Texture>> LoadTexture(const std::filesystem::path& path);
  //! @brief RGBA8 ピクセルをコピーして描画用画像を作る。
  std::optional<std::shared_ptr<Texture>> LoadTexture(TextureView texture);
  //! @brief 文字列を描画するためのフォントを作る。
  std::optional<std::shared_ptr<Font>> LoadFont(const TextStyle& style);

 private:
  friend class SunnyEngine;
  ResourceLoader() = default;
};

//! @brief エンジンが所有し、実行中に呼び出すゲーム処理。
class IGameBase {
 public:
  virtual ~IGameBase() = default;
  //! @brief ゲームを開始する。
  //! @param resources エンジンが所有し、ゲームインスタンスの破棄が完了するまで有効。
  virtual bool OnStart(ResourceLoader& resources) = 0;
  //! @brief 固定時間刻みでゲームを更新する。
  //! @param resources OnStart に渡されたものと同じローダー。
  virtual void OnUpdate(const Input& input, double step_seconds, ResourceLoader& resources) = 0;
  //! @brief この呼び出し中に Draw で記録する。後の Draw は手前に重なる。
  //! @param draw この OnDraw の呼び出し中だけ有効。呼び出し後に備えて参照を保持しない。
  virtual void OnDraw(DrawContext& draw) = 0;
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

  //! @brief ウィンドウと Vulkan デバイスを初期化する。
  bool Initialize(const WindowConfig& config);
  //! @brief OnStart を呼び、ゲームを一度実行する。
  int Run(bool smoke_test = false);

 private:
  struct State;
  std::unique_ptr<State> state_;
  ResourceLoader resources_;
  std::unique_ptr<IGameBase> game_;
};

}  // namespace sunny
