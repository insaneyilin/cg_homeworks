#include "opencv_backend.hpp"

#include <opencv2/imgproc.hpp>

#include "image.hpp"
#include "warper.hpp"

namespace imagewarp {

void build_remap_maps(int width, int height, const IWarper& warper,
                      void* map_x_cv_mat, void* map_y_cv_mat) {
  auto* mx = static_cast<cv::Mat*>(map_x_cv_mat);
  auto* my = static_cast<cv::Mat*>(map_y_cv_mat);
  *mx = cv::Mat(height, width, CV_32FC1);
  *my = cv::Mat(height, width, CV_32FC1);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const Vec2 dst{static_cast<float>(x) + 0.5F,
                     static_cast<float>(y) + 0.5F};
      const Vec2 s = warper.backward(dst);
      mx->at<float>(y, x) = s.x;
      my->at<float>(y, x) = s.y;
    }
  }
}

void image_to_mat_bgr(const framework2d::Image& img, void* mat_bgr) {
  auto* m = static_cast<cv::Mat*>(mat_bgr);
  const int w = img.width();
  const int h = img.height();
  const int c = img.channels();
  *m = cv::Mat(h, w, CV_8UC3);
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const std::uint8_t* p = img.pixel(x, y);
      cv::Vec3b& d = m->at<cv::Vec3b>(y, x);
      if (c >= 3) {
        d[0] = p[2];
        d[1] = p[1];
        d[2] = p[0];
      } else {
        d[0] = d[1] = d[2] = p[0];
      }
    }
  }
}

void mat_bgr_to_image(const void* mat_bgr, framework2d::Image* out_img) {
  const auto* m = static_cast<const cv::Mat*>(mat_bgr);
  const int w = m->cols;
  const int h = m->rows;
  *out_img = framework2d::Image(w, h, 4);
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const cv::Vec3b d = m->at<cv::Vec3b>(y, x);
      std::uint8_t* p = out_img->pixel(x, y);
      p[0] = d[2];
      p[1] = d[1];
      p[2] = d[0];
      p[3] = 255;
    }
  }
}

bool warp_image_remap(const framework2d::Image& src, const IWarper& warper,
                      framework2d::Image* out_img) {
  const int w = src.width();
  const int h = src.height();
  if (w <= 0 || h <= 0) {
    return false;
  }
  cv::Mat bgr;
  image_to_mat_bgr(src, &bgr);
  cv::Mat map_x;
  cv::Mat map_y;
  build_remap_maps(w, h, warper, &map_x, &map_y);
  cv::Mat out_bgr;
  cv::remap(bgr, out_bgr, map_x, map_y, cv::INTER_LINEAR, cv::BORDER_CONSTANT,
            cv::Scalar(0, 0, 0));
  mat_bgr_to_image(&out_bgr, out_img);
  return true;
}

void append_corner_features(const framework2d::Image& img, int max_corners,
                            std::vector<Vec2>* pts) {
  cv::Mat bgr;
  image_to_mat_bgr(img, &bgr);
  cv::Mat gray;
  cv::cvtColor(bgr, gray, cv::COLOR_BGR2GRAY);
  std::vector<cv::Point2f> corners;
  const int mc = std::max(4, max_corners);
  cv::goodFeaturesToTrack(gray, corners, mc, 0.01, 8.0);
  for (const auto& p : corners) {
    pts->push_back(Vec2{p.x, p.y});
  }
}

}  // namespace imagewarp
