//! @file draw_context.cpp
//! @copyright Taisei Hasegawa
#include "graphics/draw_context.hpp"

#include <sunny/text.hpp>

#include <algorithm>
#include <cstdio>
#include <list>
#include <utility>

namespace sunny {

Texture::Texture(PngImage image) : image_(std::make_shared<PngImage>(std::move(image))) {}

void Texture::Draw(DrawContext& draw, TexturePlacement placement) const {
  draw.commands_.emplace_back(TextureDraw{image_, placement});
}

struct Font::State {
  struct CachedText {
    std::wstring text;
    Point origin;
    std::shared_ptr<const PngImage> image;
  };

  TextStyle style;
  std::list<CachedText> cache;
};

Font::Font(const TextStyle& style) : state_(new State{style, {}}) {}
Font::~Font() = default;

void Font::Draw(DrawContext& draw, std::wstring_view text, Point top_left) const {
  if (text.empty()) {
    return;
  }
  auto& cache = state_->cache;
  const auto found = std::find_if(cache.begin(), cache.end(), [text](const auto& entry) {
    return entry.text == text;
  });
  if (found != cache.end()) {
    cache.splice(cache.begin(), cache, found);
  } else {
    auto raster = RasterizeText(text, state_->style);
    if (!raster) {
      std::fputs("Could not rasterize font text.\n", stderr);
      draw.valid_ = false;
      return;
    }
    auto image = std::make_shared<PngImage>(
        PngImage{raster->width, raster->height, std::move(raster->pixels)});
    cache.push_front({std::wstring(text), raster->origin, std::move(image)});
    constexpr std::size_t kCachedStrings = 8;
    if (cache.size() > kCachedStrings) {
      cache.pop_back();
    }
  }

  const auto& entry = cache.front();
  draw.commands_.emplace_back(TextureDraw{
      entry.image,
      {top_left.x - entry.origin.x + entry.image->width * 0.5f,
       top_left.y - entry.origin.y + entry.image->height * 0.5f}});
}

}  // namespace sunny
