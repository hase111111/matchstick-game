//! @file font.cpp
//! @copyright 2026 Taisei Hasegawa

#include "font.hpp"

#include <algorithm>
#include <cstdio>
#include <list>
#include <utility>

#include "graphics/draw_context.hpp"
#include "text.hpp"

namespace sunny {

struct Font::State {
  struct CachedText {
    std::wstring text;
    Vector2 origin;
    std::shared_ptr<const PngImage> image;
  };

  TextStyle style;
  TextureFilter filter;
  std::list<CachedText> cache;
};

Font::Font(const TextStyle& style, TextureFilter filter) : state_(new State{style, filter, {}}) {}
Font::~Font() = default;

void Font::Draw(DrawContext& draw, std::wstring_view text, Vector2 top_left) const {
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
       top_left.y - entry.origin.y + entry.image->height * 0.5f},
      state_->filter});
}

}  // namespace sunny
