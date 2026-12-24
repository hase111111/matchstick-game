#pragma once

#include <cstdint>
#include <cstddef>
#include <span>

#include "geometry.hpp"

namespace sunny {

struct TextureView {
  uint32_t width;
  uint32_t height;
  // RGBA8 sRGB, straight alpha, tightly packed from the top-left.
  std::span<const uint8_t> pixels;
};

struct Sprite {
  // Center in logical pixels from the top-left.
  float x;
  float y;
  float scale_x = 1.0f;
  float scale_y = 1.0f;
  // Positive angles rotate clockwise.
  float rotation_radians = 0.0f;
  float opacity = 1.0f;
  std::size_t texture_index = 0;
};

struct SpriteScene {
  std::span<const TextureView> textures;
  // Later sprites are drawn over earlier sprites.
  std::span<const Sprite> sprites;
  // Geometry is drawn in order, behind the sprites.
  std::span<const Triangle> triangles{};
};

}  // namespace sunny
