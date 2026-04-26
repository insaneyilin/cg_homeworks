#pragma once

#include <memory>
#include <vector>

#include "app.hpp"
#include "shapes.hpp"

namespace minidraw {

// MiniDraw: vector primitives on an ImGui canvas using framework2d::App.
class MinidrawApp final : public framework2d::App {
 public:
  MinidrawApp();

  void frame() override;

 private:
  enum class Tool { kSelect, kLine, kRectangle, kEllipse, kPolygon, kFreehand };

  void draw_sidebar();
  void draw_canvas_panel();

  void clear_build_state();
  void deselect();
  void select_shape(int index);
  void delete_selected();
  void push_style_to_selected();

  int top_hit_shape(ImVec2 canvas_local) const;
  // Returns true if a handle on shapes_[shape_index] was hit; handle id is
  // shape-specific (endpoint / corner / vertex index).
  bool pick_handle_on_shape(ImVec2 canvas_local, int shape_index,
                            int& handle_id_out) const;
  void update_handle(int shape_index, int handle_id, ImVec2 canvas_local);

  std::vector<std::unique_ptr<Shape>> shapes_;
  Tool tool_ = Tool::kSelect;

  int selected_ = -1;

  enum class DragMode {
    kNone,
    kTranslate,
    kHandle,
  };
  DragMode drag_mode_ = DragMode::kNone;
  int drag_handle_id_ = 0;
  ImVec2 last_canvas_local_;

  ImVec2 anchor_{0, 0};
  std::vector<ImVec2> polygon_pts_;
  std::vector<ImVec2> freehand_pts_;
  bool freehand_active_ = false;
  bool line_dragging_ = false;
  bool box_dragging_ = false;

  ImVec4 stroke_ui_{1, 1, 1, 1};
  ImVec4 fill_ui_{0.3F, 0.45F, 0.75F, 0.55F};
  float thickness_ui_ = 2.0F;
  bool filled_ui_ = false;
};

}  // namespace minidraw
