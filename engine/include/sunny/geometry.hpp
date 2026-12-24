#pragma once

#include <array>

namespace sunny {

struct Point {
  float x;
  float y;
};

// Linear RGB and straight alpha, in the range [0, 1].
struct Color {
  float red;
  float green;
  float blue;
  float alpha = 1.0f;
};

struct Triangle {
  Point a;
  Point b;
  Point c;
  Color color;
};

inline std::array<Triangle, 2> Rectangle(Point top_left, float width, float height,
                                         Color color) {
  const Point top_right{top_left.x + width, top_left.y};
  const Point bottom_left{top_left.x, top_left.y + height};
  const Point bottom_right{top_right.x, bottom_left.y};
  return {Triangle{top_left, top_right, bottom_left, color},
          Triangle{top_right, bottom_right, bottom_left, color}};
}

std::array<Triangle, 2> Line(Point start, Point end, float thickness, Color color);

}  // namespace sunny
