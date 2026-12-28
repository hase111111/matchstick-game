//! @file demo_game.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include <sunny_engine.hpp>

class DemoGame final : public sunny::IGameBase {
 public:
  static constexpr sunny::int32 kWidth = 1600;
  static constexpr sunny::int32 kHeight = 900;

  explicit DemoGame(bool smoke_test) : smoke_test_(smoke_test) {}

  bool OnStart(sunny::ResourceLoader& resources, sunny::AudioContext& audio) override {
    auto checker = resources.LoadTexture("assets/checker.png", sunny::TextureFilter::kNearest);
    match_pixels_ = sunny::LoadPng("assets/match.png");
    if (!checker || !match_pixels_) {
      return false;
    }
    auto match = resources.LoadTexture(match_pixels_->View(), sunny::TextureFilter::kLinear);
    auto japanese = resources.LoadFont(kJapanese, sunny::TextureFilter::kLinear);
    auto chinese = resources.LoadFont(kChinese, sunny::TextureFilter::kLinear);
    auto korean = resources.LoadFont(kKorean, sunny::TextureFilter::kLinear);
    auto loop_sound = resources.LoadSound("assets/op.mp3");
    auto effect_sound = resources.LoadSound("assets/selecting2.mp3");
    if (!match || !japanese || !chinese || !korean || !loop_sound || !effect_sound) {
      return false;
    }
    checker_ = std::move(*checker);
    match_ = std::move(*match);
    japanese_ = std::move(*japanese);
    chinese_ = std::move(*chinese);
    korean_ = std::move(*korean);
    loop_sound_ = std::move(*loop_sound);
    effect_sound_ = std::move(*effect_sound);

    const std::array styles{kJapanese, kChinese, kKorean};
    for (size_t index = 0; index < styles.size(); ++index) {
      const auto measured = sunny::MeasureText(kSamples[index], styles[index]);
      if (!measured || measured->width <= 0) {
        return false;
      }
      metrics_[index] = *measured;
      if (smoke_test_ && !VerifyText(kSamples[index], styles[index], *measured)) {
        return false;
      }
    }
    return !smoke_test_ || VerifyAudio(audio);
  }

  void OnUpdate(const sunny::Input& input, double, sunny::ResourceLoader&,
                sunny::AudioContext& audio) override {
    if (smoke_test_ && input.keyboard(sunny::Key::kA).pressed) {
      const auto playback = effect_sound_->Play(audio, {.volume = 0.0f});
      played_sound_on_update_ = playback && playback->IsPlaying();
    }
    if (input.keyboard(sunny::Key::kSpace).pressed) {
      if (loop_.IsPlaying()) {
        loop_.Stop();
      } else if (auto playback = loop_sound_->Play(audio, {.loop = true, .volume = volume_percent_ / 100.0f})) {
        loop_ = *playback;
      }
    }
    const int adjustment = 10 * (input.keyboard(sunny::Key::kUp).pressed -
                                 input.keyboard(sunny::Key::kDown).pressed);
    if (adjustment != 0) {
      volume_percent_ = std::clamp(volume_percent_ + adjustment, 0, 100);
      loop_.SetVolume(volume_percent_ / 100.0f);
    }
    if (input.keyboard(sunny::Key::kEnter).pressed) {
      effect_sound_->Play(audio, {.volume = volume_percent_ / 100.0f});
    }
    if (input.keyboard(sunny::Key::kLeft).pressed) {
      selected_ = kFirstMatch;
    }
    if (input.keyboard(sunny::Key::kRight).pressed) {
      selected_ = kSecondMatch;
    }
    if (input.keyboard(sunny::Key::kEscape).pressed) {
      selected_ = 0;
    }
    const auto& click = input.mouse(sunny::MouseButton::kLeft);
    if (click.pressed && click.press_position) {
      selected_ = 0;
      for (size_t index = matches_.size(); index-- > 0;) {
        if (HitMatch(*click.press_position, matches_[index], match_pixels_->View())) {
          selected_ = index + 1;
          break;
        }
      }
    }
    for (size_t index = 0; index < matches_.size(); ++index) {
      const bool highlighted = index + 1 == selected_;
      matches_[index].opacity = highlighted ? 1.0f : 0.65f;
      matches_[index].scale_x = matches_[index].scale_y = Scale(highlighted ? 6.6f : 6.0f);
    }
  }

