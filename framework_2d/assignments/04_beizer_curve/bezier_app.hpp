#pragma once

#include <vector>

#include <imgui.h>

#include "app.hpp"

namespace beziercurve {

class BezierApp : public framework2d::App {
 public:
  BezierApp();

 protected:
  void frame() override;

 private:
  void draw_controls();
  void draw_canvas();
  std::vector<ImVec2> sample_curve(int sample_count) const;
  bool pick_control_point(ImVec2 canvas_local, int* out_index) const;

  std::vector<ImVec2> control_points_;
  int dragging_idx_ = -1;
  int sample_count_ = 128;
  bool show_help_ = true;
};

}  // namespace beziercurve
