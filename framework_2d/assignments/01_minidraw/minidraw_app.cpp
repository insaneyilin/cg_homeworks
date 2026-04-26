#include "minidraw_app.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>

namespace minidraw {
namespace {

float len_sq(ImVec2 v) { return v.x * v.x + v.y * v.y; }

ImVec2 operator+(ImVec2 a, ImVec2 b) { return ImVec2(a.x + b.x, a.y + b.y); }

ImVec2 operator-(ImVec2 a, ImVec2 b) { return ImVec2(a.x - b.x, a.y - b.y); }

constexpr float kHandleRadius = 8.0F;
constexpr float kHandleRadiusSq = kHandleRadius * kHandleRadius;
constexpr float kMinShapeSize = 3.0F;

Style make_style(ImVec4 stroke, ImVec4 fill, float thickness, bool filled) {
  Style s;
  s.stroke = ImGui::ColorConvertFloat4ToU32(stroke);
  s.fill = ImGui::ColorConvertFloat4ToU32(fill);
  s.thickness = thickness;
  s.filled = filled;
  return s;
}

}  // namespace

MinidrawApp::MinidrawApp() : framework2d::App("MiniDraw (01)", 1280, 800) {}

void MinidrawApp::clear_build_state() {
  polygon_pts_.clear();
  freehand_pts_.clear();
  freehand_active_ = false;
  line_dragging_ = false;
  box_dragging_ = false;
}

void MinidrawApp::deselect() {
  selected_ = -1;
  for (auto& s : shapes_) {
    s->set_selected(false);
  }
}

void MinidrawApp::select_shape(int index) {
  selected_ = index;
  for (int i = 0; i < static_cast<int>(shapes_.size()); ++i) {
    shapes_[i]->set_selected(i == index);
  }
  if (selected_ >= 0 && selected_ < static_cast<int>(shapes_.size())) {
    const Style& st = shapes_[static_cast<std::size_t>(selected_)]->style();
    stroke_ui_ = ImGui::ColorConvertU32ToFloat4(st.stroke);
    fill_ui_ = ImGui::ColorConvertU32ToFloat4(st.fill);
    thickness_ui_ = st.thickness;
    filled_ui_ = st.filled;
  }
}

void MinidrawApp::delete_selected() {
  if (selected_ < 0 || selected_ >= static_cast<int>(shapes_.size())) {
    return;
  }
  shapes_.erase(shapes_.begin() + selected_);
  deselect();
}

void MinidrawApp::push_style_to_selected() {
  if (selected_ < 0 || selected_ >= static_cast<int>(shapes_.size())) {
    return;
  }
  shapes_[static_cast<std::size_t>(selected_)]->style() =
      make_style(stroke_ui_, fill_ui_, thickness_ui_, filled_ui_);
}

int MinidrawApp::top_hit_shape(ImVec2 canvas_local) const {
  for (int i = static_cast<int>(shapes_.size()) - 1; i >= 0; --i) {
    if (shapes_[static_cast<std::size_t>(i)]->hit_test(canvas_local)) {
      return i;
    }
  }
  return -1;
}

bool MinidrawApp::pick_handle_on_shape(ImVec2 canvas_local, int shape_index,
                                       int& handle_id_out) const {
  if (shape_index < 0 || shape_index >= static_cast<int>(shapes_.size())) {
    return false;
  }
  Shape* s = shapes_[static_cast<std::size_t>(shape_index)].get();
  if (auto* ln = dynamic_cast<Line*>(s)) {
    for (int i = 0; i < 2; ++i) {
      if (len_sq(canvas_local - ln->endpoint(i)) <= kHandleRadiusSq) {
        handle_id_out = i;
        return true;
      }
    }
    return false;
  }
  if (auto* r = dynamic_cast<RectShape*>(s)) {
    for (int i = 0; i < 4; ++i) {
      if (len_sq(canvas_local - r->corner(i)) <= kHandleRadiusSq) {
        handle_id_out = i;
        return true;
      }
    }
    return false;
  }
  if (auto* e = dynamic_cast<EllipseShape*>(s)) {
    for (int i = 0; i < 4; ++i) {
      if (len_sq(canvas_local - e->corner(i)) <= kHandleRadiusSq) {
        handle_id_out = i;
        return true;
      }
    }
    return false;
  }
  if (auto* poly = dynamic_cast<PolygonShape*>(s)) {
    const auto& pts = poly->points();
    for (std::size_t i = 0; i < pts.size(); ++i) {
      if (len_sq(canvas_local - pts[i]) <= kHandleRadiusSq) {
        handle_id_out = static_cast<int>(i);
        return true;
      }
    }
    return false;
  }
  return false;
}

void MinidrawApp::update_handle(int shape_index, int handle_id,
                                ImVec2 canvas_local) {
  Shape* s = shapes_[static_cast<std::size_t>(shape_index)].get();
  if (auto* ln = dynamic_cast<Line*>(s)) {
    ln->set_endpoint(handle_id, canvas_local);
    return;
  }
  if (auto* r = dynamic_cast<RectShape*>(s)) {
    r->set_corner(handle_id, canvas_local);
    return;
  }
  if (auto* e = dynamic_cast<EllipseShape*>(s)) {
    e->set_corner(handle_id, canvas_local);
    return;
  }
  if (auto* poly = dynamic_cast<PolygonShape*>(s)) {
    poly->set_point(static_cast<std::size_t>(handle_id), canvas_local);
  }
}

void MinidrawApp::draw_sidebar() {
  ImGui::TextUnformatted("Tools");
  if (ImGui::RadioButton("Select / move", tool_ == Tool::kSelect)) {
    tool_ = Tool::kSelect;
    clear_build_state();
  }
  if (ImGui::RadioButton("Line", tool_ == Tool::kLine)) {
    tool_ = Tool::kLine;
    clear_build_state();
  }
  if (ImGui::RadioButton("Rectangle", tool_ == Tool::kRectangle)) {
    tool_ = Tool::kRectangle;
    clear_build_state();
  }
  if (ImGui::RadioButton("Ellipse", tool_ == Tool::kEllipse)) {
    tool_ = Tool::kEllipse;
    clear_build_state();
  }
  if (ImGui::RadioButton("Polygon", tool_ == Tool::kPolygon)) {
    tool_ = Tool::kPolygon;
    clear_build_state();
  }
  if (ImGui::RadioButton("Freehand", tool_ == Tool::kFreehand)) {
    tool_ = Tool::kFreehand;
    clear_build_state();
  }

  ImGui::Separator();
  ImGui::TextUnformatted("Appearance");
  if (ImGui::ColorEdit4("Stroke", &stroke_ui_.x)) {
    push_style_to_selected();
  }
  if (ImGui::ColorEdit4("Fill", &fill_ui_.x)) {
    push_style_to_selected();
  }
  if (ImGui::SliderFloat("Thickness", &thickness_ui_, 0.5F, 16.0F, "%.1f")) {
    push_style_to_selected();
  }
  if (ImGui::Checkbox("Filled", &filled_ui_)) {
    push_style_to_selected();
  }

  ImGui::Separator();
  if (ImGui::Button("Delete selected", ImVec2(-1, 0))) {
    delete_selected();
  }
  if (ImGui::Button("Clear all shapes", ImVec2(-1, 0))) {
    shapes_.clear();
    deselect();
  }

  ImGui::Separator();
  ImGui::TextWrapped(
      "Polygon: left-click to add vertices; right-click or \"Finish "
      "polygon\" when >= 3 points. Line / rect / ellipse: drag on canvas.");

  if (tool_ == Tool::kPolygon && polygon_pts_.size() >= 3) {
    if (ImGui::Button("Finish polygon", ImVec2(-1, 0))) {
      auto poly =
          std::make_unique<PolygonShape>(std::vector<ImVec2>(polygon_pts_));
      poly->style() =
          make_style(stroke_ui_, fill_ui_, thickness_ui_, filled_ui_);
      shapes_.push_back(std::move(poly));
      polygon_pts_.clear();
    }
  }

  ImGui::Separator();
  ImGui::Text("Shapes: %zu", shapes_.size());
}

void MinidrawApp::draw_canvas_panel() {
  ImDrawList* dl = ImGui::GetWindowDrawList();
  const ImVec2 canvas_p0 = ImGui::GetCursorScreenPos();
  const ImVec2 region = ImGui::GetContentRegionAvail();
  const ImVec2 canvas_p1 =
      ImVec2(canvas_p0.x + region.x, canvas_p0.y + region.y);

  dl->AddRectFilled(canvas_p0, canvas_p1, IM_COL32(36, 38, 42, 255));
  dl->AddRect(canvas_p0, canvas_p1, IM_COL32(80, 82, 90, 255));

  ImGui::InvisibleButton(
      "canvas", region,
      ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
  const bool hovered = ImGui::IsItemHovered();
  const ImVec2 mouse_screen = ImGui::GetIO().MousePos;
  const ImVec2 mouse_local = mouse_screen - canvas_p0;

  dl->PushClipRect(canvas_p0, canvas_p1, true);
  for (const auto& s : shapes_) {
    s->draw(dl, canvas_p0);
  }

  auto preview_style =
      make_style(stroke_ui_, fill_ui_, thickness_ui_, filled_ui_);

  if (tool_ == Tool::kLine && line_dragging_) {
    dl->AddLine(canvas_p0 + anchor_, canvas_p0 + mouse_local,
                preview_style.stroke, preview_style.thickness);
  }
  if ((tool_ == Tool::kRectangle || tool_ == Tool::kEllipse) && box_dragging_) {
    const ImVec2 mn = ImVec2(std::min(anchor_.x, mouse_local.x),
                             std::min(anchor_.y, mouse_local.y));
    const ImVec2 mx = ImVec2(std::max(anchor_.x, mouse_local.x),
                             std::max(anchor_.y, mouse_local.y));
    if (tool_ == Tool::kRectangle) {
      if (filled_ui_) {
        dl->AddRectFilled(canvas_p0 + mn, canvas_p0 + mx, preview_style.fill);
      }
      dl->AddRect(canvas_p0 + mn, canvas_p0 + mx, preview_style.stroke, 0.0F, 0,
                  preview_style.thickness);
    } else {
      const ImVec2 c = ImVec2(0.5F * (mn.x + mx.x), 0.5F * (mn.y + mx.y));
      const ImVec2 rad = ImVec2(0.5F * (mx.x - mn.x), 0.5F * (mx.y - mn.y));
      if (filled_ui_) {
        dl->AddEllipseFilled(canvas_p0 + c, rad, preview_style.fill, 0.0F, 48);
      }
      dl->AddEllipse(canvas_p0 + c, rad, preview_style.stroke, 0.0F, 48,
                     preview_style.thickness);
    }
  }
  if (tool_ == Tool::kPolygon && !polygon_pts_.empty()) {
    std::vector<ImVec2> scr;
    scr.reserve(polygon_pts_.size() + 1);
    for (const ImVec2& p : polygon_pts_) {
      scr.push_back(canvas_p0 + p);
    }
    scr.push_back(canvas_p0 + mouse_local);
    dl->AddPolyline(scr.data(), static_cast<int>(scr.size()),
                    preview_style.stroke, 0, preview_style.thickness);
  }
  if (freehand_active_ && freehand_pts_.size() >= 2) {
    std::vector<ImVec2> scr;
    scr.reserve(freehand_pts_.size());
    for (const ImVec2& p : freehand_pts_) {
      scr.push_back(canvas_p0 + p);
    }
    dl->AddPolyline(scr.data(), static_cast<int>(scr.size()),
                    preview_style.stroke, 0, preview_style.thickness);
  }

  dl->PopClipRect();

  if (ImGui::IsKeyPressed(ImGuiKey_Delete)) {
    delete_selected();
  }

  if (hovered && ImGui::IsKeyPressed(ImGuiKey_Enter) &&
      tool_ == Tool::kPolygon && polygon_pts_.size() >= 3) {
    auto poly =
        std::make_unique<PolygonShape>(std::vector<ImVec2>(polygon_pts_));
    poly->style() = make_style(stroke_ui_, fill_ui_, thickness_ui_, filled_ui_);
    shapes_.push_back(std::move(poly));
    polygon_pts_.clear();
  }

  if (tool_ == Tool::kSelect) {
    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      int hid = 0;
      if (selected_ >= 0 && pick_handle_on_shape(mouse_local, selected_, hid)) {
        drag_mode_ = DragMode::kHandle;
        drag_handle_id_ = hid;
        last_canvas_local_ = mouse_local;
      } else {
        const int hit = top_hit_shape(mouse_local);
        if (hit >= 0) {
          select_shape(hit);
          if (pick_handle_on_shape(mouse_local, hit, hid)) {
            drag_mode_ = DragMode::kHandle;
            drag_handle_id_ = hid;
          } else {
            drag_mode_ = DragMode::kTranslate;
          }
          last_canvas_local_ = mouse_local;
        } else {
          deselect();
          drag_mode_ = DragMode::kNone;
        }
      }
    }
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Left) &&
        drag_mode_ == DragMode::kTranslate && selected_ >= 0) {
      const ImVec2 delta = mouse_local - last_canvas_local_;
      shapes_[static_cast<std::size_t>(selected_)]->translate(delta);
      last_canvas_local_ = mouse_local;
    }
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Left) &&
        drag_mode_ == DragMode::kHandle && selected_ >= 0) {
      update_handle(selected_, drag_handle_id_, mouse_local);
      last_canvas_local_ = mouse_local;
    }
  }

  if (hovered) {
    if (tool_ == Tool::kLine) {
      if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        anchor_ = mouse_local;
        line_dragging_ = true;
      }
      if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && line_dragging_) {
        line_dragging_ = false;
        if (len_sq(mouse_local - anchor_) >= kMinShapeSize * kMinShapeSize) {
          auto ln = std::make_unique<Line>(anchor_, mouse_local);
          ln->style() = make_style(stroke_ui_, fill_ui_, thickness_ui_, false);
          shapes_.push_back(std::move(ln));
        }
      }
    } else if (tool_ == Tool::kRectangle || tool_ == Tool::kEllipse) {
      if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        anchor_ = mouse_local;
        box_dragging_ = true;
      }
      if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && box_dragging_) {
        box_dragging_ = false;
        const ImVec2 mn = ImVec2(std::min(anchor_.x, mouse_local.x),
                                 std::min(anchor_.y, mouse_local.y));
        const ImVec2 mx = ImVec2(std::max(anchor_.x, mouse_local.x),
                                 std::max(anchor_.y, mouse_local.y));
        if ((mx.x - mn.x) >= kMinShapeSize && (mx.y - mn.y) >= kMinShapeSize) {
          if (tool_ == Tool::kRectangle) {
            auto r = std::make_unique<RectShape>(anchor_, mouse_local);
            r->style() =
                make_style(stroke_ui_, fill_ui_, thickness_ui_, filled_ui_);
            shapes_.push_back(std::move(r));
          } else {
            auto e = std::make_unique<EllipseShape>(anchor_, mouse_local);
            e->style() =
                make_style(stroke_ui_, fill_ui_, thickness_ui_, filled_ui_);
            shapes_.push_back(std::move(e));
          }
        }
      }
    } else if (tool_ == Tool::kPolygon) {
      if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        polygon_pts_.push_back(mouse_local);
      }
      if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) &&
          polygon_pts_.size() >= 3) {
        auto poly =
            std::make_unique<PolygonShape>(std::vector<ImVec2>(polygon_pts_));
        poly->style() =
            make_style(stroke_ui_, fill_ui_, thickness_ui_, filled_ui_);
        shapes_.push_back(std::move(poly));
        polygon_pts_.clear();
      }
    } else if (tool_ == Tool::kFreehand) {
      if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        freehand_pts_.clear();
        freehand_pts_.push_back(mouse_local);
        freehand_active_ = true;
      }
      if (freehand_active_ && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        const ImVec2 last = freehand_pts_.back();
        if (len_sq(mouse_local - last) > 9.0F) {
          freehand_pts_.push_back(mouse_local);
        }
      }
      if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && freehand_active_) {
        freehand_active_ = false;
        if (freehand_pts_.size() >= 2) {
          auto fh = std::make_unique<FreehandShape>(std::move(freehand_pts_));
          fh->style() = make_style(stroke_ui_, fill_ui_, thickness_ui_, false);
          shapes_.push_back(std::move(fh));
        }
        freehand_pts_.clear();
      }
    }
  }

  if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
    drag_mode_ = DragMode::kNone;
    line_dragging_ = false;
    box_dragging_ = false;
  }
}

void MinidrawApp::frame() {
  ImGuiViewport* vp = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(vp->WorkPos);
  ImGui::SetNextWindowSize(vp->WorkSize);
  ImGui::Begin(
      "MiniDraw##root", nullptr,
      ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
          ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
          ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus);

  ImGui::BeginChild("sidebar", ImVec2(280.0F, 0.0F), ImGuiChildFlags_Borders);
  draw_sidebar();
  ImGui::EndChild();

  ImGui::SameLine();
  ImGui::BeginChild("canvas_host", ImVec2(0.0F, 0.0F), ImGuiChildFlags_None);
  ImGui::TextUnformatted(
      "Canvas — drag shapes in Select mode; yellow handles: "
      "vertices / corners / line endpoints");
  draw_canvas_panel();
  ImGui::EndChild();

  ImGui::End();
}

}  // namespace minidraw
