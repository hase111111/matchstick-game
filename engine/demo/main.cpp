/** @file main.cpp
 *  @copyright Taisei Hasegawa
 */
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

bool HitMatch(sunny::Point point, const sunny::Sprite& sprite, sunny::TextureView texture) {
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

  bool OnStart(sunny::SunnyEngine& engine) override {
    const auto checker = engine.LoadTexture("assets/checker.png");
    match_ = sunny::LoadPng("assets/match.png");
    if (!checker || !match_) {
      return false;
    }
    const auto japanese = sunny::RasterizeText(L"日本語の文字表示", {L"Yu Gothic UI", L"ja-JP", 30});
    const auto chinese = sunny::RasterizeText(L"简体中文文字显示", {L"Microsoft YaHei UI", L"zh-CN", 30});
    const auto korean = sunny::RasterizeText(L"한국어 텍스트 표시", {L"Malgun Gothic", L"ko-KR", 30});
    if (!japanese || !chinese || !korean) {
      return false;
    }
    const std::array texts{&*japanese, &*chinese, &*korean};
    const auto match = engine.LoadTexture(match_->View());
    if (!match) {
      return false;
    }
    sprites_ = {
      sunny::Sprite{650, 250, 7, 7, 0, 1, *checker},
      sunny::Sprite{},
      sunny::Sprite{},
      sunny::Sprite{},
      sunny::Sprite{640, 260, 3, 3, -std::numbers::pi_v<float> / 4.0f, 1.0f, *match},
      sunny::Sprite{795, 270, 3, 3, std::numbers::pi_v<float> / 8.0f, 0.65f, *match},
    };
    const auto append = [&](const auto& shape) {
      triangles_.insert(triangles_.end(), shape.begin(), shape.end());
    };
    append(sunny::Rectangle({40, 60}, 340, 290, {0.045f, 0.08f, 0.14f}));
    append(sunny::Rectangle({55, 400}, 64, 46, {0.16f, 0.62f, 0.81f}));
    append(sunny::Line({146, 445}, {215, 401}, 5, {0.34f, 0.8f, 0.48f}));
    triangles_.push_back({{244, 446}, {280, 397}, {318, 446}, {1.0f, 0.58f, 0.16f}});
    for (size_t index = 0; index < texts.size(); ++index) {
      const auto& text = *texts[index];
      const float left = 62;
      const float top = 90 + 80 * index;
      const auto texture = engine.LoadTexture(text.View());
      if (!texture) {
        return false;
      }
      sprites_[1 + index] = {left - text.origin.x + text.width * 0.5f,
                             top - text.origin.y + text.height * 0.5f,
                             1, 1, 0, 1, *texture};
      const float underline_y = top + text.metrics.height + 5;
      append(sunny::Line({left, underline_y}, {left + text.metrics.width, underline_y},
                         2, {0.35f, 0.78f, 1.0f}));
    }
    if (smoke_test_) {
      for (const auto* text : texts) {
        bool has_ink = false;
        for (size_t index = 3; index < text->pixels.size(); index += 4) {
          has_ink |= text->pixels[index] != 0;
        }
        if (!has_ink || text->metrics.width <= 0) {
          std::fputs("The multilingual text sample has no visible glyphs or width.\n", stderr);
          return false;
        }
      }
      const auto measured = sunny::MeasureText(L"日本語の文字表示", {L"Yu Gothic UI", L"ja-JP", 30});
      if (!measured || measured->width != japanese->metrics.width) {
        std::fputs("The measured width differs from the rendered layout.\n", stderr);
        return false;
      }
      std::printf("Text widths: Japanese %.1f, Chinese %.1f, Korean %.1f pixels.\n",
                  japanese->metrics.width, chinese->metrics.width, korean->metrics.width);
    }
    return true;
  }

  void OnUpdate(const sunny::Input& input, double) override {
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
      for (size_t index = sprites_.size(); index-- > kFirstMatch;) {
        if (HitMatch(*click.press_position, sprites_[index], match_->View())) {
          selected_ = index;
          break;
        }
      }
    }
    for (size_t index = kFirstMatch; index < sprites_.size(); ++index) {
      const bool highlighted = index == selected_;
      sprites_[index].opacity = highlighted ? 1.0f : 0.65f;
      sprites_[index].scale_x = sprites_[index].scale_y = highlighted ? 3.3f : 3.0f;
    }
  }

  void OnDraw(sunny::SunnyEngine& engine) override {
    engine.Submit(sprites_, triangles_);
  }

  bool SecondMatchSelected() const { return selected_ == kSecondMatch; }

 private:
  static constexpr size_t kFirstMatch = 4;
  static constexpr size_t kSecondMatch = 5;

  bool smoke_test_;
  size_t selected_ = 0;
  std::optional<sunny::PngImage> match_;
  std::array<sunny::Sprite, 6> sprites_{};
  std::vector<sunny::Triangle> triangles_;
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
    std::puts("The second matchstick was selected after resizing.");
  }
  return result;
}
