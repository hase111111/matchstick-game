//! @file vector2.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <cmath>

namespace sunny {

//! @brief 2次元の座標または変位を表す。
template <typename T>
struct Vector2Base {
  T x{};
  T y{};

  constexpr Vector2Base& operator+=(const Vector2Base& other) {
    x += other.x;
    y += other.y;
    return *this;
  }

  constexpr Vector2Base& operator-=(const Vector2Base& other) {
    x -= other.x;
    y -= other.y;
    return *this;
  }

  constexpr Vector2Base& operator*=(T scalar) {
    x *= scalar;
    y *= scalar;
    return *this;
  }

  constexpr Vector2Base& operator/=(T scalar) {
    x /= scalar;
    y /= scalar;
    return *this;
  }

  friend constexpr Vector2Base operator+(Vector2Base left, const Vector2Base& right) {
    return left += right;
  }

  friend constexpr Vector2Base operator-(Vector2Base left, const Vector2Base& right) {
    return left -= right;
  }

  friend constexpr Vector2Base operator*(Vector2Base vector, T scalar) {
    return vector *= scalar;
  }

  friend constexpr Vector2Base operator*(T scalar, Vector2Base vector) {
    return vector *= scalar;
  }

  friend constexpr Vector2Base operator/(Vector2Base vector, T scalar) {
    return vector /= scalar;
  }

  [[nodiscard]] constexpr auto GetSquaredLength() const { return x * x + y * y; }

  [[nodiscard]] auto GetLength() const { return std::hypot(x, y); }
};

using Vector2 = Vector2Base<float>;

}  // namespace sunny
