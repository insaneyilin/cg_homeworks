#pragma once

#include <vector>

#include "shape.hpp"

namespace minidraw {

class Line final : public Shape {
 public:
  Line(ImVec2 a, ImVec2 b) : a_(a), b_(b) {}

  void draw(ImDrawList* draw_list, ImVec2 canvas_origin) const override;
  bool hit_test(ImVec2 point_canvas) const override;
  BBox bounds() const override;
  void translate(ImVec2 delta) override;

  ImVec2 endpoint(int i) const { return i == 0 ? a_ : b_; }
  void set_endpoint(int i, ImVec2 p);

 private:
  ImVec2 a_;
  ImVec2 b_;
};

// Axis-aligned rectangle (min/max corners).
class RectShape final : public Shape {
 public:
  RectShape(ImVec2 corner0, ImVec2 corner1);

  void draw(ImDrawList* draw_list, ImVec2 canvas_origin) const override;
  bool hit_test(ImVec2 point_canvas) const override;
  BBox bounds() const override;
  void translate(ImVec2 delta) override;

  ImVec2 corner(int i) const;  // 0..3 CCW from min
  void set_corner(int i, ImVec2 p);

 private:
  void normalize_();
  ImVec2 min_;
  ImVec2 max_;
};

// Axis-aligned ellipse inscribed in the same min/max box as RectShape.
class EllipseShape final : public Shape {
 public:
  EllipseShape(ImVec2 corner0, ImVec2 corner1);

  void draw(ImDrawList* draw_list, ImVec2 canvas_origin) const override;
  bool hit_test(ImVec2 point_canvas) const override;
  BBox bounds() const override;
  void translate(ImVec2 delta) override;

  ImVec2 corner(int i) const;
  void set_corner(int i, ImVec2 p);

 private:
  void normalize_();
  ImVec2 min_;
  ImVec2 max_;
};

class PolygonShape final : public Shape {
 public:
  explicit PolygonShape(std::vector<ImVec2> points);

  void draw(ImDrawList* draw_list, ImVec2 canvas_origin) const override;
  bool hit_test(ImVec2 point_canvas) const override;
  BBox bounds() const override;
  void translate(ImVec2 delta) override;

  const std::vector<ImVec2>& points() const { return points_; }
  std::vector<ImVec2>& points() { return points_; }
  void set_point(std::size_t index, ImVec2 p);

 private:
  std::vector<ImVec2> points_;
};

class FreehandShape final : public Shape {
 public:
  explicit FreehandShape(std::vector<ImVec2> stroke);

  void draw(ImDrawList* draw_list, ImVec2 canvas_origin) const override;
  bool hit_test(ImVec2 point_canvas) const override;
  BBox bounds() const override;
  void translate(ImVec2 delta) override;

 private:
  std::vector<ImVec2> stroke_;
};

}  // namespace minidraw
