#include "warp_app.hpp"

#include <imgui.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <opencv2/imgproc.hpp>
#include <string>

#include "ImGuiFileDialog.h"
#include "generalized_barycentric.hpp"
#include "image_sampler.hpp"
#include "mesh_warp.hpp"
#include "opencv_backend.hpp"
#include "scanline_raster.hpp"
#include "triangulation_opencv.hpp"

namespace imagewarp {
namespace {

constexpr const char* kOpenDialog = "imagewarp.open";
constexpr const char* kFilters = ".png,.jpg,.jpeg,.bmp,.tga";

void checker_pattern(framework2d::Image& img, int cell) {
  const int w = img.width();
  const int h = img.height();
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      std::uint8_t* p = img.pixel(x, y);
      const bool dark = ((x / cell) + (y / cell)) % 2 == 0;
      const std::uint8_t v = dark ? 55 : 200;
      p[0] = p[1] = p[2] = v;
      if (img.channels() == 4) {
        p[3] = 255;
      }
    }
  }
}

void raster_triangle_image(const framework2d::Image& src,
                           framework2d::Image& dst, Vec2 o0, Vec2 o1, Vec2 o2,
                           Vec2 s0, Vec2 s1, Vec2 s2) {
  const int w = dst.width();
  const int h = dst.height();
  const int c = dst.channels();
  Triangle2D tri{o0, o1, o2};
  rasterize_triangle_scanline(tri, [&](int ix, int iy) {
    if (ix < 0 || iy < 0 || ix >= w || iy >= h) {
      return;
    }
    const Vec2 p{static_cast<float>(ix) + 0.5F, static_cast<float>(iy) + 0.5F};
    const Vec2 v0 = o1 - o0;
    const Vec2 v1 = o2 - o0;
    const Vec2 v2 = p - o0;
    const float d00 = dot(v0, v0);
    const float d01 = dot(v0, v1);
    const float d11 = dot(v1, v1);
    const float d20 = dot(v2, v0);
    const float d21 = dot(v2, v1);
    const float denom = d00 * d11 - d01 * d01;
    float bv = 0.0F;
    float bw = 0.0F;
    float bu = 0.0F;
    if (std::fabs(denom) < 1e-12F) {
      bu = bv = bw = 1.0F / 3.0F;
    } else {
      bv = (d11 * d20 - d01 * d21) / denom;
      bw = (d00 * d21 - d01 * d20) / denom;
      bu = 1.0F - bv - bw;
    }
    const Vec2 src_uv = s0 * bu + s1 * bv + s2 * bw;
    float rgba[4] = {};
    sample_bilinear(src, src_uv.x, src_uv.y, rgba);
    std::uint8_t* px = dst.pixel(ix, iy);
    px[0] = static_cast<std::uint8_t>(std::clamp(rgba[0], 0.0F, 255.0F));
    px[1] = static_cast<std::uint8_t>(std::clamp(rgba[1], 0.0F, 255.0F));
    px[2] = static_cast<std::uint8_t>(std::clamp(rgba[2], 0.0F, 255.0F));
    if (c >= 4) {
      px[3] = static_cast<std::uint8_t>(std::clamp(rgba[3], 0.0F, 255.0F));
    }
  });
}

}  // namespace

WarpApp::WarpApp()
    : framework2d::App("Image Warping (02)", 1400, 900),
      source_(framework2d::Image::solid(512, 512, 4, 40, 40, 60, 255)),
      result_(source_.clone()),
      view_src_(&source_),
      view_result_(&result_) {
  checker_pattern(source_, 32);
  result_ = source_.clone();
  const float m = 80.0F;
  const float w = static_cast<float>(source_.width());
  const float h = static_cast<float>(source_.height());
  cage_rest_ = {{m, m}, {w - m, m}, {w - m, h - m}, {m, h - m}};
  cage_curr_ = cage_rest_;
  mesh_.resize_grid(source_.width(), source_.height(), mesh_nx_, mesh_ny_);
}

