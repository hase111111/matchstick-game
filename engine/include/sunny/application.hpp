#pragma once

#include <functional>

#include "input.hpp"
#include "sprite.hpp"

namespace sunny {

using GameUpdate = std::function<void(const Input&, double step_seconds)>;

int run(const wchar_t* title, int width, int height, const SpriteScene& scene,
        const GameUpdate& update, bool smoke_test);

}  // namespace sunny
