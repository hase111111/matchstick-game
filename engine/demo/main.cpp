//! @file main.cpp
//! @copyright 2026 Taisei Hasegawa

#include "demo_game.hpp"

#include <cstdio>
#include <memory>
#include <string_view>
#include <utility>

#include <sunny_engine.hpp>

int main(int argc, char** argv) {
  const bool smoke_test = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
  auto game = std::make_unique<DemoGame>(smoke_test);
  const auto* demo = game.get();
  sunny::SunnyEngine engine(std::move(game));
  if (!engine.Initialize({.title = L"Sunny Engine",
                          .width = DemoGame::kWidth,
                          .height = DemoGame::kHeight,
                          .msaa_4x = true})) {
    return 1;
  }

  const sunny::int32 result = engine.Run(smoke_test);
  if (smoke_test && result == 0 && !demo->SecondMatchSelected()) {
    std::fputs("The click did not select the second matchstick after resize.\n", stderr);
    return 1;
  }
  if (smoke_test && result == 0) {
    if (!demo->PlayedSoundOnUpdate()) {
      std::fputs("OnUpdate did not start playback through AudioContext.\n", stderr);
      return 1;
    }
    if (!demo->DrewChangedMessage()) {
      std::fputs("The selection message did not change while drawing.\n", stderr);
      return 1;
    }
    std::puts("The second matchstick was selected and the displayed message changed.");
    std::puts("OnUpdate started playback through AudioContext.");
  }
  return result;
}
