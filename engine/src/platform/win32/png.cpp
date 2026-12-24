#include <sunny/png.hpp>

#include <windows.h>
#include <wincodec.h>

#include <cstdio>
#include <limits>
#include <memory>

namespace sunny {
namespace {

struct ComApartment {
  HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

  ~ComApartment() {
    if (SUCCEEDED(result)) {
      CoUninitialize();
    }
  }
};

struct ComRelease {
  void operator()(IUnknown* object) const { object->Release(); }
};

bool CheckPng(HRESULT result, const std::filesystem::path& path) {
  if (SUCCEEDED(result)) {
    return true;
  }
  std::fwprintf(stderr, L"Cannot load PNG %ls (HRESULT 0x%08lx).\n",
                path.c_str(), static_cast<unsigned long>(result));
  return false;
}

}  // namespace

std::optional<PngImage> LoadPng(const std::filesystem::path& path) {
  const ComApartment apartment;
  if (apartment.result != RPC_E_CHANGED_MODE && !CheckPng(apartment.result, path)) {
    return std::nullopt;
  }
  void* factory_raw = nullptr;
  if (!CheckPng(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                                 CLSCTX_INPROC_SERVER, IID_IWICImagingFactory,
                                 &factory_raw), path)) {
    return std::nullopt;
  }
  const std::unique_ptr<IWICImagingFactory, ComRelease> factory(
      static_cast<IWICImagingFactory*>(factory_raw));
  IWICBitmapDecoder* decoder_raw = nullptr;
  if (!CheckPng(factory->CreateDecoderFromFilename(path.c_str(), nullptr,
                                                  GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                  &decoder_raw), path)) {
    return std::nullopt;
  }
  const std::unique_ptr<IWICBitmapDecoder, ComRelease> decoder(decoder_raw);
  GUID container{};
  if (!CheckPng(decoder->GetContainerFormat(&container), path)) {
    return std::nullopt;
  }
  if (!IsEqualGUID(container, GUID_ContainerFormatPng)) {
    CheckPng(WINCODEC_ERR_UNKNOWNIMAGEFORMAT, path);
    return std::nullopt;
  }
  IWICBitmapFrameDecode* frame_raw = nullptr;
  if (!CheckPng(decoder->GetFrame(0, &frame_raw), path)) {
    return std::nullopt;
  }
  const std::unique_ptr<IWICBitmapFrameDecode, ComRelease> frame(frame_raw);
  IWICFormatConverter* converter_raw = nullptr;
  if (!CheckPng(factory->CreateFormatConverter(&converter_raw), path)) {
    return std::nullopt;
  }
  const std::unique_ptr<IWICFormatConverter, ComRelease> converter(converter_raw);
  if (!CheckPng(converter->Initialize(frame.get(), GUID_WICPixelFormat32bppRGBA,
                                      WICBitmapDitherTypeNone, nullptr, 0.0,
                                      WICBitmapPaletteTypeCustom), path)) {
    return std::nullopt;
  }
  UINT width = 0;
  UINT height = 0;
  if (!CheckPng(converter->GetSize(&width, &height), path)) {
    return std::nullopt;
  }
  constexpr UINT max_bytes = std::numeric_limits<UINT>::max();
  if (width == 0 || height == 0 || width > max_bytes / 4 / height) {
    CheckPng(WINCODEC_ERR_IMAGESIZEOUTOFRANGE, path);
    return std::nullopt;
  }
  const UINT stride = width * 4;
  const UINT size = stride * height;
  PngImage image{width, height, std::vector<uint8_t>(size)};
  if (!CheckPng(converter->CopyPixels(nullptr, stride, size, image.pixels.data()), path)) {
    return std::nullopt;
  }
  return image;
}

}  // namespace sunny
