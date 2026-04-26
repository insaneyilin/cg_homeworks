#include "generalized_barycentric.hpp"

#include <algorithm>
#include <cmath>

#include "scanline_raster.hpp"

namespace imagewarp {

namespace {

constexpr float kEps = 1e-7F;

float signed_area2(Vec2 a, Vec2 b, Vec2 c) { return cross(b - a, c - a); }

void normalize_weights(std::vector<float>* w) {
  double s = 0.0;
  for (float x : *w) {
    s += static_cast<double>(x);
  }
  if (s < 1e-30) {
    const float inv = 1.0F / static_cast<float>(w->size());
    for (float& x : *w) {
      x = inv;
    }
    return;
  }
  const float inv = static_cast<float>(1.0 / s);
  for (float& x : *w) {
    x *= inv;
  }
}

void weights_wachspress(const std::vector<Vec2>& v, Vec2 y,
                        std::vector<float>* w) {
  const int n = static_cast<int>(v.size());
  w->assign(static_cast<std::size_t>(n), 1.0F);
  for (int i = 0; i < n; ++i) {
    float wi = 1.0F;
    for (int j = 0; j < n; ++j) {
      if (j == i || j == (i - 1 + n) % n) {
        continue;
      }
      const Vec2& vj = v[static_cast<std::size_t>(j)];
      const Vec2& vj1 = v[static_cast<std::size_t>((j + 1) % n)];
      const float a = signed_area2(vj, vj1, y);
      wi *= std::max(a, kEps);
    }
    (*w)[static_cast<std::size_t>(i)] = wi;
  }
  normalize_weights(w);
}

float angle_between(Vec2 a, Vec2 b) {
  const float la = length(a);
  const float lb = length(b);
  if (la < kEps || lb < kEps) {
    return 0.0F;
  }
  const float c = std::clamp(dot(a, b) / (la * lb), -1.0F, 1.0F);
  return std::acos(c);
}

void weights_mean_value(const std::vector<Vec2>& v, Vec2 y,
                        std::vector<float>* w) {
  const int n = static_cast<int>(v.size());
  w->assign(static_cast<std::size_t>(n), 0.0F);
  for (int i = 0; i < n; ++i) {
    const Vec2 vi = v[static_cast<std::size_t>(i)];
    const Vec2 vim = v[static_cast<std::size_t>((i - 1 + n) % n)];
    const Vec2 vip = v[static_cast<std::size_t>((i + 1) % n)];
    const Vec2 rim = vim - y;
    const Vec2 ri = vi - y;
    const Vec2 rip = vip - y;
    const float a_prev = angle_between(rim, ri);
    const float a_next = angle_between(ri, rip);
    const float li = std::max(length(ri), kEps);
    (*w)[static_cast<std::size_t>(i)] =
        (std::tan(a_prev * 0.5F) + std::tan(a_next * 0.5F)) / li;
  }
  normalize_weights(w);
}

// Graph-harmonic / fan-based discrete harmonic approximation: triangulate by
// centroid, harmonic at centroid with Dirichlet on cage gives u_k(c)=1/n;
// inside triangle (c,v_i,v_{i+1}) use PL combination.
void weights_discrete_harmonic_fan(const std::vector<Vec2>& v, Vec2 y,
                                   std::vector<float>* w) {
  const int n = static_cast<int>(v.size());
  w->assign(static_cast<std::size_t>(n), 0.0F);
  if (n < 3) {
    normalize_weights(w);
    return;
  }
  Vec2 c{0.0F, 0.0F};
  for (const Vec2& p : v) {
    c += p;
  }
  c = c * (1.0F / static_cast<float>(n));

  int tri = -1;
  for (int i = 0; i < n; ++i) {
    const Vec2& vi = v[static_cast<std::size_t>(i)];
    const Vec2& vip = v[static_cast<std::size_t>((i + 1) % n)];
    if (point_in_triangle(y, c, vi, vip)) {
      tri = i;
      break;
    }
  }
  if (tri < 0) {
    weights_mean_value(v, y, w);
    return;
  }
  const Vec2& vi = v[static_cast<std::size_t>(tri)];
  const Vec2& vip = v[static_cast<std::size_t>((tri + 1) % n)];
  float bu = 0.0F;
  float bv = 0.0F;
  float bw = 0.0F;
  const Vec2 v0 = vi - c;
  const Vec2 v1 = vip - c;
  const Vec2 v2 = y - c;
  const float d00 = dot(v0, v0);
  const float d01 = dot(v0, v1);
  const float d11 = dot(v1, v1);
  const float d20 = dot(v2, v0);
  const float d21 = dot(v2, v1);
  const float denom = d00 * d11 - d01 * d01;
  if (std::fabs(denom) < 1e-12F) {
    bu = bv = bw = 1.0F / 3.0F;
  } else {
    bv = (d11 * d20 - d01 * d21) / denom;
    bw = (d00 * d21 - d01 * d20) / denom;
    bu = 1.0F - bv - bw;
  }
  const float inv_n = 1.0F / static_cast<float>(n);
  for (int k = 0; k < n; ++k) {
    float val = bu * inv_n;
    if (k == tri) {
      val += bv;
    }
    if (k == (tri + 1) % n) {
      val += bw;
    }
    (*w)[static_cast<std::size_t>(k)] = val;
  }
  normalize_weights(w);
}

}  // namespace

Vec2 polygon_centroid(const std::vector<Vec2>& poly) {
  Vec2 c{0.0F, 0.0F};
  for (const Vec2& p : poly) {
    c += p;
  }
  if (poly.empty()) {
    return c;
  }
  return c * (1.0F / static_cast<float>(poly.size()));
}

void generalized_barycentric_weights(const std::vector<Vec2>& poly_ccw, Vec2 y,
                                     BarycentricKind kind,
                                     std::vector<float>* weights_out) {
  switch (kind) {
    case BarycentricKind::kWachspress:
      weights_wachspress(poly_ccw, y, weights_out);
      break;
    case BarycentricKind::kMeanValue:
      weights_mean_value(poly_ccw, y, weights_out);
      break;
    case BarycentricKind::kDiscreteHarmonic:
      weights_discrete_harmonic_fan(poly_ccw, y, weights_out);
      break;
  }
}

}  // namespace imagewarp
