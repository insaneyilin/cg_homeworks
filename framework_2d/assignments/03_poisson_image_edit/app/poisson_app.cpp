#include "poisson_app.hpp"

#include <ImGuiFileDialog.h>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "poisson_solve.hpp"

namespace poissonedit {
namespace {

constexpr const char* kOpenSrc = "poisson03.open_source";
constexpr const char* kOpenDst = "poisson03.open_dest";
constexpr const char* kFilters = ".png,.jpg,.jpeg,.bmp,.tga";

void bbox_polygon(const std::vector<std::pair<int, int>>& poly, int* min_x,
                  int* min_y, int* max_x, int* max_y) {
  *min_x = *min_y = 1 << 30;
  *max_x = *max_y = -(1 << 30);
  for (const auto& p : poly) {
    *min_x = std::min(*min_x, p.first);
    *min_y = std::min(*min_y, p.second);
    *max_x = std::max(*max_x, p.first);
    *max_y = std::max(*max_y, p.second);
  }
}

void dest_polygon_from_src(const std::vector<std::pair<int, int>>& poly_src,
                           int dst_origin_x, int dst_origin_y,
                           std::vector<std::pair<int, int>>* out_dest) {
  out_dest->clear();
  if (poly_src.size() < 3U) {
    return;
  }
  int min_sx = 0;
  int min_sy = 0;
  int max_sx = 0;
  int max_sy = 0;
  bbox_polygon(poly_src, &min_sx, &min_sy, &max_sx, &max_sy);
  for (const auto& v : poly_src) {
    out_dest->push_back(
        {v.first - min_sx + dst_origin_x, v.second - min_sy + dst_origin_y});
  }
}

}  // namespace

PoissonApp::PoissonApp()
    : framework2d::App("Poisson Image Editing (03)", 1400, 900) {
  default_checker(source_);
  default_checker(dest_);
  result_ = dest_.clone();
  view_src_.set_source(&source_);
  view_result_.set_source(&result_);
  default_polygon_triangle();
  clamp_params();
  apply_poisson();
}

void PoissonApp::default_polygon_triangle() {
  const int cx = source_.width() / 2;
  const int cy = source_.height() / 2;
  const int r = std::max(24, std::min(source_.width(), source_.height()) / 6);
  poly_vertices_src_ = {
      {cx - r, cy + r / 2}, {cx + r, cy + r / 2}, {cx, cy - r}};
}

void PoissonApp::default_checker(framework2d::Image& img) const {
  const int w = 512;
  const int h = 512;
  const int c = 4;
  img = framework2d::Image(w, h, c);
  const int cell = 32;
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      std::uint8_t* p = img.pixel(x, y);
      const bool dark = ((x / cell) + (y / cell)) % 2 == 0;
      const std::uint8_t v = dark ? 45 : 210;
      p[0] = p[1] = p[2] = v;
      p[3] = 255;
    }
  }
}

void PoissonApp::clamp_params() {
  const int sw = source_.width();
  const int sh = source_.height();
  const int dw = dest_.width();
  const int dh = dest_.height();
  if (domain_mode_ui_ == 1) {
    for (auto& p : poly_vertices_src_) {
      p.first = std::clamp(p.first, 0, std::max(0, sw - 1));
      p.second = std::clamp(p.second, 0, std::max(0, sh - 1));
    }
    if (poly_vertices_src_.size() >= 3U) {
      int min_sx = 0;
      int min_sy = 0;
      int max_sx = 0;
      int max_sy = 0;
      bbox_polygon(poly_vertices_src_, &min_sx, &min_sy, &max_sx, &max_sy);
      const int bw = max_sx - min_sx + 1;
      const int bh = max_sy - min_sy + 1;
      dst_r_x_ = std::clamp(dst_r_x_, 0, std::max(0, dw - bw));
      dst_r_y_ = std::clamp(dst_r_y_, 0, std::max(0, dh - bh));
    }
    return;
  }
  rect_w_ = std::max(3, std::min(rect_w_, std::min(sw, dw)));
  rect_h_ = std::max(3, std::min(rect_h_, std::min(sh, dh)));
  src_r_x_ = std::clamp(src_r_x_, 0, std::max(0, sw - rect_w_));
  src_r_y_ = std::clamp(src_r_y_, 0, std::max(0, sh - rect_h_));
  dst_r_x_ = std::clamp(dst_r_x_, 0, std::max(0, dw - rect_w_));
  dst_r_y_ = std::clamp(dst_r_y_, 0, std::max(0, dh - rect_h_));
}

