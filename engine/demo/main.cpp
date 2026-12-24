#include <sunny/application.hpp>
#include <sunny/png.hpp>

#include <array>
#include <numbers>
#include <string_view>

int main(int argc, char** argv) {
  const bool smoke_test = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
  const auto checker = sunny::LoadPng("assets/checker.png");
  const auto match = sunny::LoadPng("assets/match.png");
  if (!checker || !match) {
    return 1;
  }
  const std::array textures{checker->View(), match->View()};
  constexpr std::array sprites{
    sunny::Sprite{420, 270, 8, 8},
    sunny::Sprite{450, 278, 3, 3, -std::numbers::pi_v<float> / 4.0f, 1.0f, 1},
    sunny::Sprite{620, 270, 3, 3, std::numbers::pi_v<float> / 8.0f, 0.65f, 1},
  };
  return sunny::run(L"Sunny Engine", 960, 540, {textures, sprites}, smoke_test);
}
