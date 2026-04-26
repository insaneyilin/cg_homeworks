#pragma once

#include <vector>

#include "vec2.hpp"

namespace framework2d {
class Image;
}

namespace imagewarp {

class IWarper;

// Fills map_x, map_y (CV_32FC1) with backward warper: for each dst (x,y),
// map stores source coords for cv::remap.
void build_remap_maps(int width, int height, const IWarper& warper,
                      void* map_x_cv_mat, void* map_y_cv_mat);

// Copies framework2d::Image to BGR cv::Mat (caller provides Mat).
void image_to_mat_bgr(const framework2d::Image& img, void* mat_bgr);

void mat_bgr_to_image(const void* mat_bgr, framework2d::Image* out_img);

// Runs remap and writes result to out_img (same size as src).
bool warp_image_remap(const framework2d::Image& src, const IWarper& warper,
                      framework2d::Image* out_img);

// Appends strong corner points (pixel coords) to pts (for mesh densification).
void append_corner_features(const framework2d::Image& img, int max_corners,
                            std::vector<Vec2>* pts);

}  // namespace imagewarp
