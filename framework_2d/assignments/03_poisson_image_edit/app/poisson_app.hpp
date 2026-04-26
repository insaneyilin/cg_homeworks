#pragma once

#include <string>
#include <utility>
#include <vector>

#include "app.hpp"
#include "image.hpp"
#include "image_view.hpp"

namespace poissonedit {

class PoissonApp : public framework2d::App {
 public:
  PoissonApp();

  void apply_poisson();

 protected:
  void frame() override;

 private:
  void draw_sidebar();
  void draw_canvas();
  void default_checker(framework2d::Image& img) const;
  void clamp_params();
  void default_polygon_triangle();

  framework2d::Image source_;
  framework2d::Image dest_;
  framework2d::Image result_;
  framework2d::ImageView view_src_{&source_};
  framework2d::ImageView view_result_{&result_};

  int src_r_x_ = 0;
  int src_r_y_ = 0;
  int dst_r_x_ = 64;
  int dst_r_y_ = 64;
  int rect_w_ = 128;
  int rect_h_ = 128;

  int gradient_mode_ui_ = 0;  // 0 Importing, 1 Mixing
  int domain_mode_ui_ = 0;    // 0 Rectangle, 1 Polygon
  // Polygon vertices in **source** image pixel coordinates (polygon mode).
  std::vector<std::pair<int, int>> poly_vertices_src_;

  bool auto_solve_ = true;
  bool dragging_dst_ = false;
  float drag_start_img_x_ = 0.0F;
  float drag_start_img_y_ = 0.0F;
  int drag_start_dst_x_ = 0;
  int drag_start_dst_y_ = 0;

  std::string load_error_;
  std::string last_solve_error_;
  double last_solve_ms_ = 0.0;
};

}  // namespace poissonedit
