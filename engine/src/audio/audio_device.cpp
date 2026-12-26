//! @file audio_device.cpp
//! @copyright 2026 Taisei Hasegawa

#include "audio_device.hpp"

#include <cstdio>

#include "audio/pcm_audio.hpp"
#include "audio/playback_state.hpp"

namespace sunny {
namespace {

bool CheckAudio(HRESULT result, const char* operation) {
  if (FAILED(result)) {
    std::fprintf(stderr, "%s failed (HRESULT 0x%08lx).\n", operation,
                 static_cast<unsigned long>(result));
  }
  return SUCCEEDED(result);
}

}  // namespace

AudioDevice::~AudioDevice() {
  playbacks_.clear();
  if (output_) {
    output_->DestroyVoice();
  }
}

bool AudioDevice::Initialize() {
  if (apartment_.result != RPC_E_CHANGED_MODE && !CheckAudio(apartment_.result, "COM initialization")) {
    return false;
  }
  IXAudio2* engine = nullptr;
  if (!CheckAudio(XAudio2Create(&engine, 0, XAUDIO2_DEFAULT_PROCESSOR), "XAudio2Create")) {
    return false;
  }
  engine_.reset(engine);
  return CheckAudio(engine_->CreateMasteringVoice(&output_), "CreateMasteringVoice");
}

std::optional<SoundPlayback> AudioDevice::Play(const std::shared_ptr<const Sound::Data>& data,
                                              SoundPlayOptions options) {
  CollectFinished();
  auto playback = std::make_shared<SoundPlayback::State>(data);
  XAUDIO2_BUFFER buffer{};
  buffer.Flags = XAUDIO2_END_OF_STREAM;
  buffer.AudioBytes = static_cast<UINT32>(data->samples.size());
  buffer.pAudioData = data->samples.data();
  buffer.LoopCount = options.loop ? XAUDIO2_LOOP_INFINITE : 0;
  if (!CheckAudio(engine_->CreateSourceVoice(&playback->voice, &data->format), "CreateSourceVoice") ||
      !CheckAudio(playback->voice->SetVolume(options.volume), "SetVolume") ||
      !CheckAudio(playback->voice->SubmitSourceBuffer(&buffer), "SubmitSourceBuffer") ||
      !CheckAudio(playback->voice->Start(), "Start")) {
    return std::nullopt;
  }
  playbacks_.push_back(playback);
  return SoundPlayback(playback);
}

void AudioDevice::CollectFinished() {
  std::erase_if(playbacks_, [](const auto& playback) { return !playback->IsPlaying(); });
}

}  // namespace sunny