void WarpApp::warp_scatter_cpu() {
  const int w = source_.width();
  const int h = source_.height();
  if (w <= 0 || h <= 0) {
    return;
  }
  idw_.fit(pairs_);
  rbf_.fit(pairs_);
  const auto t0 = std::chrono::steady_clock::now();
  result_ = framework2d::Image(w, h, source_.channels());
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const Vec2 dst{static_cast<float>(x) + 0.5F,
                     static_cast<float>(y) + 0.5F};
      const Vec2 s = warper_->backward(dst);
      float rgba[4] = {};
      sample_bilinear(source_, s.x, s.y, rgba);
      std::uint8_t* p = result_.pixel(x, y);
      p[0] = static_cast<std::uint8_t>(std::clamp(rgba[0], 0.0F, 255.0F));
      p[1] = static_cast<std::uint8_t>(std::clamp(rgba[1], 0.0F, 255.0F));
      p[2] = static_cast<std::uint8_t>(std::clamp(rgba[2], 0.0F, 255.0F));
      if (source_.channels() >= 4) {
        p[3] = static_cast<std::uint8_t>(std::clamp(rgba[3], 0.0F, 255.0F));
      }
    }
  }
  const auto t1 = std::chrono::steady_clock::now();
  last_ms_scatter_cpu_ =
      std::chrono::duration<double, std::milli>(t1 - t0).count();
}

void WarpApp::warp_scatter_remap() {
  idw_.fit(pairs_);
  rbf_.fit(pairs_);
  const auto t0 = std::chrono::steady_clock::now();
  warp_image_remap(source_, *warper_, &result_);
  const auto t1 = std::chrono::steady_clock::now();
  last_ms_remap_ = std::chrono::duration<double, std::milli>(t1 - t0).count();
}

void WarpApp::warp_mesh() {
  idw_.fit(pairs_);
  rbf_.fit(pairs_);
  mesh_.refresh_sources_from_warper(*warper_);
  const auto t0 = std::chrono::steady_clock::now();
  mesh_.rasterize_to_image(source_, result_);
  const auto t1 = std::chrono::steady_clock::now();
  last_ms_mesh_ = std::chrono::duration<double, std::milli>(t1 - t0).count();
}

Vec2 WarpApp::cage_map_rest_to_deformed(Vec2 rest_pt) const {
  std::vector<float> w;
  generalized_barycentric_weights(cage_rest_, rest_pt, cage_coord_, &w);
  Vec2 d{0.0F, 0.0F};
  for (std::size_t i = 0; i < cage_rest_.size(); ++i) {
    d += (cage_curr_[i] - cage_rest_[i]) * w[i];
  }
  return rest_pt + d;
}

void WarpApp::rebuild_cage_tris() {
  cage_tris_.clear();
  cage_tri_verts_rest_.clear();
  cage_tri_verts_out_.clear();
  if (cage_rest_.size() < 3) {
    return;
  }
  std::vector<Vec2> pts = cage_rest_;
  const int w = source_.width();
  const int h = source_.height();
  const int step = std::max(12, std::min(w, h) / 24);
  std::vector<cv::Point2f> poly;
  poly.reserve(cage_rest_.size());
  for (const Vec2& v : cage_rest_) {
    poly.emplace_back(v.x, v.y);
  }
  for (int y = step; y < h - step; y += step) {
    for (int x = step; x < w - step; x += step) {
      const Vec2 q{static_cast<float>(x) + 0.5F, static_cast<float>(y) + 0.5F};
      if (cv::pointPolygonTest(poly, cv::Point2f(q.x, q.y), false) >= 0.0) {
        pts.push_back(q);
      }
    }
  }
  if (use_feature_points_) {
    append_corner_features(source_, 80, &pts);
  }
  triangulate_subdiv2d(pts, 20.0F, cage_rest_, &cage_tris_,
                       &cage_tri_verts_rest_);
  cage_tri_verts_out_.resize(cage_tri_verts_rest_.size());
  const int nc = static_cast<int>(cage_rest_.size());
  for (std::size_t k = 0; k < cage_tri_verts_rest_.size(); ++k) {
    const Vec2 r = cage_tri_verts_rest_[k];
    if (static_cast<int>(k) < nc) {
      cage_tri_verts_out_[k] = cage_curr_[k];
    } else {
      cage_tri_verts_out_[k] = cage_map_rest_to_deformed(r);
    }
  }
  cage_tris_dirty_ = false;
}

