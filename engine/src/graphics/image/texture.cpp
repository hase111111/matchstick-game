//! @file texture.cpp
//! @copyright 2026 Taisei Hasegawa

#include "texture.hpp"

#include <utility>

#include "graphics/draw_context.hpp"

namespace sunny {

Texture::Texture(PngImage image, TextureFilter filter)
    : image_(std::make_shared<PngImage>(std::move(image))), filter_(filter) {}

void Texture::Draw(DrawContext& draw, TexturePlacement placement) const {
  draw.commands_.emplace_back(TextureDraw{image_, placement, filter_});
}

}  // namespace sunny