  void OnDraw(sunny::DrawContext& draw) override {
    sunny::Rectangle{Point(80, 120), Scale(680), Scale(580)}.Draw(draw, {0.045f, 0.08f, 0.14f});
    sunny::Rectangle{Point(110, 800), Scale(128), Scale(92)}.Draw(draw, {0.16f, 0.62f, 0.81f});
    sunny::Line{Point(292, 890), Point(430, 802)}.Draw(draw, Scale(10), {0.34f, 0.8f, 0.48f});
    sunny::Triangle{Point(488, 892), Point(560, 794), Point(636, 892)}
        .Draw(draw, {1.0f, 0.58f, 0.16f});

    const float frame_thickness = Scale(8);
    sunny::Circle::Create(Point(174, 1000), Scale(48))
        .DrawFrame(draw, frame_thickness, {0.34f, 0.8f, 0.48f});
    sunny::Rectangle::Create(Point(298, 954), Scale(128), Scale(92))
        .DrawFrame(draw, frame_thickness, {0.16f, 0.62f, 0.81f});
    sunny::Triangle::Create(Point(488, 1046), Point(560, 948), Point(636, 1046))
        .DrawFrame(draw, frame_thickness, {1.0f, 0.58f, 0.16f});
    sunny::Arc::Create(Point(720, 1000), Scale(48), -std::numbers::pi_v<float> / 2.0f,
                       1.5f * std::numbers::pi_v<float>)
        .Draw(draw, frame_thickness, {0.77f, 0.60f, 1.0f});

    const std::array fonts{japanese_.get(), chinese_.get(), korean_.get()};
    for (size_t index = 0; index < fonts.size(); ++index) {
      const auto origin = Point(124, 180 + 160 * index);
      fonts[index]->Draw(draw, kSamples[index], origin);
      const float y = origin.y + metrics_[index].height + Scale(10);
      sunny::Line{{origin.x, y}, {origin.x + metrics_[index].width, y}}
          .Draw(draw, Scale(4), {0.35f, 0.78f, 1.0f});
    }

    checker_->Draw(draw, {Scale(1300), Scale(500), Scale(14), Scale(14)});
    sunny::Rectangle{Point(920, 620), Scale(840), Scale(84)}.Draw(draw, {0.06f, 0.10f, 0.17f, 0.95f});
    const std::wstring_view message = kMessages[selected_];
    japanese_->Draw(draw, message, Point(946, 626));
    if (smoke_test_) {
      drew_initial_message_ |= message == kMessages[0];
      drew_selected_message_ |= message == kMessages[kSecondMatch];
    }
    japanese_->Draw(draw, L"Space: BGM   Enter: 効果音   ↑↓: 音量", Point(860, 760));
    const auto audio_status = std::wstring(loop_.IsPlaying() ? L"BGM 再生中   " : L"BGM 停止中   ") +
                              std::to_wstring(volume_percent_) + L"%";
    japanese_->Draw(draw, audio_status, Point(860, 840));
    for (const auto& placement : matches_) {
      match_->Draw(draw, placement);
    }
  }

  bool SecondMatchSelected() const { return selected_ == kSecondMatch; }
  bool DrewChangedMessage() const { return drew_initial_message_ && drew_selected_message_; }
  bool PlayedSoundOnUpdate() const { return played_sound_on_update_; }

 private:
  // 1920×1080 で定義したレイアウトをデモの論理解像度に合わせる。
  static constexpr float Scale(float value) { return value * (kWidth / 1920.0f); }
  static constexpr sunny::Vector2 Point(float x, float y) { return {Scale(x), Scale(y)}; }

