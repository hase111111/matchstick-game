//! @file intersects.cpp
//! @copyright 2026 Taisei Hasegawa

#include "intersects.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>

#include "arc.hpp"
#include "circle.hpp"
#include "line.hpp"
#include "rectangle.hpp"
#include "triangle.hpp"

namespace sunny {
namespace {

using Point = Vector2Base<double>;

struct Polygon {
  std::array<Point, 4> vertices;
  std::size_t size;

  Point EdgeEnd(std::size_t index) const { return vertices[(index + 1) % size]; }
};

Point ToPoint(Vector2 point) { return {point.x, point.y}; }

Polygon ToPolygon(Vector2 point) { return {{ToPoint(point)}, 1}; }

Polygon ToPolygon(const Line& line) { return {{ToPoint(line.start), ToPoint(line.end)}, 2}; }

Polygon ToPolygon(const Rectangle& rectangle) {
  if (!(rectangle.width >= 0 && rectangle.height >= 0)) {
    return {{}, 0};
  }
  const Point top_left = ToPoint(rectangle.top_left);
  const double right = top_left.x + rectangle.width;
  const double bottom = top_left.y + rectangle.height;
  return {{top_left, Point{right, top_left.y}, Point{right, bottom}, Point{top_left.x, bottom}}, 4};
}

Polygon ToPolygon(const Triangle& triangle) {
  return {{ToPoint(triangle.a), ToPoint(triangle.b), ToPoint(triangle.c)}, 3};
}

bool IsFinite(Point point) { return std::isfinite(point.x) && std::isfinite(point.y); }

bool IsValid(const Polygon& polygon) {
  return polygon.size != 0 &&
         std::all_of(polygon.vertices.begin(), polygon.vertices.begin() + polygon.size, IsFinite);
}

bool IsValid(const Circle& circle) {
  return std::isfinite(circle.radius) && circle.radius >= 0 && IsFinite(ToPoint(circle.center));
}

double Cross(Point a, Point b) { return a.x * b.y - a.y * b.x; }

double Dot(Point a, Point b) { return a.x * b.x + a.y * b.y; }

bool InSegmentBounds(Point point, Point a, Point b) {
  return std::min(a.x, b.x) <= point.x && point.x <= std::max(a.x, b.x) &&
         std::min(a.y, b.y) <= point.y && point.y <= std::max(a.y, b.y);
}

bool OppositeSigns(double a, double b) { return (a < 0 && b > 0) || (a > 0 && b < 0); }

bool SegmentsIntersect(Point a, Point b, Point c, Point d) {
  const double c_side = Cross(b - a, c - a);
  const double d_side = Cross(b - a, d - a);
  const double a_side = Cross(d - c, a - c);
  const double b_side = Cross(d - c, b - c);
  return (OppositeSigns(c_side, d_side) && OppositeSigns(a_side, b_side)) ||
         (c_side == 0 && InSegmentBounds(c, a, b)) || (d_side == 0 && InSegmentBounds(d, a, b)) ||
         (a_side == 0 && InSegmentBounds(a, c, d)) || (b_side == 0 && InSegmentBounds(b, c, d));
}

bool Contains(const Polygon& polygon, Point point) {
  bool all_positive = true;
  bool all_negative = true;
  for (std::size_t i = 0; i < polygon.size; ++i) {
    const Point a = polygon.vertices[i];
    const Point b = polygon.EdgeEnd(i);
    const double side = Cross(b - a, point - a);
    if (side == 0 && InSegmentBounds(point, a, b)) {
      return true;
    }
    all_positive &= side > 0;
    all_negative &= side < 0;
  }
  return all_positive || all_negative;
}

bool PolygonsIntersect(const Polygon& a, const Polygon& b) {
  if (!IsValid(a) || !IsValid(b)) {
    return false;
  }
  // 辺が交差しない場合、重なりは一方が他方の内側にある場合に限られる。
  if (Contains(a, b.vertices[0]) || Contains(b, a.vertices[0])) {
    return true;
  }
  for (std::size_t i = 0; i < a.size; ++i) {
    for (std::size_t j = 0; j < b.size; ++j) {
      if (SegmentsIntersect(a.vertices[i], a.EdgeEnd(i), b.vertices[j], b.EdgeEnd(j))) {
        return true;
      }
    }
  }
  return false;
}

bool SegmentIntersectsCircle(Point a, Point b, Point center, double radius_squared) {
  const Point edge = b - a;
  const Point offset = center - a;
  const double projection = Dot(offset, edge);
  if (projection <= 0) {
    return offset.GetSquaredLength() <= radius_squared;
  }
  const double edge_squared = edge.GetSquaredLength();
  if (projection >= edge_squared) {
    return (center - b).GetSquaredLength() <= radius_squared;
  }
  const double area = Cross(edge, offset);
  return area * area <= radius_squared * edge_squared;
}

bool PolygonIntersectsCircle(const Polygon& polygon, const Circle& circle) {
  if (!IsValid(polygon) || !IsValid(circle)) {
    return false;
  }
  const Point center = ToPoint(circle.center);
  if (Contains(polygon, center)) {
    return true;
  }
  const double radius = circle.radius;
  for (std::size_t i = 0; i < polygon.size; ++i) {
    if (SegmentIntersectsCircle(polygon.vertices[i], polygon.EdgeEnd(i), center, radius * radius)) {
      return true;
    }
  }
  return false;
}

constexpr double kFullTurn = 2 * std::numbers::pi_v<double>;
// float で指定する角度や座標の丸めを許容する。
constexpr double kArcTolerance = 4 * std::numeric_limits<float>::epsilon();

struct ArcRange {
  explicit ArcRange(const Arc& arc)
      : center(ToPoint(arc.center)), radius(arc.radius),
        start(std::remainder(arc.start_radians, kFullTurn)), sweep(arc.sweep_radians) {}