void PoissonApp::apply_poisson() {
  clamp_params();
  last_solve_error_.clear();
  if (domain_mode_ui_ == 1 && poly_vertices_src_.size() < 3U) {
    result_ = dest_.clone();
    view_result_.set_source(&result_);
    return;
  }
  PoissonOptions opts;
  opts.gradient = (gradient_mode_ui_ == 1)
                      ? PoissonOptions::GradientMode::kMixing
                      : PoissonOptions::GradientMode::kImporting;
  opts.domain = (domain_mode_ui_ == 1) ? PoissonOptions::DomainMode::kPolygon
                                       : PoissonOptions::DomainMode::kRect;
  opts.polygon_dest_px.clear();
  int src_x = src_r_x_;
  int src_y = src_r_y_;
  if (domain_mode_ui_ == 1 && poly_vertices_src_.size() >= 3U) {
    dest_polygon_from_src(poly_vertices_src_, dst_r_x_, dst_r_y_,
                          &opts.polygon_dest_px);
    int min_sx = 0;
    int min_sy = 0;
    int max_sx = 0;
    int max_sy = 0;
    bbox_polygon(poly_vertices_src_, &min_sx, &min_sy, &max_sx, &max_sy);
    src_x = min_sx;
    src_y = min_sy;
  }
  if (!poisson_seamless_clone(source_, dest_, src_x, src_y, dst_r_x_, dst_r_y_,
                              rect_w_, rect_h_, opts, result_,
                              &last_solve_error_, &last_solve_ms_)) {
    if (last_solve_error_.empty()) {
      last_solve_error_ = "Poisson solve failed.";
    }
    result_ = dest_.clone();
  }
  view_result_.set_source(&result_);
}

