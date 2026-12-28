//! @file texture.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <memory>

#include "texture_filter.hpp"
#include "texture_placement.hpp"

namespace sunny {

class DrawContext;
struct PngImage;

//! @brief 共有所有できる描画用画像。
class Texture {
 public:
  Texture(const Texture&) = delete;
  Texture& operator=(const Texture&) = delete;

  //! @brief 論理座標で画像の中心を指定して描画する。正の回転角は時計回り。
  void Draw(DrawContext& draw, TexturePlacement placement) const;

 private:
  friend class ResourceLoader;
  Texture(PngImage image, TextureFilter filter);
  std::shared_ptr<const PngImage> image_;
  TextureFilter filter_;
};

}  // namespace sunny
