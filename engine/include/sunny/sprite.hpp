//! @file sprite.hpp
//! @copyright Taisei Hasegawa
#pragma once

#include <cstdint>
#include <memory>
#include <span>

#include "geometry.hpp"

namespace sunny {

struct PngImage;
class ResourceLoader;

struct TextureView {
  uint32_t width;
  uint32_t height;
  // 左上を原点とする、隙間なしのストレートアルファ RGBA8 sRGB。
  std::span<const uint8_t> pixels;
};

struct TexturePlacement {
  float x = 0;
  float y = 0;
  float scale_x = 1;
  float scale_y = 1;
  float rotation_radians = 0;
  float opacity = 1;
};

//! @brief 共有所有できる描画用画像。
class Texture {
 public:
  Texture(const Texture&) = delete;
  Texture& operator=(const Texture&) = delete;

  //! @brief 論理座標で画像の中心を指定して描画する。正の回転角は時計回り。
  void Draw(DrawContext& draw, TexturePlacement placement) const;

 private:
  friend class ResourceLoader;
  explicit Texture(PngImage image);
  std::shared_ptr<const PngImage> image_;
};

}  // namespace sunny
