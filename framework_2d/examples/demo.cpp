// Demo: optional image path as argv[1], or use "Open image..." in the UI.
// Build: cmake -S . -B build && cmake --build build && ./build/demo [image.png]

#include "ImGuiFileDialog.h"
#include <imgui.h>

#include <cstdio>
#include <string>

#include "app.hpp"
#include "image.hpp"
#include "image_view.hpp"

namespace {

void checker_pattern(framework2d::Image& img, int cell) {
  const int w = img.width();
  const int h = img.height();
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      std::uint8_t* p = img.pixel(x, y);
      const bool dark = ((x / cell) + (y / cell)) % 2 == 0;
      const std::uint8_t v = dark ? 60 : 220;
      p[0] = p[1] = p[2] = v;
      if (img.channels() == 4) {
        p[3] = 255;
      }
    }
  }
}

constexpr const char* kFileDialogId = "framework2d.open_image";
constexpr const char* kFileFilters = ".png,.jpg,.jpeg,.bmp,.tga";

class Demo : public framework2d::App {
 public:
  explicit Demo(framework2d::Image image)
      : framework2d::App("framework_2d"),
        image_(std::move(image)),
        view_(&image_) {}

  void frame() override {
    if (ImGui::Button("Open image...")) {
      IGFD::FileDialogConfig config;
      ImGuiFileDialog::Instance()->OpenDialog(
          kFileDialogId, "Open image", kFileFilters, config);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset to checkerboard")) {
      image_ = framework2d::Image::solid(512, 512, 4, 30, 90, 140, 255);
      checker_pattern(image_, 32);
      view_.set_source(&image_);
      load_error_.clear();
    }

    if (ImGuiFileDialog::Instance()->Display(kFileDialogId)) {
      if (ImGuiFileDialog::Instance()->IsOk()) {
        const auto selection =
            ImGuiFileDialog::Instance()->GetSelection();
        if (!selection.empty()) {
          // map<fileName, filePathName>
          const std::string path = selection.begin()->second;
          try {
            image_ = framework2d::Image::load(path, 4);
            view_.set_source(&image_);
            load_error_.clear();
          } catch (const std::exception& e) {
            load_error_ = e.what();
          }
        }
      }
      ImGuiFileDialog::Instance()->Close();
    }

    ImGui::Begin("Image");
    ImGui::Text("%d x %d, %d ch", image_.width(), image_.height(),
                image_.channels());
    if (!load_error_.empty()) {
      ImGui::TextColored(ImVec4(1.0F, 0.4F, 0.35F, 1.0F), "Load error: %s",
                         load_error_.c_str());
    }
    view_.upload();
    view_.draw_imgui();
    ImGui::End();

    ImGui::Begin("About");
    ImGui::TextUnformatted("framework2d - Image / ImageView / App");
    ImGui::BulletText("Subclass framework2d::App and override frame()");
    ImGui::BulletText(
        "ImGuiFileDialog: Open image, or pass a path on the command line");
    ImGui::End();
  }

 private:
  framework2d::Image image_;
  framework2d::ImageView view_;
  std::string load_error_;
};
}  // namespace

int main(int argc, char** argv) {
  try {
    framework2d::Image img = [&]() -> framework2d::Image {
      if (argc >= 2) {
        try {
          return framework2d::Image::load(argv[1], 4);
        } catch (const std::exception& e) {
          std::fprintf(stderr, "Load failed (%s), using fallback pattern.\n",
                       e.what());
        }
      }
      framework2d::Image pattern =
          framework2d::Image::solid(512, 512, 4, 30, 90, 140, 255);
      checker_pattern(pattern, 32);
      return pattern;
    }();

    Demo app(std::move(img));
    return app.run();
  } catch (const std::exception& e) {
    std::fprintf(stderr, "Error: %s\n", e.what());
    return 1;
  }
}
