//! @file resource_loader.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <filesystem>
#include <memory>
#include <optional>

#include "audio/sound.hpp"
#include "graphics/image/texture.hpp"
#include "graphics/image/texture_filter.hpp"
#include "graphics/image/texture_view.hpp"
#include "graphics/text/font.hpp"
#include "graphics/text/text_style.hpp"

namespace sunny {

//! @brief ゲームにリソースの読み込みを提供する。
class ResourceLoader {
 public:
  ResourceLoader(const ResourceLoader&) = delete;
  ResourceLoader& operator=(const ResourceLoader&) = delete;

  //! @brief PNG を読み込む。GPU への転送は初回描画時に行う。
  std::optional<std::shared_ptr<Texture>> LoadTexture(
      const std::filesystem::path& path, TextureFilter filter = TextureFilter::kNearest);
  //! @brief RGBA8 ピクセルをコピーして描画用画像を作る。
  std::optional<std::shared_ptr<Texture>> LoadTexture(
      TextureView texture, TextureFilter filter = TextureFilter::kNearest);
  //! @brief 文字列を描画するためのフォントを作る。
  std::optional<std::shared_ptr<Font>> LoadFont(
      const TextStyle& style, TextureFilter filter = TextureFilter::kNearest);
  //! @brief MP3 の全サンプルを PCM にデコードする。ゲームスレッドから呼ぶ。
  std::optional<std::shared_ptr<Sound>> LoadSound(const std::filesystem::path& path);

 private:
  friend class SunnyEngine;
  ResourceLoader() = default;
};

}  // namespace sunny
