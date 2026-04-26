#include "shapes.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace minidraw {
namespace {

constexpr float kHitEps = 8.0F;
constexpr float kHitEpsSq = kHitEps * kHitEps;
constexpr int kEllipseSegments = 48;

float dot2(ImVec2 a, ImVec2 b) { return a.x * b.x + a.y * b.y; }

float len_sq(ImVec2 v) { return dot2(v, v); }

ImVec2 operator+(ImVec2 a, ImVec2 b) { return ImVec2(a.x + b.x, a.y + b.y); }

ImVec2 operator-(ImVec2 a, ImVec2 b) { return ImVec2(a.x - b.x, a.y - b.y); }

ImVec2 operator*(ImVec2 v, float s) { return ImVec2(v.x * s, v.y * s); }

float dist_point_segment_sq(ImVec2 p, ImVec2 a, ImVec2 b) {
  const ImVec2 ab = b - a;
  const float ab2 = len_sq(ab);
  if (ab2 < 1e-8F) {
    return len_sq(p - a);
  }
  float t = dot2(p - a, ab) / ab2;
  t = std::clamp(t, 0.0F, 1.0F);
  const ImVec2 closest = a + ab * t;
  return len_sq(p - closest);
}

bool point_in_rect(ImVec2 p, ImVec2 mn, ImVec2 mx) {
  return p.x >= mn.x && p.x <= mx.x && p.y >= mn.y && p.y <= mx.y;
}

bool point_in_ellipse(ImVec2 p, ImVec2 center, ImVec2 radius) {
  if (radius.x < 1e-4F || radius.y < 1e-4F) {
    return false;
  }
  const float nx = (p.x - center.x) / radius.x;
  const float ny = (p.y - center.y) / radius.y;
  return (nx * nx + ny * ny) <= 1.0F;
}

bool point_in_polygon(ImVec2 p, const std::vector<ImVec2>& poly) {
  if (poly.size() < 3) {
    return false;
  }
  bool inside = false;
  const std::size_t n = poly.size();
  for (std::size_t i = 0, j = n - 1; i < n; j = i++) {
    const ImVec2& pi = poly[i];
    const ImVec2& pj = poly[j];
    const bool intersect =
        ((pi.y > p.y) != (pj.y > p.y)) &&
        (p.x < (pj.x - pi.x) * (p.y - pi.y) / (pj.y - pi.y + 1e-8F) + pi.x);
    if (intersect) {
      inside = !inside;
    }
  }
  return inside;
}

float dist_to_polyline_sq(ImVec2 p, const std::vector<ImVec2>& pts) {
  if (pts.empty()) {
    return std::numeric_limits<float>::max();
  }
  if (pts.size() == 1) {
    return len_sq(p - pts[0]);
  }
  float best = std::numeric_limits<float>::max();
  for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
    best = std::min(best, dist_point_segment_sq(p, pts[i], pts[i + 1]));
  }
  return best;
}

ImVec2 screen(ImVec2 canvas_local, ImVec2 origin) {
  return ImVec2(origin.x + canvas_local.x, origin.y + canvas_local.y);
}

}  // namespace

void Line::draw(ImDrawList* draw_list, ImVec2 canvas_origin) const {
  const ImVec2 sa = screen(a_, canvas_origin);
  const ImVec2 sb = screen(b_, canvas_origin);
  draw_list->AddLine(sa, sb, style().stroke, style().thickness);
  if (selected()) {
    draw_list->AddCircleFilled(sa, 4.0F, IM_COL32(255, 220, 0, 255));
    draw_list->AddCircleFilled(sb, 4.0F, IM_COL32(255, 220, 0, 255));
  }
}

bool Line::hit_test(ImVec2 point_canvas) const {
  return dist_point_segment_sq(point_canvas, a_, b_) <= kHitEpsSq;
}

BBox Line::bounds() const {
  return BBox{ImVec2(std::min(a_.x, b_.x), std::min(a_.y, b_.y)),
              ImVec2(std::max(a_.x, b_.x), std::max(a_.y, b_.y))};
}

void Line::translate(ImVec2 delta) {
  a_ = a_ + delta;
  b_ = b_ + delta;
}

void Line::set_endpoint(int i, ImVec2 p) {
  if (i == 0) {
    a_ = p;
  } else {
    b_ = p;
  }
}

RectShape::RectShape(ImVec2 corner0, ImVec2 corner1) {
  min_.x = std::min(corner0.x, corner1.x);
  min_.y = std::min(corner0.y, corner1.y);
  max_.x = std::max(corner0.x, corner1.x);
  max_.y = std::max(corner0.y, corner1.y);
}

void RectShape::normalize_() {
  const float x0 = std::min(min_.x, max_.x);
  const float y0 = std::min(min_.y, max_.y);
  const float x1 = std::max(min_.x, max_.x);
  const float y1 = std::max(min_.y, max_.y);
  min_.x = x0;
  min_.y = y0;
  max_.x = x1;
  max_.y = y1;
}

