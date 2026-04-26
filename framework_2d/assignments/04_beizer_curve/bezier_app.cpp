#include "bezier_app.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace beziercurve {
namespace {

constexpr float kPointRadius = 6.0F;
constexpr float kPointRadiusPick = 10.0F;
constexpr float kPointRadiusPickSq = kPointRadiusPick * kPointRadiusPick;

float LengthSq(ImVec2 v) { return v.x * v.x + v.y * v.y; }

ImVec2 operator+(ImVec2 a, ImVec2 b) { return ImVec2(a.x + b.x, a.y + b.y); }
ImVec2 operator-(ImVec2 a, ImVec2 b) { return ImVec2(a.x - b.x, a.y - b.y); }
ImVec2 operator*(float t, ImVec2 p) { return ImVec2(t * p.x, t * p.y); }

ImVec2 EvalBezierDeCasteljau(const std::vector<ImVec2>& control, float t) {
  if (control.empty()) {
    return ImVec2(0.0F, 0.0F);
  }
  std::vector<ImVec2> work = control;
  for (int level = static_cast<int>(work.size()) - 1; level > 0; --level) {
    for (int i = 0; i < level; ++i) {
      work[static_cast<std::size_t>(i)] =
          (1.0F - t) * work[static_cast<std::size_t>(i)] +
          t * work[static_cast<std::size_t>(i + 1)];
    }
  }
  return work.front();
}

}  // namespace

BezierApp::BezierApp() : framework2d::App("Bezier Curve (04)", 1280, 820) {}

bool BezierApp::pick_control_point(ImVec2 canvas_local, int* out_index) const {
  int best_idx = -1;
  float best_dist = kPointRadiusPickSq;
  for (int i = 0; i < static_cast<int>(control_points_.size()); ++i) {
    const float d2 =
        LengthSq(canvas_local - control_points_[static_cast<std::size_t>(i)]);
    if (d2 <= best_dist) {
      best_dist = d2;
      best_idx = i;
    }
  }
  if (best_idx < 0) {
    return false;
  }
  *out_index = best_idx;
  return true;
}

std::vector<ImVec2> BezierApp::sample_curve(int sample_count) const {
  std::vector<ImVec2> curve;
  if (control_points_.size() < 2U) {
    return curve;
  }
  const int n = std::max(2, sample_count);
  curve.reserve(static_cast<std::size_t>(n + 1));
  for (int i = 0; i <= n; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(n);
    curve.push_back(EvalBezierDeCasteljau(control_points_, t));
  }
  return curve;
}

void BezierApp::draw_controls() {
  ImGui::Begin("Bezier Controls");
  ImGui::Text("Control points: %zu", control_points_.size());
  ImGui::SliderInt("Curve samples", &sample_count_, 16, 1024);
  ImGui::Checkbox("Show help text", &show_help_);

  if (ImGui::Button("Undo last point")) {
    if (!control_points_.empty()) {
      control_points_.pop_back();
    }
    dragging_idx_ = -1;
  }
  if (ImGui::Button("Clear all")) {
    control_points_.clear();
    dragging_idx_ = -1;
  }

  ImGui::Separator();
  ImGui::TextWrapped("Left click empty canvas: add control point.");
  ImGui::TextWrapped("Left click and drag point: move control point.");
  ImGui::TextWrapped("Right click point: delete control point.");
  ImGui::End();
}

void BezierApp::draw_canvas() {
  ImGui::Begin("Bezier Canvas");
  const ImVec2 region = ImGui::GetContentRegionAvail();
  const ImVec2 canvas_p0 = ImGui::GetCursorScreenPos();
  const ImVec2 canvas_p1 = ImVec2(canvas_p0.x + region.x, canvas_p0.y + region.y);

  ImDrawList* dl = ImGui::GetWindowDrawList();
  dl->AddRectFilled(canvas_p0, canvas_p1, IM_COL32(34, 36, 40, 255));
  dl->AddRect(canvas_p0, canvas_p1, IM_COL32(82, 86, 92, 255));

  ImGui::InvisibleButton("bezier_canvas", region, ImGuiButtonFlags_MouseButtonLeft |
                                              ImGuiButtonFlags_MouseButtonRight);
  const bool hovered = ImGui::IsItemHovered();
  const ImVec2 mouse_local = ImGui::GetIO().MousePos - canvas_p0;

  if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
    int picked = -1;
    if (pick_control_point(mouse_local, &picked)) {
      dragging_idx_ = picked;
    } else {
      control_points_.push_back(mouse_local);
      dragging_idx_ = static_cast<int>(control_points_.size()) - 1;
    }
  }

  if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
    int picked = -1;
    if (pick_control_point(mouse_local, &picked)) {
      control_points_.erase(control_points_.begin() + picked);
      dragging_idx_ = -1;
    }
  }

  if (dragging_idx_ >= 0 && ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
      dragging_idx_ < static_cast<int>(control_points_.size())) {
    control_points_[static_cast<std::size_t>(dragging_idx_)] = mouse_local;
  }
  if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
    dragging_idx_ = -1;
  }

  dl->PushClipRect(canvas_p0, canvas_p1, true);

  if (control_points_.size() >= 2U) {
    std::vector<ImVec2> polyline;
    polyline.reserve(control_points_.size());
    for (const ImVec2& p : control_points_) {
      polyline.push_back(canvas_p0 + p);
    }
    dl->AddPolyline(polyline.data(), static_cast<int>(polyline.size()),
                    IM_COL32(158, 165, 176, 255), 0, 1.5F);
  }

  const std::vector<ImVec2> curve = sample_curve(sample_count_);
  if (curve.size() >= 2U) {
    std::vector<ImVec2> screen_curve;
    screen_curve.reserve(curve.size());
    for (const ImVec2& p : curve) {
      screen_curve.push_back(canvas_p0 + p);
    }
    dl->AddPolyline(screen_curve.data(), static_cast<int>(screen_curve.size()),
                    IM_COL32(255, 193, 7, 255), 0, 3.0F);
  }

  for (std::size_t i = 0; i < control_points_.size(); ++i) {
    const ImVec2 p = canvas_p0 + control_points_[i];
    const bool selected = static_cast<int>(i) == dragging_idx_;
    const ImU32 fill = selected ? IM_COL32(255, 105, 97, 255)
                                : IM_COL32(80, 200, 255, 255);
    dl->AddCircleFilled(p, kPointRadius, fill);
    dl->AddCircle(p, kPointRadius + 0.5F, IM_COL32(255, 255, 255, 220), 0, 1.0F);
    std::string label = "P" + std::to_string(i);
    dl->AddText(ImVec2(p.x + 8.0F, p.y - 8.0F), IM_COL32(245, 245, 245, 255),
                label.c_str());
  }

  if (show_help_) {
    dl->AddText(ImVec2(canvas_p0.x + 10.0F, canvas_p0.y + 10.0F),
                IM_COL32(220, 220, 220, 255),
                "Add points with left click. Drag points to update curve.");
  }

  dl->PopClipRect();
  ImGui::End();
}

void BezierApp::frame() {
  draw_controls();
  draw_canvas();
}

}  // namespace beziercurve