void WarpApp::warp_cage_tris() {
  if (cage_tris_dirty_) {
    rebuild_cage_tris();
  }
  const int nc = static_cast<int>(cage_rest_.size());
  for (std::size_t k = 0; k < cage_tri_verts_out_.size(); ++k) {
    if (static_cast<int>(k) < nc) {
      cage_tri_verts_out_[k] = cage_curr_[k];
    } else {
      cage_tri_verts_out_[k] =
          cage_map_rest_to_deformed(cage_tri_verts_rest_[k]);
    }
  }
  const int w = source_.width();
  const int h = source_.height();
  result_ = framework2d::Image(w, h, source_.channels());
  std::memset(result_.data(), 0, result_.byte_size());
  const auto t0 = std::chrono::steady_clock::now();
  for (const TriangleIndex& t : cage_tris_) {
    const Vec2 s0 = cage_tri_verts_rest_[static_cast<std::size_t>(t.i0)];
    const Vec2 s1 = cage_tri_verts_rest_[static_cast<std::size_t>(t.i1)];
    const Vec2 s2 = cage_tri_verts_rest_[static_cast<std::size_t>(t.i2)];
    const Vec2 o0 = cage_tri_verts_out_[static_cast<std::size_t>(t.i0)];
    const Vec2 o1 = cage_tri_verts_out_[static_cast<std::size_t>(t.i1)];
    const Vec2 o2 = cage_tri_verts_out_[static_cast<std::size_t>(t.i2)];
    raster_triangle_image(source_, result_, o0, o1, o2, s0, s1, s2);
  }
  const auto t1 = std::chrono::steady_clock::now();
  last_ms_cage_ = std::chrono::duration<double, std::milli>(t1 - t0).count();
}

void WarpApp::draw_sidebar() {
  ImGui::Begin("Controls");
  if (ImGui::Button("Open image...")) {
    IGFD::FileDialogConfig config;
    ImGuiFileDialog::Instance()->OpenDialog(kOpenDialog, "Open image", kFilters,
                                            config);
  }
  if (ImGuiFileDialog::Instance()->Display(kOpenDialog)) {
    if (ImGuiFileDialog::Instance()->IsOk()) {
      const auto sel = ImGuiFileDialog::Instance()->GetSelection();
      if (!sel.empty()) {
        const std::string path = sel.begin()->second;
        try {
          source_ = framework2d::Image::load(path, 4);
          result_ = source_.clone();
          view_src_.set_source(&source_);
          view_result_.set_source(&result_);
          pairs_.clear();
          const float m =
              40.0F + std::min(60.0F, static_cast<float>(std::min(
                                          source_.width(), source_.height())) *
                                          0.05F);
          const float wf = static_cast<float>(source_.width());
          const float hf = static_cast<float>(source_.height());
          cage_rest_ = {{m, m}, {wf - m, m}, {wf - m, hf - m}, {m, hf - m}};
          cage_curr_ = cage_rest_;
          mesh_.resize_grid(source_.width(), source_.height(), mesh_nx_,
                            mesh_ny_);
          cage_tris_dirty_ = true;
          load_error_.clear();
        } catch (const std::exception& e) {
          load_error_ = e.what();
        }
      }
    }
    ImGuiFileDialog::Instance()->Close();
  }
  if (!load_error_.empty()) {
    ImGui::TextColored(ImVec4(1, 0.35F, 0.35F, 1), "Load error: %s",
                       load_error_.c_str());
  }

  const char* modes[] = {"Scatter (pairs)", "Mesh (grid)",
                         "Cage (barycentric)"};
  int mi = static_cast<int>(mode_);
  if (ImGui::Combo("Mode", &mi, modes, 3)) {
    mode_ = static_cast<WorkMode>(mi);
  }
  if (mode_ == WorkMode::kScatter || mode_ == WorkMode::kMesh) {
    ImGui::TextWrapped(
        "Canvas Edit strip: left-drag orange dest handle (or click empty to "
        "add a pair). Right-click near a dest handle to remove that pair. "
        "Clear pairs removes all.");
  }

  const char* wnames[] = {"IDW", "RBF (TPS)"};
  int wi = (warper_ == &rbf_) ? 1 : 0;
  if (ImGui::Combo("Warper", &wi, wnames, 2)) {
    warper_ =
        (wi == 1) ? static_cast<IWarper*>(&rbf_) : static_cast<IWarper*>(&idw_);
  }
  if (warper_ == &idw_) {
    float p = idw_.power();
    float e = idw_.epsilon();
    if (ImGui::SliderFloat("IDW power", &p, 0.5F, 6.0F)) {
      idw_.set_power(p);
    }
    if (ImGui::SliderFloat("IDW epsilon", &e, 1e-8F, 1e-2F, "%.2e")) {
      idw_.set_epsilon(e);
    }
  }

  if (ImGui::SliderInt("Mesh cells X", &mesh_nx_, 2, 64)) {
    mesh_.resize_grid(source_.width(), source_.height(), mesh_nx_, mesh_ny_);
  }
  if (ImGui::SliderInt("Mesh cells Y", &mesh_ny_, 2, 64)) {
    mesh_.resize_grid(source_.width(), source_.height(), mesh_nx_, mesh_ny_);
  }
  ImGui::Checkbox("Use OpenCV remap (scatter)", &use_remap_);
  ImGui::Checkbox("Feature points in cage mesh", &use_feature_points_);

  const char* bnames[] = {"Wachspress", "Mean value",
                          "Discrete harmonic (fan)"};
  int bi = static_cast<int>(cage_coord_);
  if (ImGui::Combo("Cage coords", &bi, bnames, 3)) {
    cage_coord_ = static_cast<BarycentricKind>(bi);
    cage_tris_dirty_ = true;
  }

  if (ImGui::Button("Add control pair (center)")) {
    const float cx = static_cast<float>(source_.width()) * 0.5F;
    const float cy = static_cast<float>(source_.height()) * 0.5F;
    pairs_.push_back(ControlPair{{cx, cy}, {cx, cy}});
    cage_tris_dirty_ = true;
  }
  if (ImGui::Button("Clear pairs")) {
    pairs_.clear();
    cage_tris_dirty_ = true;
  }

  ImGui::Separator();
  if (ImGui::Button("Warp scatter (CPU)")) {
    warp_scatter_cpu();
  }
  if (ImGui::Button("Warp scatter (OpenCV remap)")) {
    warp_scatter_remap();
  }
  if (ImGui::Button("Refresh mesh + warp mesh")) {
    mesh_.resize_grid(source_.width(), source_.height(), mesh_nx_, mesh_ny_);
    warp_mesh();
  }
  if (ImGui::Button("Rebuild cage tris")) {
    cage_tris_dirty_ = true;
    rebuild_cage_tris();
  }
  if (ImGui::Button("Warp cage (tris)")) {
    warp_cage_tris();
  }

  ImGui::Text("Timing: scatter CPU %.1f ms", last_ms_scatter_cpu_);
  ImGui::Text("Timing: remap %.1f ms", last_ms_remap_);
  ImGui::Text("Timing: mesh %.1f ms", last_ms_mesh_);
  ImGui::Text("Timing: cage %.1f ms", last_ms_cage_);
  ImGui::End();
}

