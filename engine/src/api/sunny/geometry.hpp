//! @file geometry.hpp
//! @copyright Taisei Hasegawa
#pragma once

namespace sunny {

class DrawContext;

struct Point {
  float x;
  float y;
};

//! @brief 0 から 1 のリニア RGB とストレートアルファ。
struct Color {
  float red;
  float green;
  float blue;
  float alpha = 1;
};

struct Triangle {
  Point a;
  Point b;
  Point c;
  Color color;

  void Draw(DrawContext& draw) const;
};

struct Rectangle {
  Point top_left;
  float width;
  float height;
  Color color;

  void Draw(DrawContext& draw) const;
};

struct Line {
  Point start;
  Point end;
  float thickness;
  Color color;

  void Draw(DrawContext& draw) const;
};

}  // namespace sunny
