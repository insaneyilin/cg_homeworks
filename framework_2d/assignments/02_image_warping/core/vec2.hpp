#pragma once

#include <cmath>

namespace imagewarp {

struct Vec2 {
  float x = 0.0F;
  float y = 0.0F;

  Vec2() = default;
  Vec2(float px, float py) : x(px), y(py) {}

  Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
  Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
  Vec2 operator*(float s) const { return {x * s, y * s}; }
  Vec2 operator/(float s) const { return {x / s, y / s}; }
  Vec2& operator+=(Vec2 o) {
    x += o.x;
    y += o.y;
    return *this;
  }
  Vec2 operator-() const { return {-x, -y}; }
};

inline float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }

inline float cross(Vec2 a, Vec2 b) { return a.x * b.y - a.y * b.x; }

inline float length(Vec2 v) { return std::sqrt(dot(v, v)); }

inline float dist_sq(Vec2 a, Vec2 b) {
  const float dx = a.x - b.x;
  const float dy = a.y - b.y;
  return dx * dx + dy * dy;
}

inline float dist(Vec2 a, Vec2 b) { return std::sqrt(dist_sq(a, b)); }

}  // namespace imagewarp
