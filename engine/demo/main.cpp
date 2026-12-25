//! @file main.cpp
//! @copyright Taisei Hasegawa
#include <sunny/application.hpp>
#include <sunny/png.hpp>
#include <sunny/text.hpp>

#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <numbers>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace {

bool HitMatch(sunny::Point point, const sunny::TexturePlacement& sprite, sunny::TextureView texture) {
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

class DemoGame final : public sunny::IGameBase {
 public:
  explicit DemoGame(bool smoke_test) : smoke_test_(smoke_test) {}

  bool OnStart(sunny::ResourceLoader& resources) override {
    auto checker = resources.LoadTexture("assets/checker.png");
    match_pixels_ = sunny::LoadPng("assets/match.png");
    if (!checker || !match_pixels_) {
      return false;
    }
    auto match = resources.LoadTexture(match_pixels_->View());
    auto japanese = resources.LoadFont(kJapanese);
    auto chinese = resources.LoadFont(kChinese);
    auto korean = resources.LoadFont(kKorean);
    if (!match || !japanese || !chinese || !korean) {
      return false;
    }
    checker_ = std::move(*checker);
    match_ = std::move(*match);
    japanese_ = std::move(*japanese);
    chinese_ = std::move(*chinese);
    korean_ = std::move(*korean);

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
    return true;
  }

  void OnUpdate(const sunny::Input& input, double, sunny::ResourceLoader&) override {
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
      matches_[index].scale_x = matches_[index].scale_y = highlighted ? 3.3f : 3.0f;
    }
  }

  void OnDraw(sunny::DrawContext& draw) override {
    sunny::Rectangle{{40, 60}, 340, 290, {0.045f, 0.08f, 0.14f}}.Draw(draw);
    sunny::Rectangle{{55, 400}, 64, 46, {0.16f, 0.62f, 0.81f}}.Draw(draw);
    sunny::Line{{146, 445}, {215, 401}, 5, {0.34f, 0.8f, 0.48f}}.Draw(draw);
    sunny::Triangle{{244, 446}, {280, 397}, {318, 446}, {1.0f, 0.58f, 0.16f}}.Draw(draw);

    const std::array fonts{japanese_.get(), chinese_.get(), korean_.get()};
    for (size_t index = 0; index < fonts.size(); ++index) {
      const float top = 90 + 80 * index;
      fonts[index]->Draw(draw, kSamples[index], {62, top});
      const float y = top + metrics_[index].height + 5;
      sunny::Line{{62, y}, {62 + metrics_[index].width, y}, 2, {0.35f, 0.78f, 1.0f}}.Draw(draw);
    }

    checker_->Draw(draw, {650, 250, 7, 7});
    sunny::Rectangle{{460, 310}, 420, 42, {0.06f, 0.10f, 0.17f, 0.95f}}.Draw(draw);
    const std::wstring_view message = kMessages[selected_];
    japanese_->Draw(draw, message, {473, 313});
    if (smoke_test_) {
      drew_initial_message_ |= message == kMessages[0];
      drew_selected_message_ |= message == kMessages[kSecondMatch];
    }
    for (const auto& placement : matches_) {
      match_->Draw(draw, placement);
    }
  }

  bool SecondMatchSelected() const { return selected_ == kSecondMatch; }
  bool DrewChangedMessage() const { return drew_initial_message_ && drew_selected_message_; }

 private:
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
  inline static const sunny::TextStyle kJapanese{L"Yu Gothic UI", L"ja-JP", 30};
  inline static const sunny::TextStyle kChinese{L"Microsoft YaHei UI", L"zh-CN", 30};
  inline static const sunny::TextStyle kKorean{L"Malgun Gothic", L"ko-KR", 30};
  static constexpr std::array<std::wstring_view, 3> kSamples{
      L"日本語の文字表示", L"简体中文文字显示", L"한국어 텍스트 표시"};
  static constexpr std::array<std::wstring_view, 3> kMessages{
      L"マッチ棒を選択してください", L"1 本目を選択中", L"2 本目を選択中"};

  bool smoke_test_;
  bool drew_initial_message_ = false;
  bool drew_selected_message_ = false;
  size_t selected_ = 0;
  std::optional<sunny::PngImage> match_pixels_;
  std::shared_ptr<sunny::Texture> checker_;
  std::shared_ptr<sunny::Texture> match_;
  std::shared_ptr<sunny::Font> japanese_;
  std::shared_ptr<sunny::Font> chinese_;
  std::shared_ptr<sunny::Font> korean_;
  std::array<sunny::TextMetrics, 3> metrics_{};
  std::array<sunny::TexturePlacement, 2> matches_{{
      {640, 260, 3, 3, -std::numbers::pi_v<float> / 4.0f, 1.0f},
      {795, 270, 3, 3, std::numbers::pi_v<float> / 8.0f, 0.65f},
  }};
};
}  // namespace

int main(int argc, char** argv) {
  const bool smoke_test = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
  auto game = std::make_unique<DemoGame>(smoke_test);
  const auto* demo = game.get();
  sunny::SunnyEngine engine(std::move(game));
  if (!engine.Initialize({L"Sunny Engine", 960, 540})) {
    return 1;
  }

  const int result = engine.Run(smoke_test);
  if (smoke_test && result == 0 && !demo->SecondMatchSelected()) {
    std::fputs("The click did not select the second matchstick after resize.\n", stderr);
    return 1;
  }
  if (smoke_test && result == 0) {
    if (!demo->DrewChangedMessage()) {
      std::fputs("The selection message did not change while drawing.\n", stderr);
      return 1;
    }
    std::puts("The second matchstick was selected and the displayed message changed.");
  }
  return result;
}
