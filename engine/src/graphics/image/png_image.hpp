//! @file png_image.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <filesystem>
#include <optional>
#include <vector>

#include "core/integer_types.hpp"
#include "texture_view.hpp"

namespace sunny {

struct PngImage {
  uint32 width;
  uint32 height;
  std::vector<uint8> pixels;

  TextureView View() const { return {width, height, pixels}; }
};

std::optional<PngImage> LoadPng(const std::filesystem::path& path);

}  // namespace sunny
