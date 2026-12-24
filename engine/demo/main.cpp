#include <sunny/application.hpp>
#include <sunny/png.hpp>
#include <sunny/text.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string_view>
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

}  // namespace

int main(int argc, char** argv) {
  const bool smoke_test = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
  const auto checker = sunny::LoadPng("assets/checker.png");
  const auto match = sunny::LoadPng("assets/match.png");
  if (!checker || !match) {
    return 1;
  }
  const auto japanese = sunny::RasterizeText(L"日本語の文字表示", {L"Yu Gothic UI", L"ja-JP", 30});
  const auto chinese = sunny::RasterizeText(L"简体中文文字显示", {L"Microsoft YaHei UI", L"zh-CN", 30});
  const auto korean = sunny::RasterizeText(L"한국어 텍스트 표시", {L"Malgun Gothic", L"ko-KR", 30});
  if (!japanese || !chinese || !korean) {
    return 1;
  }
  const std::array texts{&*japanese, &*chinese, &*korean};
  const std::array textures{checker->View(), match->View(), japanese->View(),
                            chinese->View(), korean->View()};
  std::array sprites{
    sunny::Sprite{650, 250, 7, 7},
    sunny::Sprite{},
    sunny::Sprite{},
    sunny::Sprite{},
    sunny::Sprite{640, 260, 3, 3, -std::numbers::pi_v<float> / 4.0f, 1.0f, 1},
    sunny::Sprite{795, 270, 3, 3, std::numbers::pi_v<float> / 8.0f, 0.65f, 1},
  };
  std::vector<sunny::Triangle> triangles;
  const auto append = [&](const auto& shape) {
    triangles.insert(triangles.end(), shape.begin(), shape.end());
  };
  append(sunny::Rectangle({40, 60}, 340, 290, {0.045f, 0.08f, 0.14f}));
  append(sunny::Rectangle({55, 400}, 64, 46, {0.16f, 0.62f, 0.81f}));
  append(sunny::Line({146, 445}, {215, 401}, 5, {0.34f, 0.8f, 0.48f}));
  triangles.push_back({{244, 446}, {280, 397}, {318, 446}, {1.0f, 0.58f, 0.16f}});
  for (size_t index = 0; index < texts.size(); ++index) {
    const auto& text = *texts[index];
    const float left = 62;
    const float top = 90 + 80 * index;
    sprites[1 + index] = {left - text.origin.x + text.width * 0.5f,
                          top - text.origin.y + text.height * 0.5f,
                          1, 1, 0, 1, 2 + index};
    const float underline_y = top + text.metrics.height + 5;
    append(sunny::Line({left, underline_y}, {left + text.metrics.width, underline_y},
                       2, {0.35f, 0.78f, 1.0f}));
  }
  constexpr size_t kFirstMatch = 4;
  constexpr size_t kSecondMatch = 5;
  size_t selected = 0;
  const auto update = [&](const sunny::Input& input, double) {
    if (input.keyboard(sunny::Key::kLeft).pressed) {
      selected = kFirstMatch;
    }
    if (input.keyboard(sunny::Key::kRight).pressed) {
      selected = kSecondMatch;
    }
    if (input.keyboard(sunny::Key::kEscape).pressed) {
      selected = 0;
    }
    const auto& click = input.mouse(sunny::MouseButton::kLeft);
    if (click.pressed && click.press_position) {
      selected = 0;
      for (size_t index = sprites.size(); index-- > kFirstMatch;) {
        if (HitMatch(*click.press_position, sprites[index], textures[sprites[index].texture_index])) {
          selected = index;
          break;
        }
      }
    }
    for (size_t index = kFirstMatch; index < sprites.size(); ++index) {
      const bool highlighted = index == selected;
      sprites[index].opacity = highlighted ? 1.0f : 0.65f;
      sprites[index].scale_x = sprites[index].scale_y = highlighted ? 3.3f : 3.0f;
    }
  };
  if (smoke_test) {
    for (const auto* text : texts) {
      bool has_ink = false;
      for (size_t index = 3; index < text->pixels.size(); index += 4) {
        has_ink |= text->pixels[index] != 0;
      }
      if (!has_ink || text->metrics.width <= 0) {
        std::fputs("The multilingual text sample has no visible glyphs or width.\n", stderr);
        return 1;
      }
    }
    const auto measured = sunny::MeasureText(L"日本語の文字表示", {L"Yu Gothic UI", L"ja-JP", 30});
    if (!measured || measured->width != japanese->metrics.width) {
      std::fputs("The measured width differs from the rendered layout.\n", stderr);
      return 1;
    }
    std::printf("Text widths: Japanese %.1f, Chinese %.1f, Korean %.1f pixels.\n",
                japanese->metrics.width, chinese->metrics.width, korean->metrics.width);
  }
  const int result = sunny::run(L"Sunny Engine", 960, 540, {textures, sprites, triangles},
                                update, smoke_test);
  if (smoke_test && result == 0 && selected != kSecondMatch) {
    std::fputs("The click did not select the second matchstick after resize.\n", stderr);
    return 1;
  }
  if (smoke_test && result == 0) {
    std::puts("The second matchstick was selected after resizing.");
  }
  return result;
}
