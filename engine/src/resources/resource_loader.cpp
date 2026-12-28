//! @file resource_loader.cpp
//! @copyright 2026 Taisei Hasegawa

#include "resource_loader.hpp"

#include <cstddef>
#include <limits>
#include <utility>

#include "audio/pcm_audio.hpp"
#include "core/integer_types.hpp"
#include "graphics/image/png_image.hpp"
#include "graphics/text/text.hpp"

namespace sunny {

std::optional<std::shared_ptr<Sound>> ResourceLoader::LoadSound(const std::filesystem::path& path) {
  auto decoded = Sound::Data::DecodeMp3(path);
  if (!decoded) {
    return std::nullopt;
  }
  return std::shared_ptr<Sound>(new Sound(std::move(decoded)));
}

std::optional<std::shared_ptr<Texture>> ResourceLoader::LoadTexture(
    const std::filesystem::path& path, TextureFilter filter) {
  auto image = LoadPng(path);
  if (!image) {
    return std::nullopt;
  }
  return std::shared_ptr<Texture>(new Texture(std::move(*image), filter));
}

std::optional<std::shared_ptr<Texture>> ResourceLoader::LoadTexture(
    TextureView texture, TextureFilter filter) {
  const uint64 pixels = static_cast<uint64>(texture.width) * texture.height;
  if (pixels == 0 || pixels > std::numeric_limits<std::size_t>::max() / 4 ||
      texture.pixels.size() != pixels * 4) {
    std::fputs("Invalid RGBA8 sprite texture dimensions or pixel size.\n", stderr);
    return std::nullopt;
  }
  return std::shared_ptr<Texture>(new Texture(
      {texture.width, texture.height, {texture.pixels.begin(), texture.pixels.end()}}, filter));
}

std::optional<std::shared_ptr<Font>> ResourceLoader::LoadFont(
    const TextStyle& style, TextureFilter filter) {
  if (!MeasureText(L"M", style)) {
    return std::nullopt;
  }
  return std::shared_ptr<Font>(new Font(style, filter));
}

}  // namespace sunny
