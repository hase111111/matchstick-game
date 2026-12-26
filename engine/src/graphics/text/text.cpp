//! @file text.cpp
//! @copyright 2026 Taisei Hasegawa

#include "text.hpp"

#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <memory>

#include "core/integer_types.hpp"
#include "platform/win32/com_apartment.hpp"
#include "platform/win32/com_release.hpp"

namespace sunny {
namespace {

template <typename T>
using ComPtr = std::unique_ptr<T, ComRelease>;

bool Check(HRESULT result, const char* operation) {
  if (SUCCEEDED(result)) {
    return true;
  }
  std::fprintf(stderr, "%s failed (HRESULT 0x%08lx).\n", operation,
               static_cast<unsigned long>(result));
  return false;
}

ComPtr<IDWriteTextLayout> CreateLayout(std::wstring_view text, const TextStyle& style,
                                      TextMetrics& metrics) {
  if (text.size() > std::numeric_limits<UINT32>::max() ||
      !std::isfinite(style.size) || style.size <= 0) {
    std::fputs("Invalid text length or font size.\n", stderr);
    return {};
  }
  IUnknown* unknown = nullptr;
  if (!Check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), &unknown),
             "Creating DirectWrite factory")) {
    return {};
  }
  const ComPtr<IDWriteFactory> factory(static_cast<IDWriteFactory*>(unknown));
  IDWriteTextFormat* format_raw = nullptr;
  if (!Check(factory->CreateTextFormat(style.font_family.c_str(), nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                                       DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                       style.size, style.locale.c_str(), &format_raw),
             "Creating text format")) {
    return {};
  }
  const ComPtr<IDWriteTextFormat> format(format_raw);
  if (!Check(format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP), "Setting text wrapping")) {
    return {};
  }
  IDWriteTextLayout* layout_raw = nullptr;
  if (!Check(factory->CreateTextLayout(text.empty() ? L"" : text.data(), static_cast<UINT32>(text.size()),
                                       format.get(), 0, 0, &layout_raw),
             "Creating text layout")) {
    return {};
  }
  ComPtr<IDWriteTextLayout> layout(layout_raw);
  DWRITE_TEXT_METRICS values{};
  if (!Check(layout->GetMetrics(&values), "Measuring text")) {
    return {};
  }
  metrics = {values.width, values.widthIncludingTrailingWhitespace, values.height};
  return layout;
}

}  // namespace

std::optional<TextMetrics> MeasureText(std::wstring_view text, const TextStyle& style) {
  TextMetrics metrics{};
  if (!CreateLayout(text, style, metrics)) {
    return std::nullopt;
  }
  return metrics;
}

std::optional<TextImage> RasterizeText(std::wstring_view text, const TextStyle& style) {
  const ComApartment apartment;
  if (apartment.result != RPC_E_CHANGED_MODE && !Check(apartment.result, "Initializing COM for text")) {
    return std::nullopt;
  }
  TextMetrics metrics{};
  const auto layout = CreateLayout(text, style, metrics);
  if (!layout) {
    return std::nullopt;
  }
  DWRITE_OVERHANG_METRICS overhang{};
  if (!Check(layout->SetMaxWidth(metrics.width_with_trailing_spaces), "Setting text layout width") ||
      !Check(layout->SetMaxHeight(metrics.height), "Setting text layout height") ||
      !Check(layout->GetOverhangMetrics(&overhang), "Measuring glyph overhang")) {
    return std::nullopt;
  }

  // Include overhanging glyphs and one pixel for antialiased edges.
  const float left = 1 + std::ceil(std::max(0.0f, overhang.left));
  const float top = 1 + std::ceil(std::max(0.0f, overhang.top));
  const float width_float = std::ceil(left + metrics.width_with_trailing_spaces +
                                     std::max(0.0f, overhang.right)) + 1;
  const float height_float = std::ceil(top + metrics.height + std::max(0.0f, overhang.bottom)) + 1;
  constexpr float kMaxTextureExtent = 16384;
  if (!(width_float <= kMaxTextureExtent && height_float <= kMaxTextureExtent)) {
    std::fputs("Rasterized text exceeds the texture size limit.\n", stderr);
    return std::nullopt;
  }
  const auto width = static_cast<UINT>(width_float);
  const auto height = static_cast<UINT>(height_float);

  void* imaging_raw = nullptr;
  if (!Check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                              IID_IWICImagingFactory, &imaging_raw), "Creating WIC factory for text")) {
    return std::nullopt;
  }
  const ComPtr<IWICImagingFactory> imaging(static_cast<IWICImagingFactory*>(imaging_raw));
  IWICBitmap* bitmap_raw = nullptr;
  if (!Check(imaging->CreateBitmap(width, height, GUID_WICPixelFormat32bppPBGRA,
                                   WICBitmapCacheOnLoad, &bitmap_raw), "Creating text bitmap")) {
    return std::nullopt;
  }
  const ComPtr<IWICBitmap> bitmap(bitmap_raw);
  void* drawing_raw = nullptr;
  if (!Check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, IID_ID2D1Factory,
                               nullptr, &drawing_raw), "Creating Direct2D factory")) {
    return std::nullopt;
  }
  const ComPtr<ID2D1Factory> drawing(static_cast<ID2D1Factory*>(drawing_raw));
  const auto settings = D2D1::RenderTargetProperties(
      D2D1_RENDER_TARGET_TYPE_SOFTWARE,
      D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
      96, 96);
  ID2D1RenderTarget* target_raw = nullptr;
  if (!Check(drawing->CreateWicBitmapRenderTarget(bitmap.get(), &settings, &target_raw),
             "Creating text render target")) {
    return std::nullopt;
  }
  const ComPtr<ID2D1RenderTarget> target(target_raw);
  ID2D1SolidColorBrush* brush_raw = nullptr;
  if (!Check(target->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), &brush_raw),
             "Creating text brush")) {
    return std::nullopt;
  }
  const ComPtr<ID2D1SolidColorBrush> brush(brush_raw);
  target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
  target->BeginDraw();
  target->Clear(D2D1::ColorF(0, 0.0f));
  target->DrawTextLayout(D2D1::Point2F(left, top), layout.get(), brush.get());
  if (!Check(target->EndDraw(), "Rasterizing text")) {
    return std::nullopt;
  }

  const UINT byte_count = width * height * 4;
  TextImage image{metrics, {left, top}, width, height, std::vector<uint8>(byte_count)};
  if (!Check(bitmap->CopyPixels(nullptr, width * 4, byte_count, image.pixels.data()),
             "Reading text pixels")) {
    return std::nullopt;
  }
  // White glyphs use the coverage in A. Store straight RGBA for Vulkan blending.
  for (std::size_t index = 0; index < image.pixels.size(); index += 4) {
    image.pixels[index] = image.pixels[index + 1] = image.pixels[index + 2] = 255;
  }
  return image;
}

}  // namespace sunny