void RectShape::draw(ImDrawList* draw_list, ImVec2 canvas_origin) const {
  const ImVec2 smin = screen(min_, canvas_origin);
  const ImVec2 smax = screen(max_, canvas_origin);
  if (style().filled) {
    draw_list->AddRectFilled(smin, smax, style().fill);
  }
  draw_list->AddRect(smin, smax, style().stroke, 0.0F, 0, style().thickness);
  if (selected()) {
    for (int i = 0; i < 4; ++i) {
      const ImVec2 c = screen(corner(i), canvas_origin);
      draw_list->AddCircleFilled(c, 5.0F, IM_COL32(255, 220, 0, 255));
    }
  }
}

bool RectShape::hit_test(ImVec2 point_canvas) const {
  if (style().filled && point_in_rect(point_canvas, min_, max_)) {
    return true;
  }
  const float t = style().thickness * 0.5F + kHitEps;
  const BBox outer{ImVec2(min_.x - t, min_.y - t),
                   ImVec2(max_.x + t, max_.y + t)};
  const BBox inner{ImVec2(min_.x + t, min_.y + t),
                   ImVec2(max_.x - t, max_.y - t)};
  if (!outer.contains(point_canvas)) {
    return false;
  }
  if (inner.contains(point_canvas) && style().filled) {
    return true;
  }
  return outer.contains(point_canvas) && !inner.contains(point_canvas);
}

BBox RectShape::bounds() const { return BBox{min_, max_}; }

void RectShape::translate(ImVec2 delta) {
  min_ = min_ + delta;
  max_ = max_ + delta;
}

ImVec2 RectShape::corner(int i) const {
  switch (i) {
    case 0:
      return ImVec2(min_.x, min_.y);
    case 1:
      return ImVec2(max_.x, min_.y);
    case 2:
      return ImVec2(max_.x, max_.y);
    default:
      return ImVec2(min_.x, max_.y);
  }
}

void RectShape::set_corner(int i, ImVec2 p) {
  switch (i) {
    case 0:
      min_.x = p.x;
      min_.y = p.y;
      break;
    case 1:
      max_.x = p.x;
      min_.y = p.y;
      break;
    case 2:
      max_.x = p.x;
      max_.y = p.y;
      break;
    default:
      min_.x = p.x;
      max_.y = p.y;
      break;
  }
  normalize_();
}

EllipseShape::EllipseShape(ImVec2 corner0, ImVec2 corner1) {
  min_.x = std::min(corner0.x, corner1.x);
  min_.y = std::min(corner0.y, corner1.y);
  max_.x = std::max(corner0.x, corner1.x);
  max_.y = std::max(corner0.y, corner1.y);
}

void EllipseShape::normalize_() {
  const float x0 = std::min(min_.x, max_.x);
  const float y0 = std::min(min_.y, max_.y);
  const float x1 = std::max(min_.x, max_.x);
  const float y1 = std::max(min_.y, max_.y);
  min_.x = x0;
  min_.y = y0;
  max_.x = x1;
  max_.y = y1;
}

void EllipseShape::draw(ImDrawList* draw_list, ImVec2 canvas_origin) const {
  const ImVec2 center =
      ImVec2(0.5F * (min_.x + max_.x), 0.5F * (min_.y + max_.y));
  const ImVec2 radius =
      ImVec2(0.5F * (max_.x - min_.x), 0.5F * (max_.y - min_.y));
  const ImVec2 sc = screen(center, canvas_origin);
  if (style().filled) {
    draw_list->AddEllipseFilled(sc, radius, style().fill, 0.0F,
                                kEllipseSegments);
  }
  draw_list->AddEllipse(sc, radius, style().stroke, 0.0F, kEllipseSegments,
                        style().thickness);
  if (selected()) {
    for (int i = 0; i < 4; ++i) {
      const ImVec2 c = screen(corner(i), canvas_origin);
      draw_list->AddCircleFilled(c, 5.0F, IM_COL32(255, 220, 0, 255));
    }
  }
}

bool EllipseShape::hit_test(ImVec2 point_canvas) const {
  const ImVec2 center =
      ImVec2(0.5F * (min_.x + max_.x), 0.5F * (min_.y + max_.y));
  const ImVec2 radius =
      ImVec2(0.5F * (max_.x - min_.x), 0.5F * (max_.y - min_.y));
  if (style().filled && point_in_ellipse(point_canvas, center, radius)) {
    return true;
  }
  // Approximate stroke hit: band between outer and inner ellipse.
  const float t = style().thickness * 0.5F + kHitEps;
  const ImVec2 ro = ImVec2(radius.x + t, radius.y + t);
  const ImVec2 ri =
      ImVec2(std::max(radius.x - t, 0.0F), std::max(radius.y - t, 0.0F));
  const bool in_outer = point_in_ellipse(point_canvas, center, ro);
  const bool in_inner = point_in_ellipse(point_canvas, center, ri) &&
                        ri.x > 1e-3F && ri.y > 1e-3F;
  if (style().filled) {
    return in_outer && !in_inner;
  }
  return in_outer && !in_inner;
}

