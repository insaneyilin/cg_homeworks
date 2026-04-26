#pragma once

#include <imgui.h>

namespace minidraw {

// Axis-aligned bounds in canvas space (public API avoids imgui_internal
// ImRect).
struct BBox {
  ImVec2 min{};
  ImVec2 max{};
  bool contains(ImVec2 p) const {
    return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y;
  }
};

// Stroke / fill appearance shared by all primitives.
struct Style {
  ImU32 stroke = IM_COL32(255, 255, 255, 255);
  ImU32 fill = IM_COL32(80, 120, 200, 160);
  float thickness = 2.0F;
  bool filled = false;
};

// Abstract primitive in canvas-local coordinates (origin = top-left of canvas).
class Shape {
 public:
  virtual ~Shape() = default;

  virtual void draw(ImDrawList* draw_list, ImVec2 canvas_origin) const = 0;
  virtual bool hit_test(ImVec2 point_canvas) const = 0;
  virtual BBox bounds() const = 0;
  virtual void translate(ImVec2 delta) = 0;

  Style& style() { return style_; }
  const Style& style() const { return style_; }

  void set_selected(bool value) { selected_ = value; }
  bool selected() const { return selected_; }

 protected:
  Style style_;
  bool selected_ = false;
};

}  // namespace minidraw
