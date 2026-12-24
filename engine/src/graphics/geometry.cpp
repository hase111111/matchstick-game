#include <sunny/geometry.hpp>

#include <cmath>

namespace sunny {

std::array<Triangle, 2> Line(Point start, Point end, float thickness, Color color) {
  const float dx = end.x - start.x;
  const float dy = end.y - start.y;
  const float length = std::hypot(dx, dy);
  if (length == 0 || thickness <= 0) {
    return {Triangle{start, start, start, color}, Triangle{start, start, start, color}};
  }
  const float offset_x = -dy * (thickness / (2 * length));
  const float offset_y = dx * (thickness / (2 * length));
  const Point a{start.x + offset_x, start.y + offset_y};
  const Point b{end.x + offset_x, end.y + offset_y};
  const Point c{start.x - offset_x, start.y - offset_y};
  const Point d{end.x - offset_x, end.y - offset_y};
  return {Triangle{a, b, c, color}, Triangle{b, d, c, color}};
}

}  // namespace sunny