  bool VerifyAudio(sunny::AudioContext& audio) const {
    auto loop = loop_sound_->Play(audio, {.loop = true, .volume = 0.0f});
    auto once = loop_sound_->Play(audio, {.volume = 0.0f});
    auto first = effect_sound_->Play(audio, {.volume = 0.0f});
    auto second = effect_sound_->Play(audio, {.volume = 0.0f});
    if (!loop || !once || !first || !second || !loop->IsPlaying() ||
        !once->IsPlaying() || !first->IsPlaying() || !second->IsPlaying() ||
        !loop->SetVolume(0.25f) || !loop->SetVolume(0.0f) || loop->SetVolume(1.1f)) {
      std::fputs("The audio smoke test could not verify playback, overlap, or volume.\n", stderr);
      return false;
    }
    first->Stop();
    if (first->IsPlaying() || !second->IsPlaying()) {
      std::fputs("Stopping one playback affected another playback of the same sound.\n", stderr);
      return false;
    }

    using namespace std::chrono_literals;
    const auto deadline = std::chrono::steady_clock::now() + 5s;
    while ((once->IsPlaying() || second->IsPlaying()) && std::chrono::steady_clock::now() < deadline) {
      std::this_thread::sleep_for(10ms);
    }
    if (once->IsPlaying() || second->IsPlaying() || !loop->IsPlaying()) {
      std::fputs("The audio smoke test could not distinguish one-shot playback from looping.\n", stderr);
      return false;
    }
    loop->Stop();
    if (loop->IsPlaying() || loop->SetVolume(0.5f)) {
      std::fputs("The loop is still active after Stop.\n", stderr);
      return false;
    }
    std::puts("MP3 decoding, playback, looping, stopping, overlap, and volume checks passed.");
    return true;
  }

  static bool HitMatch(sunny::Vector2 point, const sunny::TexturePlacement& sprite, sunny::TextureView texture) {
    const float dx = point.x - sprite.x;
    const float dy = point.y - sprite.y;
    const float cosine = std::cos(sprite.rotation_radians);
    const float sine = std::sin(sprite.rotation_radians);
    const float x = (cosine * dx + sine * dy) / sprite.scale_x + texture.width * 0.5f;
    const float y = (-sine * dx + cosine * dy) / sprite.scale_y + texture.height * 0.5f;
    if (x < 0 || y < 0 || x >= texture.width || y >= texture.height) {
      return false;
    }
    const auto pixel = static_cast<size_t>(y) * texture.width + static_cast<size_t>(x);
    return texture.pixels[pixel * 4 + 3] != 0;
  }

  static bool VerifyText(std::wstring_view text, const sunny::TextStyle& style,
                         const sunny::TextMetrics& measured) {
    const auto image = sunny::RasterizeText(text, style);
    if (image && image->metrics.width == measured.width) {
      for (size_t index = 3; index < image->pixels.size(); index += 4) {
        if (image->pixels[index] != 0) {
          return true;
        }
      }
    }
    std::fputs("The multilingual text sample has no visible glyphs or mismatched width.\n", stderr);
    return false;
  }

  static constexpr size_t kFirstMatch = 1;
  static constexpr size_t kSecondMatch = 2;
  // TextStyle は文字列を所有するため、静的な定数として保持する。
  inline static const sunny::TextStyle kJapanese{L"Yu Gothic UI", L"ja-JP", Scale(60)};
  inline static const sunny::TextStyle kChinese{L"Microsoft YaHei UI", L"zh-CN", Scale(60)};
  inline static const sunny::TextStyle kKorean{L"Malgun Gothic", L"ko-KR", Scale(60)};
  static constexpr std::array<std::wstring_view, 3> kSamples{
      L"日本語の文字表示", L"简体中文文字显示", L"한국어 텍스트 표시"};
  static constexpr std::array<std::wstring_view, 3> kMessages{
      L"マッチ棒を選択してください", L"1 本目を選択中", L"2 本目を選択中"};

  bool smoke_test_;
  bool drew_initial_message_ = false;
  bool drew_selected_message_ = false;
  bool played_sound_on_update_ = false;
  int volume_percent_ = 50;
  std::shared_ptr<sunny::Sound> loop_sound_;
  std::shared_ptr<sunny::Sound> effect_sound_;
  sunny::SoundPlayback loop_;
  size_t selected_ = 0;
  std::optional<sunny::PngImage> match_pixels_;
  std::shared_ptr<sunny::Texture> checker_;
  std::shared_ptr<sunny::Texture> match_;
  std::shared_ptr<sunny::Font> japanese_;
  std::shared_ptr<sunny::Font> chinese_;
  std::shared_ptr<sunny::Font> korean_;
  std::array<sunny::TextMetrics, 3> metrics_{};
  std::array<sunny::TexturePlacement, 2> matches_{{
      {Scale(1280), Scale(520), Scale(6), Scale(6), -std::numbers::pi_v<float> / 4.0f, 1.0f},
      {Scale(1590), Scale(540), Scale(6), Scale(6), std::numbers::pi_v<float> / 8.0f, 0.65f},
  }};
};
