//! @file pcm_audio.cpp
//! @copyright 2026 Taisei Hasegawa

#include "pcm_audio.hpp"

#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <xaudio2.h>

#include <algorithm>
#include <cstdio>
#include <cwchar>
#include <cwctype>
#include <memory>

#include "platform/win32/com_apartment.hpp"
#include "platform/win32/com_release.hpp"

namespace sunny {
namespace {

struct MediaFoundationSession {
  HRESULT result = MFStartup(MF_VERSION);
  ~MediaFoundationSession() {
    if (SUCCEEDED(result)) {
      MFShutdown();
    }
  }
};

}  // namespace

std::unique_ptr<Sound::Data> Sound::Data::DecodeMp3(const std::filesystem::path& path) {
  const auto check = [&path](HRESULT result) {
    if (FAILED(result)) {
      std::fwprintf(stderr, L"Cannot load MP3 %ls (HRESULT 0x%08lx).\n",
                    path.c_str(), static_cast<unsigned long>(result));
    }
    return SUCCEEDED(result);
  };
  auto extension = path.extension().wstring();
  for (auto& character : extension) {
    character = static_cast<wchar_t>(std::towlower(character));
  }
  if (extension != L".mp3") {
    check(E_INVALIDARG);
    return nullptr;
  }

  const ComApartment apartment;
  if (apartment.result != RPC_E_CHANGED_MODE && !check(apartment.result)) {
    return nullptr;
  }
  const MediaFoundationSession session;
  if (!check(session.result)) {
    return nullptr;
  }

  IMFSourceReader* reader_raw = nullptr;
  if (!check(MFCreateSourceReaderFromURL(path.c_str(), nullptr, &reader_raw))) {
    return nullptr;
  }
  const std::unique_ptr<IMFSourceReader, ComRelease> reader(reader_raw);
  constexpr DWORD kAudio = MF_SOURCE_READER_FIRST_AUDIO_STREAM;
  IMFMediaType* type_raw = nullptr;
  if (!check(reader->GetNativeMediaType(kAudio, 0, &type_raw))) {
    return nullptr;
  }
  std::unique_ptr<IMFMediaType, ComRelease> type(type_raw);
  GUID subtype{};
  if (!check(type->GetGUID(MF_MT_SUBTYPE, &subtype))) {
    return nullptr;
  }
  if (!IsEqualGUID(subtype, MFAudioFormat_MP3)) {
    check(MF_E_INVALIDMEDIATYPE);
    return nullptr;
  }

  type_raw = nullptr;
  if (!check(MFCreateMediaType(&type_raw))) {
    return nullptr;
  }
  type.reset(type_raw);
  if (!check(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio)) ||
      !check(type->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM)) ||
      !check(reader->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS, FALSE)) ||
      !check(reader->SetStreamSelection(kAudio, TRUE)) ||
      !check(reader->SetCurrentMediaType(kAudio, nullptr, type.get())) ||
      !check(reader->GetCurrentMediaType(kAudio, &type_raw))) {
    return nullptr;
  }
  type.reset(type_raw);
  WAVEFORMATEX* format_raw = nullptr;
  UINT32 format_size = 0;
  if (!check(MFCreateWaveFormatExFromMFMediaType(type.get(), &format_raw, &format_size))) {
    return nullptr;
  }
  const std::unique_ptr<WAVEFORMATEX, decltype(&CoTaskMemFree)> format(format_raw, CoTaskMemFree);
  if (format_size < sizeof(WAVEFORMATEX) || format->wFormatTag != WAVE_FORMAT_PCM ||
      format->cbSize != 0 || format->nBlockAlign == 0) {
    check(MF_E_INVALIDMEDIATYPE);
    return nullptr;
  }

  auto audio = std::make_unique<Data>();
  audio->format = *format;
  DWORD flags = 0;
  do {
    IMFSample* sample_raw = nullptr;
    if (!check(reader->ReadSample(kAudio, 0, nullptr, &flags, nullptr, &sample_raw))) {
      return nullptr;
    }
    const std::unique_ptr<IMFSample, ComRelease> sample(sample_raw);
    if (flags & (MF_SOURCE_READERF_ERROR | MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED)) {
      check(MF_E_INVALIDMEDIATYPE);
      return nullptr;
    }
    if (!sample) {
      continue;
    }
    IMFMediaBuffer* buffer_raw = nullptr;
    if (!check(sample->ConvertToContiguousBuffer(&buffer_raw))) {
      return nullptr;
    }
    const std::unique_ptr<IMFMediaBuffer, ComRelease> buffer(buffer_raw);
    DWORD size = 0;
    if (!check(buffer->GetCurrentLength(&size))) {
      return nullptr;
    }
    if (size > XAUDIO2_MAX_BUFFER_BYTES - audio->samples.size() ||
        size % audio->format.nBlockAlign != 0) {
      check(MF_E_INVALIDMEDIATYPE);
      return nullptr;
    }
    if (size == 0) {
      continue;
    }
    const auto offset = audio->samples.size();
    audio->samples.resize(offset + size);
    BYTE* bytes = nullptr;
    if (!check(buffer->Lock(&bytes, nullptr, nullptr))) {
      return nullptr;
    }
    std::copy_n(bytes, size, audio->samples.begin() + offset);
    if (!check(buffer->Unlock())) {
      return nullptr;
    }
  } while (!(flags & MF_SOURCE_READERF_ENDOFSTREAM));

  if (audio->samples.empty()) {
    check(MF_E_INVALIDMEDIATYPE);
    return nullptr;
  }
  return audio;
}

}  // namespace sunny