void WarpApp::draw_canvas() {
  ImGui::Begin("Canvas");
  const ImVec2 avail = ImGui::GetContentRegionAvail();
  const float sw = static_cast<float>(source_.width());
  const float sh = static_cast<float>(source_.height());
  const float scale =
      std::min(avail.x / (sw * 2.0F + 16.0F), avail.y / (sh + 4.0F));
  const ImVec2 img_size(sw * scale, sh * scale);

  auto draw_image_interactive = [&](const char* child_id, framework2d::Image&,
                                    framework2d::ImageView& view,
                                    bool edit_pairs, bool edit_cage) {
    ImGui::BeginChild(child_id, ImVec2(img_size.x + 8.0F, img_size.y + 40.0F),
                      true);
    const std::string btn = std::string("iv##") + child_id;
    ImGui::InvisibleButton(btn.c_str(), img_size);
    const bool hovered = ImGui::IsItemHovered();
    const ImVec2 p0 = ImGui::GetItemRectMin();
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const float lx = (mouse.x - p0.x) / scale;
    const float ly = (mouse.y - p0.y) / scale;
    const Vec2 img_pt{lx, ly};
    constexpr float kPairPickRadiusSq = 400.0F;

    if (edit_pairs && hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      if (drag_pair_index_ < 0) {
        float best = 1e12F;
        int best_i = -1;
        for (int i = 0; i < static_cast<int>(pairs_.size()); ++i) {
          const float d =
              dist_sq(img_pt, pairs_[static_cast<std::size_t>(i)].dest);
          if (d < best) {
            best = d;
            best_i = i;
          }
        }
        if (best_i >= 0 && best < kPairPickRadiusSq) {
          drag_pair_index_ = best_i;
        } else {
          pairs_.push_back(ControlPair{img_pt, img_pt});
          drag_pair_index_ = static_cast<int>(pairs_.size()) - 1;
        }
      }
    }
    if (edit_pairs && hovered &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
      float best = 1e12F;
      int best_i = -1;
      for (int i = 0; i < static_cast<int>(pairs_.size()); ++i) {
        const float d =
            dist_sq(img_pt, pairs_[static_cast<std::size_t>(i)].dest);
        if (d < best) {
          best = d;
          best_i = i;
        }
      }
      if (best_i >= 0 && best < kPairPickRadiusSq) {
        pairs_.erase(pairs_.begin() + best_i);
        cage_tris_dirty_ = true;
        if (drag_pair_index_ == best_i) {
          drag_pair_index_ = -1;
        } else if (drag_pair_index_ > best_i) {
          --drag_pair_index_;
        }
      }
    }
    if (edit_pairs && drag_pair_index_ >= 0 &&
        ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
      pairs_[static_cast<std::size_t>(drag_pair_index_)].dest = img_pt;
    }
    if (edit_pairs && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
      drag_pair_index_ = -1;
    }

    if (edit_cage && hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      float best = 1e12F;
      int bi = -1;
      for (int i = 0; i < static_cast<int>(cage_curr_.size()); ++i) {
        const float d =
            dist_sq(img_pt, cage_curr_[static_cast<std::size_t>(i)]);
        if (d < best) {
          best = d;
          bi = i;
        }
      }
      if (bi >= 0 && best < 500.0F) {
        drag_cage_vertex_ = bi;
      }
    }
    if (edit_cage && drag_cage_vertex_ >= 0 &&
        ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
      cage_curr_[static_cast<std::size_t>(drag_cage_vertex_)] = img_pt;
      cage_tris_dirty_ = true;
    }
    if (edit_cage && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
      drag_cage_vertex_ = -1;
    }

    view.upload();
    ImGui::SetCursorScreenPos(p0);
    view.draw_imgui(img_size);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (edit_pairs) {
      for (const auto& cp : pairs_) {
        const ImVec2 a(p0.x + cp.source.x * scale, p0.y + cp.source.y * scale);
        const ImVec2 b(p0.x + cp.dest.x * scale, p0.y + cp.dest.y * scale);
        dl->AddCircleFilled(a, 4.0F, IM_COL32(0, 200, 0, 255));
        dl->AddCircleFilled(b, 4.0F, IM_COL32(255, 120, 0, 255));
        dl->AddLine(a, b, IM_COL32(200, 200, 255, 200), 1.5F);
      }
    }
    if (edit_cage) {
      for (std::size_t i = 0; i < cage_curr_.size(); ++i) {
        const Vec2& q = cage_curr_[i];
        const ImVec2 c(p0.x + q.x * scale, p0.y + q.y * scale);
        dl->AddCircleFilled(c, 5.0F, IM_COL32(255, 50, 200, 255));
        const std::size_t j = (i + 1) % cage_curr_.size();
        const Vec2& q2 = cage_curr_[j];
        dl->AddLine(c, ImVec2(p0.x + q2.x * scale, p0.y + q2.y * scale),
                    IM_COL32(255, 200, 255, 180), 2.0F);
      }
    }
    ImGui::EndChild();
  };

  ImGui::TextUnformatted("Source");
  // Do not enable pair editing on "src": scatter mode also opens "edit" below,
  // and both would share drag_pair_index_ / mouse mapping — the second pass
  // would overwrite dest using the wrong child rect origin ("flying" handle).
  draw_image_interactive("src", source_, view_src_, false, false);
  ImGui::SameLine();
  ImGui::TextUnformatted("Result");
  draw_image_interactive("dst", result_, view_result_, false, false);

  ImGui::TextUnformatted(
      "Edit strip: Scatter / Mesh = control pairs; Cage = pink polygon");
  if (mode_ == WorkMode::kScatter || mode_ == WorkMode::kMesh) {
    draw_image_interactive("edit", source_, view_src_, true, false);
  } else if (mode_ == WorkMode::kCage) {
    draw_image_interactive("cage_edit", source_, view_src_, false, true);
  }

  ImGui::End();
}

void WarpApp::frame() {
  draw_sidebar();
  draw_canvas();
}

}  // namespace imagewarp
