//! @file intersects.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include "core/vector2.hpp"

namespace sunny {

struct Arc;
struct Circle;
struct Line;
struct Rectangle;
struct Triangle;

//! @brief 境界を含めた図形の交差を判定する。線分に描画時の線幅は含まない。
//! @details 寸法がゼロの図形や退化した三角形は点または線分として扱う。
//! 負の半径・寸法や非有限値を含む図形は交差しない。
[[nodiscard]] bool Intersects(Vector2 a, Vector2 b);
[[nodiscard]] bool Intersects(Vector2 point, const Line& line);
[[nodiscard]] bool Intersects(Vector2 point, const Rectangle& rectangle);
[[nodiscard]] bool Intersects(Vector2 point, const Triangle& triangle);
[[nodiscard]] bool Intersects(Vector2 point, const Circle& circle);

[[nodiscard]] bool Intersects(const Line& a, const Line& b);
[[nodiscard]] bool Intersects(const Line& line, const Rectangle& rectangle);
[[nodiscard]] bool Intersects(const Line& line, const Triangle& triangle);
[[nodiscard]] bool Intersects(const Line& line, const Circle& circle);

[[nodiscard]] bool Intersects(const Rectangle& a, const Rectangle& b);
[[nodiscard]] bool Intersects(const Rectangle& rectangle, const Triangle& triangle);
[[nodiscard]] bool Intersects(const Rectangle& rectangle, const Circle& circle);

[[nodiscard]] bool Intersects(const Triangle& a, const Triangle& b);
[[nodiscard]] bool Intersects(const Triangle& triangle, const Circle& circle);
[[nodiscard]] bool Intersects(const Circle& a, const Circle& b);

//! @brief 描画時の線幅を含めず、端点を含む円弧との交差を判定する。
//! @details 半径ゼロの円弧は中心点、掃引角ゼロの円弧は開始点として扱う。
[[nodiscard]] bool Intersects(Vector2 point, const Arc& arc);
[[nodiscard]] bool Intersects(const Line& line, const Arc& arc);
[[nodiscard]] bool Intersects(const Rectangle& rectangle, const Arc& arc);
[[nodiscard]] bool Intersects(const Triangle& triangle, const Arc& arc);
[[nodiscard]] bool Intersects(const Circle& circle, const Arc& arc);
[[nodiscard]] bool Intersects(const Arc& a, const Arc& b);

[[nodiscard]] inline bool Intersects(const Line& line, Vector2 point) {
  return Intersects(point, line);
}
[[nodiscard]] inline bool Intersects(const Rectangle& rectangle, Vector2 point) {
  return Intersects(point, rectangle);
}
[[nodiscard]] inline bool Intersects(const Triangle& triangle, Vector2 point) {
  return Intersects(point, triangle);
}
[[nodiscard]] inline bool Intersects(const Circle& circle, Vector2 point) {
  return Intersects(point, circle);
}
[[nodiscard]] inline bool Intersects(const Rectangle& rectangle, const Line& line) {
  return Intersects(line, rectangle);
}
[[nodiscard]] inline bool Intersects(const Triangle& triangle, const Line& line) {
  return Intersects(line, triangle);
}
[[nodiscard]] inline bool Intersects(const Circle& circle, const Line& line) {
  return Intersects(line, circle);
}
[[nodiscard]] inline bool Intersects(const Triangle& triangle, const Rectangle& rectangle) {
  return Intersects(rectangle, triangle);
}
[[nodiscard]] inline bool Intersects(const Circle& circle, const Rectangle& rectangle) {
  return Intersects(rectangle, circle);
}
[[nodiscard]] inline bool Intersects(const Circle& circle, const Triangle& triangle) {
  return Intersects(triangle, circle);
}
[[nodiscard]] inline bool Intersects(const Arc& arc, Vector2 point) {
  return Intersects(point, arc);
}
[[nodiscard]] inline bool Intersects(const Arc& arc, const Line& line) {
  return Intersects(line, arc);
}
[[nodiscard]] inline bool Intersects(const Arc& arc, const Rectangle& rectangle) {
  return Intersects(rectangle, arc);
}
[[nodiscard]] inline bool Intersects(const Arc& arc, const Triangle& triangle) {
  return Intersects(triangle, arc);
}
[[nodiscard]] inline bool Intersects(const Arc& arc, const Circle& circle) {
  return Intersects(circle, arc);
}

}  // namespace sunny
