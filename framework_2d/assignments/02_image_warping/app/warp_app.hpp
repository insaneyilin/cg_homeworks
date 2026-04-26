#pragma once

#include <memory>
#include <vector>

#include "app.hpp"
#include "control_pair.hpp"
#include "generalized_barycentric.hpp"
#include "idw_warper.hpp"
#include "image.hpp"
#include "image_view.hpp"
#include "mesh_warp.hpp"
#include "rbf_warper.hpp"
#include "triangulation_opencv.hpp"
#include "vec2.hpp"

namespace imagewarp {

enum class WorkMode { kScatter, kMesh, kCage };

class WarpApp final : public framework2d::App {
 public:
  WarpApp();
  void frame() override;

 private:
  void draw_sidebar();
  void draw_canvas();
  void warp_scatter_cpu();
  void warp_scatter_remap();
  void warp_mesh();
  void rebuild_cage_tris();
  void warp_cage_tris();
  Vec2 cage_map_rest_to_deformed(Vec2 rest_pt) const;

  framework2d::Image source_;
  framework2d::Image result_;
  framework2d::ImageView view_src_;
  framework2d::ImageView view_result_;

  IdwWarper idw_;
  RbfWarper rbf_;
  IWarper* warper_ = &idw_;

  std::vector<ControlPair> pairs_;
  MeshWarp mesh_;
  int mesh_nx_ = 12;
  int mesh_ny_ = 12;
  bool use_remap_ = true;
  bool use_feature_points_ = false;

  WorkMode mode_ = WorkMode::kScatter;
  BarycentricKind cage_coord_ = BarycentricKind::kMeanValue;

  std::vector<Vec2> cage_rest_;
  std::vector<Vec2> cage_curr_;
  std::vector<Vec2> cage_tri_verts_rest_;
  std::vector<Vec2> cage_tri_verts_out_;
  std::vector<TriangleIndex> cage_tris_;
  bool cage_tris_dirty_ = true;

  int drag_pair_index_ = -1;
  int drag_cage_vertex_ = -1;

  std::string load_error_;
  double last_ms_scatter_cpu_ = 0.0;
  double last_ms_mesh_ = 0.0;
  double last_ms_remap_ = 0.0;
  double last_ms_cage_ = 0.0;
};

}  // namespace imagewarp