  bool Valid() const {
    return IsFinite(center) && std::isfinite(radius) && radius >= 0 &&
           std::isfinite(start) && std::isfinite(sweep);
  }

  bool Includes(double angle) const {
    const double width = std::abs(sweep);
    if (width >= kFullTurn) {
      return true;
    }
    double delta = std::fmod(sweep < 0 ? start - angle : angle - start, kFullTurn);
    if (delta < 0) {
      delta += kFullTurn;
    }
    return delta <= width + kArcTolerance || delta >= kFullTurn - kArcTolerance;
  }

  bool IncludesDirection(Point offset) const { return Includes(std::atan2(offset.y, offset.x)); }

  Point Offset(double angle) const { return {radius * std::cos(angle), radius * std::sin(angle)}; }

  bool ContainsPoint(Point point) const {
    const Point offset = point - center;
    const double distance = offset.GetLength();
    if (radius == 0) {
      return distance == 0;
    }
    return std::abs(distance - radius) <= kArcTolerance * radius && IncludesDirection(offset);
  }

  Point center;
  double radius;
  double start;
  double sweep;
};

bool SegmentIntersectsArc(Point a, Point b, const ArcRange& arc) {
  if (arc.ContainsPoint(a) || arc.ContainsPoint(b)) {
    return true;
  }
  const Point edge = b - a;
  const double edge_squared = edge.GetSquaredLength();
  if (edge_squared == 0) {
    return false;
  }
  const Point to_start = a - arc.center;
  const double area = Cross(edge, to_start);
  const double radicand = arc.radius * arc.radius * edge_squared - area * area;
  if (radicand < 0) {
    return false;
  }
  const double projection = -Dot(to_start, edge);
  const double chord = std::sqrt(radicand);
  for (const double numerator : {projection - chord, projection + chord}) {
    if (0 <= numerator && numerator <= edge_squared &&
        arc.IncludesDirection(to_start + edge * (numerator / edge_squared))) {
      return true;
    }
  }
  return false;
}

bool PolygonIntersectsArc(const Polygon& polygon, const Arc& arc) {
  const ArcRange range(arc);
  if (!IsValid(polygon) || !range.Valid()) {
    return false;
  }
  if (Contains(polygon, range.center + range.Offset(range.start))) {
    return true;
  }
  for (std::size_t i = 0; i < polygon.size; ++i) {
    if (SegmentIntersectsArc(polygon.vertices[i], polygon.EdgeEnd(i), range)) {
      return true;
    }
  }
  return false;
}

}  // namespace

bool Intersects(Vector2 a, Vector2 b) {
  return PolygonsIntersect(ToPolygon(a), ToPolygon(b));
}

bool Intersects(Vector2 point, const Line& line) {
  return PolygonsIntersect(ToPolygon(point), ToPolygon(line));
}

bool Intersects(Vector2 point, const Rectangle& rectangle) {
  return PolygonsIntersect(ToPolygon(point), ToPolygon(rectangle));
}

bool Intersects(Vector2 point, const Triangle& triangle) {
  return PolygonsIntersect(ToPolygon(point), ToPolygon(triangle));
}

bool Intersects(Vector2 point, const Circle& circle) {
  return PolygonIntersectsCircle(ToPolygon(point), circle);
}

bool Intersects(const Line& a, const Line& b) {
  return PolygonsIntersect(ToPolygon(a), ToPolygon(b));
}

bool Intersects(const Line& line, const Rectangle& rectangle) {
  return PolygonsIntersect(ToPolygon(line), ToPolygon(rectangle));
}

bool Intersects(const Line& line, const Triangle& triangle) {
  return PolygonsIntersect(ToPolygon(line), ToPolygon(triangle));
}

bool Intersects(const Line& line, const Circle& circle) {
  return PolygonIntersectsCircle(ToPolygon(line), circle);
}

bool Intersects(const Rectangle& a, const Rectangle& b) {
  return PolygonsIntersect(ToPolygon(a), ToPolygon(b));
}

bool Intersects(const Rectangle& rectangle, const Triangle& triangle) {
  return PolygonsIntersect(ToPolygon(rectangle), ToPolygon(triangle));
}

bool Intersects(const Rectangle& rectangle, const Circle& circle) {
  return PolygonIntersectsCircle(ToPolygon(rectangle), circle);
}

bool Intersects(const Triangle& a, const Triangle& b) {
  return PolygonsIntersect(ToPolygon(a), ToPolygon(b));
}

bool Intersects(const Triangle& triangle, const Circle& circle) {
  return PolygonIntersectsCircle(ToPolygon(triangle), circle);
}

bool Intersects(const Circle& a, const Circle& b) {
  if (!IsValid(a) || !IsValid(b)) {
    return false;
  }
  const double radii = static_cast<double>(a.radius) + b.radius;
  return (ToPoint(a.center) - ToPoint(b.center)).GetSquaredLength() <= radii * radii;
}

bool Intersects(Vector2 point, const Arc& arc) {
  const ArcRange range(arc);
  return IsFinite(ToPoint(point)) && range.Valid() && range.ContainsPoint(ToPoint(point));
}

bool Intersects(const Line& line, const Arc& arc) {
  return PolygonIntersectsArc(ToPolygon(line), arc);
}

bool Intersects(const Rectangle& rectangle, const Arc& arc) {
  return PolygonIntersectsArc(ToPolygon(rectangle), arc);
}

bool Intersects(const Triangle& triangle, const Arc& arc) {
  return PolygonIntersectsArc(ToPolygon(triangle), arc);
}

bool Intersects(const Circle& circle, const Arc& arc) {
  const ArcRange range(arc);
  if (!IsValid(circle) || !range.Valid()) {
    return false;
  }
  if (circle.radius == 0) {
    return range.ContainsPoint(ToPoint(circle.center));
  }
  // 円の中心に最も近い点は、円弧の端点か中心同士を結ぶ方向にある。
  const Point offset = ToPoint(circle.center) - range.center;
  const double radius = circle.radius;
  const double distance = offset.GetLength();
  if (std::abs(distance - range.radius) <= radius &&
      (distance == 0 || range.radius == 0 || range.IncludesDirection(offset))) {
    return true;
  }
  const double endpoint_radius = radius + kArcTolerance * range.radius;
  return (range.Offset(range.start) - offset).GetSquaredLength() <= endpoint_radius * endpoint_radius ||
         (range.Offset(range.start + range.sweep) - offset).GetSquaredLength() <= endpoint_radius * endpoint_radius;
}

bool Intersects(const Arc& a, const Arc& b) {
  const ArcRange first(a);
  const ArcRange second(b);
  if (!first.Valid() || !second.Valid()) {
    return false;
  }
  if (first.radius == 0) {
    return second.ContainsPoint(first.center);
  }
  if (second.radius == 0) {
    return first.ContainsPoint(second.center);
  }
  const Point offset = second.center - first.center;
  const double distance_squared = offset.GetSquaredLength();
  if (distance_squared == 0) {
    // 掃引方向をそろえたときの開始角が相手の範囲内なら重なる。
    const double first_start = first.start + std::min(0.0, first.sweep);
    const double second_start = second.start + std::min(0.0, second.sweep);
    return first.radius == second.radius &&
           (first.Includes(second_start) || second.Includes(first_start));
  }
  const double sum = first.radius + second.radius;
  const double difference = first.radius - second.radius;
  const double outer = sum * sum - distance_squared;
  const double inner = distance_squared - difference * difference;
  if (outer < 0 || inner < 0) {
    return false;
  }
  // 円同士の交点を、各中心からの変位として計算する。
  const double radius_difference_squared = difference * sum;
  const Point from_first = offset * ((distance_squared + radius_difference_squared) / (2 * distance_squared));
  const Point from_second = offset * (-(distance_squared - radius_difference_squared) / (2 * distance_squared));
  const Point perpendicular = Point{-offset.y, offset.x} * (std::sqrt(outer * inner) / (2 * distance_squared));
  return (first.IncludesDirection(from_first + perpendicular) &&
          second.IncludesDirection(from_second + perpendicular)) ||
         (first.IncludesDirection(from_first - perpendicular) &&
          second.IncludesDirection(from_second - perpendicular));
}

}  // namespace sunny
