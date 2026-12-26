//! @file triangle.cpp
//! @copyright 2026 Taisei Hasegawa

#include "triangle.hpp"

#include "graphics/draw_context.hpp"

namespace sunny {

void Triangle::Draw(DrawContext& draw) const {
  draw.commands_.emplace_back(*this);
}

}  // namespace sunny