BBox EllipseShape::bounds() const { return BBox{min_, max_}; }

void EllipseShape::translate(ImVec2 delta) {
  min_ = min_ + delta;
  max_ = max_ + delta;
}

ImVec2 EllipseShape::corner(int i) const {
  switch (i) {
    case 0:
      return ImVec2(min_.x, min_.y);
    case 1:
      return ImVec2(max_.x, min_.y);
    case 2:
      return ImVec2(max_.x, max_.y);
    default:
      return ImVec2(min_.x, max_.y);
  }
}

void EllipseShape::set_corner(int i, ImVec2 p) {
  switch (i) {
    case 0:
      min_.x = p.x;
      min_.y = p.y;
      break;
    case 1:
      max_.x = p.x;
      min_.y = p.y;
      break;
    case 2:
      max_.x = p.x;
      max_.y = p.y;
      break;
    default:
      min_.x = p.x;
      max_.y = p.y;
      break;
  }
  normalize_();
}

PolygonShape::PolygonShape(std::vector<ImVec2> points)
    : points_(std::move(points)) {}

void PolygonShape::draw(ImDrawList* draw_list, ImVec2 canvas_origin) const {
  if (points_.size() < 2) {
    return;
  }
  std::vector<ImVec2> scr;
  scr.reserve(points_.size());
  for (const ImVec2& p : points_) {
    scr.push_back(screen(p, canvas_origin));
  }
  if (style().filled && points_.size() >= 3) {
    draw_list->AddConcavePolyFilled(scr.data(), static_cast<int>(scr.size()),
                                    style().fill);
  }
  draw_list->AddPolyline(scr.data(), static_cast<int>(scr.size()),
                         style().stroke, ImDrawFlags_Closed, style().thickness);
  if (selected()) {
    for (const ImVec2& p : scr) {
      draw_list->AddCircleFilled(p, 5.0F, IM_COL32(255, 220, 0, 255));
    }
  }
}

bool PolygonShape::hit_test(ImVec2 point_canvas) const {
  if (points_.size() < 2) {
    return false;
  }
  if (points_.size() >= 3 && style().filled &&
      point_in_polygon(point_canvas, points_)) {
    return true;
  }
  for (std::size_t i = 0; i < points_.size(); ++i) {
    const std::size_t j = (i + 1) % points_.size();
    if (dist_point_segment_sq(point_canvas, points_[i], points_[j]) <=
        kHitEpsSq) {
      return true;
    }
  }
  return false;
}

BBox PolygonShape::bounds() const {
  if (points_.empty()) {
    return BBox{};
  }
  float x0 = points_[0].x;
  float y0 = points_[0].y;
  float x1 = x0;
  float y1 = y0;
  for (const ImVec2& p : points_) {
    x0 = std::min(x0, p.x);
    y0 = std::min(y0, p.y);
    x1 = std::max(x1, p.x);
    y1 = std::max(y1, p.y);
  }
  return BBox{ImVec2(x0, y0), ImVec2(x1, y1)};
}

void PolygonShape::translate(ImVec2 delta) {
  for (ImVec2& p : points_) {
    p = p + delta;
  }
}

void PolygonShape::set_point(std::size_t index, ImVec2 p) {
  if (index < points_.size()) {
    points_[index] = p;
  }
}

FreehandShape::FreehandShape(std::vector<ImVec2> stroke)
    : stroke_(std::move(stroke)) {}

void FreehandShape::draw(ImDrawList* draw_list, ImVec2 canvas_origin) const {
  if (stroke_.size() < 2) {
    return;
  }
  std::vector<ImVec2> scr;
  scr.reserve(stroke_.size());
  for (const ImVec2& p : stroke_) {
    scr.push_back(screen(p, canvas_origin));
  }
  draw_list->AddPolyline(scr.data(), static_cast<int>(scr.size()),
                         style().stroke, 0, style().thickness);
}

bool FreehandShape::hit_test(ImVec2 point_canvas) const {
  return dist_to_polyline_sq(point_canvas, stroke_) <= kHitEpsSq;
}

BBox FreehandShape::bounds() const {
  if (stroke_.empty()) {
    return BBox{};
  }
  float x0 = stroke_[0].x;
  float y0 = stroke_[0].y;
  float x1 = x0;
  float y1 = y0;
  for (const ImVec2& p : stroke_) {
    x0 = std::min(x0, p.x);
    y0 = std::min(y0, p.y);
    x1 = std::max(x1, p.x);
    y1 = std::max(y1, p.y);
  }
  return BBox{ImVec2(x0, y0), ImVec2(x1, y1)};
}

void FreehandShape::translate(ImVec2 delta) {
  for (ImVec2& p : stroke_) {
    p = p + delta;
  }
}

}  // namespace minidraw
