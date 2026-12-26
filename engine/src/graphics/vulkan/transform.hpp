//! @file transform.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <cstddef>

#include "core/integer_types.hpp"

namespace sunny {

struct Transform {
  float center[2];
  float size[2];
  float canvas[2];
  float angle;
  float opacity;
  float vertices[3][2];
  uint32 solid;
  alignas(16) float tint[4];
};
static_assert(offsetof(Transform, tint) == 64);
static_assert(sizeof(Transform) == 80);

}  // namespace sunny
