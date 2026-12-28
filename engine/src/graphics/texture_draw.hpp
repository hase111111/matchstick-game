//! @file texture_draw.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <memory>

#include "graphics/image/png_image.hpp"
#include "graphics/image/texture_filter.hpp"
#include "graphics/image/texture_placement.hpp"

namespace sunny {

struct TextureDraw {
  std::shared_ptr<const PngImage> image;
  TexturePlacement placement;
  TextureFilter filter;
};

}  // namespace sunny