void PoissonApp::draw_sidebar() {
  ImGui::Begin("Controls");
  if (ImGui::Button("Open source image...")) {
    IGFD::FileDialogConfig config;
    ImGuiFileDialog::Instance()->OpenDialog(kOpenSrc, "Open source", kFilters,
                                            config);
  }
  if (ImGui::Button("Open target image...")) {
    IGFD::FileDialogConfig config;
    ImGuiFileDialog::Instance()->OpenDialog(kOpenDst, "Open target", kFilters,
                                            config);
  }
  if (ImGuiFileDialog::Instance()->Display(kOpenSrc)) {
    if (ImGuiFileDialog::Instance()->IsOk()) {
      const auto sel = ImGuiFileDialog::Instance()->GetSelection();
      if (!sel.empty()) {
        const std::string path = sel.begin()->second;
        try {
          source_ = framework2d::Image::load(path, 4);
          load_error_.clear();
          default_polygon_triangle();
          clamp_params();
          if (auto_solve_) {
            apply_poisson();
          }
        } catch (const std::exception& e) {
          load_error_ = e.what();
        }
      }
    }
    ImGuiFileDialog::Instance()->Close();
  }
  if (ImGuiFileDialog::Instance()->Display(kOpenDst)) {
    if (ImGuiFileDialog::Instance()->IsOk()) {
      const auto sel = ImGuiFileDialog::Instance()->GetSelection();
      if (!sel.empty()) {
        const std::string path = sel.begin()->second;
        try {
          dest_ = framework2d::Image::load(path, 4);
          load_error_.clear();
          default_polygon_triangle();
          clamp_params();
          if (auto_solve_) {
            apply_poisson();
          }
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
  if (!last_solve_error_.empty()) {
    ImGui::TextColored(ImVec4(1, 0.55F, 0.2F, 1), "Solve: %s",
                       last_solve_error_.c_str());
  }

  const char* grad_labels[] = {"Importing gradients", "Mixing gradients"};
  if (ImGui::Combo("Gradient mode", &gradient_mode_ui_, grad_labels, 2)) {
    if (auto_solve_) {
      apply_poisson();
    }
  }
  const char* dom_labels[] = {"Rectangle",
                              "Polygon (edit source, drag target)"};
  const int prev_dom = domain_mode_ui_;
  if (ImGui::Combo("Domain", &domain_mode_ui_, dom_labels, 2)) {
    if (domain_mode_ui_ == 1 && prev_dom == 0) {
      default_polygon_triangle();
    }
    clamp_params();
    if (auto_solve_) {
      apply_poisson();
    }
  }
  if (domain_mode_ui_ == 1) {
    ImGui::TextWrapped(
        "Polygon lives in **source** image space: add/remove vertices on the "
        "left. The same shape is pasted on the target; use sliders or **drag "
        "on the result** to translate only.");
    if (ImGui::Button("Clear polygon vertices")) {
      poly_vertices_src_.clear();
      if (auto_solve_) {
        apply_poisson();
      }
    }
    ImGui::Text("Vertices: %zu", poly_vertices_src_.size());
    if (poly_vertices_src_.size() >= 3U) {
      int min_x = 0;
      int min_y = 0;
      int max_x = 0;
      int max_y = 0;
      bbox_polygon(poly_vertices_src_, &min_x, &min_y, &max_x, &max_y);
      ImGui::Text("Source bbox: %d x %d (min %d,%d)", max_x - min_x + 1,
                  max_y - min_y + 1, min_x, min_y);
    }
  } else {
    ImGui::Text(
        "Rectangle: discrete Poisson with Dirichlet boundary = target.");
  }

  const int max_sx = std::max(0, source_.width() - rect_w_);
  const int max_sy = std::max(0, source_.height() - rect_h_);
  const int max_dx = std::max(0, dest_.width() - rect_w_);
  const int max_dy = std::max(0, dest_.height() - rect_h_);
  if (domain_mode_ui_ == 0) {
    if (ImGui::SliderInt("rect W", &rect_w_, 3,
                         std::min(512, source_.width())) ||
        ImGui::SliderInt("rect H", &rect_h_, 3,
                         std::min(512, source_.height())) ||
        ImGui::SliderInt("source rect X", &src_r_x_, 0, max_sx) ||
        ImGui::SliderInt("source rect Y", &src_r_y_, 0, max_sy) ||
        ImGui::SliderInt("target rect X", &dst_r_x_, 0, max_dx) ||
        ImGui::SliderInt("target rect Y", &dst_r_y_, 0, max_dy)) {
      clamp_params();
      if (auto_solve_) {
        apply_poisson();
      }
    }
  } else {
    if (poly_vertices_src_.size() >= 3U) {
      int min_sx = 0;
      int min_sy = 0;
      int max_sx = 0;
      int max_sy = 0;
      bbox_polygon(poly_vertices_src_, &min_sx, &min_sy, &max_sx, &max_sy);
      const int bw = max_sx - min_sx + 1;
      const int bh = max_sy - min_sy + 1;
      const int max_dx = std::max(0, dest_.width() - bw);
      const int max_dy = std::max(0, dest_.height() - bh);
      if (ImGui::SliderInt("Paste origin X (target)", &dst_r_x_, 0, max_dx) ||
          ImGui::SliderInt("Paste origin Y (target)", &dst_r_y_, 0, max_dy)) {
        clamp_params();
        if (auto_solve_) {
          apply_poisson();
        }
      }
    } else {
      ImGui::TextUnformatted(
          "Add at least 3 vertices on the source image to enable paste "
          "translation sliders.");
    }
  }
  if (ImGui::Checkbox("Auto re-solve on change", &auto_solve_) && auto_solve_) {
    apply_poisson();
  }
  if (ImGui::Button("Run Poisson (manual)")) {
    apply_poisson();
  }
  ImGui::Text("Last solve time: %.2f ms", last_solve_ms_);
  if (domain_mode_ui_ == 0) {
    ImGui::Text("Drag the green rect on the result image to move the paste.");
  } else {
    ImGui::Text(
        "Drag near the cyan paste on the **result** image to translate.");
  }
  ImGui::End();
}

void PoissonApp::draw_canvas() {
  ImGui::Begin("Canvas");
  const ImVec2 avail = ImGui::GetContentRegionAvail();
  const float sw = static_cast<float>(source_.width());
  const float sh = static_cast<float>(source_.height());
  const float drw = static_cast<float>(result_.width());
  const float drh = static_cast<float>(result_.height());
  const float max_w = std::max(sw, drw);
  const float max_h = std::max(sh, drh);
  const float scale = std::min((avail.x - 24.0F) / (2.0F * max_w + 16.0F),
                               avail.y / (max_h + 4.0F));

  const ImVec2 left_size(sw * scale, sh * scale);
  const ImVec2 right_size(drw * scale, drh * scale);
  const float h_panel = std::max(left_size.y, right_size.y) + 40.0F;
  const float w_left = left_size.x + 8.0F;
  const float w_right = right_size.x + 8.0F;

  {
    ImGui::BeginChild("ch_src", ImVec2(w_left, h_panel), true);
    if (domain_mode_ui_ == 0) {
      ImGui::Text("Source (rect region)");
    } else {
      ImGui::Text("Source (polygon — L: add, R: remove last)");
    }
    const std::string btn = "iv##src";
    ImGui::InvisibleButton(btn.c_str(), left_size);
    const ImVec2 p0 = ImGui::GetItemRectMin();
    const bool hovered_src = ImGui::IsItemHovered();
    if (domain_mode_ui_ == 1 && hovered_src &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      const ImVec2 m = ImGui::GetIO().MousePos;
      const float mx = (m.x - p0.x) / scale;
      const float my = (m.y - p0.y) / scale;
      if (mx >= 0.0F && my >= 0.0F && mx < sw && my < sh) {
        poly_vertices_src_.push_back({static_cast<int>(std::floor(mx)),
                                      static_cast<int>(std::floor(my))});
        clamp_params();
        if (auto_solve_) {
          apply_poisson();
        }
      }
    }
    if (domain_mode_ui_ == 1 && hovered_src &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
      if (!poly_vertices_src_.empty()) {
        poly_vertices_src_.pop_back();
        clamp_params();
        if (auto_solve_) {
          apply_poisson();
        }
      }
    }
    view_src_.upload();
    ImGui::SetCursorScreenPos(p0);
    view_src_.draw_imgui(left_size);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 col = ImGui::GetColorU32(ImVec4(1, 0.9F, 0, 1));
    int disp_rw = rect_w_;
    int disp_rh = rect_h_;
    float rect_orig_x = static_cast<float>(src_r_x_);
    float rect_orig_y = static_cast<float>(src_r_y_);
    if (domain_mode_ui_ == 1 && poly_vertices_src_.size() >= 3U) {
      int min_x = 0;
      int min_y = 0;
      int max_x = 0;
      int max_y = 0;
      bbox_polygon(poly_vertices_src_, &min_x, &min_y, &max_x, &max_y);
      disp_rw = max_x - min_x + 1;
      disp_rh = max_y - min_y + 1;
      rect_orig_x = static_cast<float>(min_x);
      rect_orig_y = static_cast<float>(min_y);
    }
    const float x0 = p0.x + rect_orig_x * scale;
    const float y0 = p0.y + rect_orig_y * scale;
    dl->AddRect(ImVec2(x0, y0),
                ImVec2(x0 + static_cast<float>(disp_rw) * scale,
                       y0 + static_cast<float>(disp_rh) * scale),
                col, 0.0F, 0, 2.0F);
    if (domain_mode_ui_ == 1 && poly_vertices_src_.size() >= 2U) {
      const ImU32 colp = ImGui::GetColorU32(ImVec4(0.3F, 0.85F, 1.0F, 1));
      const int nv = static_cast<int>(poly_vertices_src_.size());
      for (int i = 0; i < nv; ++i) {
        const int j = (i + 1) % nv;
        if (poly_vertices_src_.size() < 3U && j == 0) {
          break;
        }
        const auto& pa = poly_vertices_src_[static_cast<std::size_t>(i)];
        const auto& pb = poly_vertices_src_[static_cast<std::size_t>(j)];
        dl->AddLine(ImVec2(p0.x + static_cast<float>(pa.first) * scale,
                           p0.y + static_cast<float>(pa.second) * scale),
                    ImVec2(p0.x + static_cast<float>(pb.first) * scale,
                           p0.y + static_cast<float>(pb.second) * scale),
                    colp, 2.0F);
      }
      for (const auto& v : poly_vertices_src_) {
        dl->AddCircleFilled(ImVec2(p0.x + static_cast<float>(v.first) * scale,
                                   p0.y + static_cast<float>(v.second) * scale),
                            4.0F, colp);
      }
    }
    ImGui::EndChild();
  }
  ImGui::SameLine();
  {
    ImGui::BeginChild("ch_res", ImVec2(w_right, h_panel), true);
    if (domain_mode_ui_ == 0) {
      ImGui::Text("Result: drag green rect to move paste");
    } else {
      ImGui::Text("Result: drag near paste to translate (no vertex edit here)");
    }
    const std::string btn2 = "iv##dst";
    ImGui::InvisibleButton(btn2.c_str(), right_size);
    const ImVec2 p0r = ImGui::GetItemRectMin();
    const bool hovered_res = ImGui::IsItemHovered();
    if (domain_mode_ui_ == 0 && ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
      const ImVec2 m = ImGui::GetIO().MousePos;
      const float mx = (m.x - p0r.x) / scale;
      const float my = (m.y - p0r.y) / scale;
      if (mx >= 0.0F && my >= 0.0F && mx < drw && my < drh) {
        const float cx =
            static_cast<float>(dst_r_x_) + static_cast<float>(rect_w_) * 0.5F;
        const float cy =
            static_cast<float>(dst_r_y_) + static_cast<float>(rect_h_) * 0.5F;
        if (std::abs(mx - cx) <= static_cast<float>(rect_w_) * 0.6F &&
            std::abs(my - cy) <= static_cast<float>(rect_h_) * 0.6F) {
          dragging_dst_ = true;
          drag_start_img_x_ = mx;
          drag_start_img_y_ = my;
          drag_start_dst_x_ = dst_r_x_;
          drag_start_dst_y_ = dst_r_y_;
        }
      }
    }
    if (domain_mode_ui_ == 1 && poly_vertices_src_.size() >= 3U &&
        ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
      const ImVec2 m = ImGui::GetIO().MousePos;
      const float mx = (m.x - p0r.x) / scale;
      const float my = (m.y - p0r.y) / scale;
      if (mx >= 0.0F && my >= 0.0F && mx < drw && my < drh) {
        int min_sx = 0;
        int min_sy = 0;
        int max_sx = 0;
        int max_sy = 0;
        bbox_polygon(poly_vertices_src_, &min_sx, &min_sy, &max_sx, &max_sy);
        const int bw = max_sx - min_sx + 1;
        const int bh = max_sy - min_sy + 1;
        const float cx =
            static_cast<float>(dst_r_x_) + static_cast<float>(bw) * 0.5F;
        const float cy =
            static_cast<float>(dst_r_y_) + static_cast<float>(bh) * 0.5F;
        if (std::abs(mx - cx) <= static_cast<float>(bw) * 0.6F &&
            std::abs(my - cy) <= static_cast<float>(bh) * 0.6F) {
          dragging_dst_ = true;
          drag_start_img_x_ = mx;
          drag_start_img_y_ = my;
          drag_start_dst_x_ = dst_r_x_;
          drag_start_dst_y_ = dst_r_y_;
        }
      }
    }
    if (domain_mode_ui_ == 0 && dragging_dst_) {
      if (!ImGui::GetIO().MouseDown[0]) {
        dragging_dst_ = false;
        if (auto_solve_) {
          apply_poisson();
        }
      } else {
        const ImVec2 m = ImGui::GetIO().MousePos;
        const float mx = (m.x - p0r.x) / scale;
        const float my = (m.y - p0r.y) / scale;
        int nx = static_cast<int>(std::lround(static_cast<double>(
            mx - drag_start_img_x_ + static_cast<float>(drag_start_dst_x_))));
        int ny = static_cast<int>(std::lround(static_cast<double>(
            my - drag_start_img_y_ + static_cast<float>(drag_start_dst_y_))));
        const int max_dx2 = std::max(0, dest_.width() - rect_w_);
        const int max_dy2 = std::max(0, dest_.height() - rect_h_);
        nx = std::clamp(nx, 0, max_dx2);
        ny = std::clamp(ny, 0, max_dy2);
        if (nx != dst_r_x_ || ny != dst_r_y_) {
          dst_r_x_ = nx;
          dst_r_y_ = ny;
          if (auto_solve_) {
            apply_poisson();
          }
        }
      }
    }
    if (domain_mode_ui_ == 1 && dragging_dst_) {
      if (!ImGui::GetIO().MouseDown[0]) {
        dragging_dst_ = false;
        if (auto_solve_) {
          apply_poisson();
        }
      } else {
        const ImVec2 m = ImGui::GetIO().MousePos;
        const float mx = (m.x - p0r.x) / scale;
        const float my = (m.y - p0r.y) / scale;
        int min_sx = 0;
        int min_sy = 0;
        int max_sx = 0;
        int max_sy = 0;
        bbox_polygon(poly_vertices_src_, &min_sx, &min_sy, &max_sx, &max_sy);
        const int bw = max_sx - min_sx + 1;
        const int bh = max_sy - min_sy + 1;
        int nx = static_cast<int>(std::lround(static_cast<double>(
            mx - drag_start_img_x_ + static_cast<float>(drag_start_dst_x_))));
        int ny = static_cast<int>(std::lround(static_cast<double>(
            my - drag_start_img_y_ + static_cast<float>(drag_start_dst_y_))));
        const int max_dx2 = std::max(0, dest_.width() - bw);
        const int max_dy2 = std::max(0, dest_.height() - bh);
        nx = std::clamp(nx, 0, max_dx2);
        ny = std::clamp(ny, 0, max_dy2);
        if (nx != dst_r_x_ || ny != dst_r_y_) {
          dst_r_x_ = nx;
          dst_r_y_ = ny;
          if (auto_solve_) {
            apply_poisson();
          }
        }
      }
    }
    view_result_.upload();
    ImGui::SetCursorScreenPos(p0r);
    view_result_.draw_imgui(right_size);
    ImDrawList* dl2 = ImGui::GetWindowDrawList();
    if (domain_mode_ui_ == 0) {
      const ImU32 col2 = ImGui::GetColorU32(ImVec4(0, 1, 0.2F, 1));
      const float x0r = p0r.x + static_cast<float>(dst_r_x_) * scale;
      const float y0r = p0r.y + static_cast<float>(dst_r_y_) * scale;
      dl2->AddRect(ImVec2(x0r, y0r),
                   ImVec2(x0r + static_cast<float>(rect_w_) * scale,
                          y0r + static_cast<float>(rect_h_) * scale),
                   col2, 0.0F, 0, 2.0F);
    } else if (poly_vertices_src_.size() >= 2U) {
      std::vector<std::pair<int, int>> poly_draw;
      if (poly_vertices_src_.size() >= 3U) {
        dest_polygon_from_src(poly_vertices_src_, dst_r_x_, dst_r_y_,
                              &poly_draw);
      }
      const ImU32 colp = ImGui::GetColorU32(ImVec4(0.3F, 0.85F, 1.0F, 1));
      const int nv = static_cast<int>(poly_draw.size());
      for (int i = 0; i < nv; ++i) {
        const int j = (i + 1) % nv;
        if (poly_draw.size() < 3U && j == 0) {
          break;
        }
        const auto& pa = poly_draw[static_cast<std::size_t>(i)];
        const auto& pb = poly_draw[static_cast<std::size_t>(j)];
        dl2->AddLine(ImVec2(p0r.x + static_cast<float>(pa.first) * scale,
                            p0r.y + static_cast<float>(pa.second) * scale),
                     ImVec2(p0r.x + static_cast<float>(pb.first) * scale,
                            p0r.y + static_cast<float>(pb.second) * scale),
                     colp, 2.0F);
      }
      for (const auto& v : poly_draw) {
        dl2->AddCircleFilled(
            ImVec2(p0r.x + static_cast<float>(v.first) * scale,
                   p0r.y + static_cast<float>(v.second) * scale),
            4.0F, colp);
      }
    }
    (void)hovered_res;
    ImGui::EndChild();
  }
  ImGui::End();
}

void PoissonApp::frame() {
  draw_sidebar();
  draw_canvas();
}

}  // namespace poissonedit
