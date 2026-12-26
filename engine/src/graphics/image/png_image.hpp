//! @file png_image.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

#include "texture_view.hpp"

namespace sunny {

struct PngImage {
  uint32_t width;
  uint32_t height;
  std::vector<uint8_t> pixels;

  TextureView View() const { return {width, height, pixels}; }
};

std::optional<PngImage> LoadPng(const std::filesystem::path& path);

}  // namespace sunny
