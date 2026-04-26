#include "triangulation_opencv.hpp"

#include <algorithm>
#include <opencv2/imgproc.hpp>

namespace imagewarp {

void triangulate_subdiv2d(const std::vector<Vec2>& points, float rect_margin,
                          const std::vector<Vec2>& convex_clip_ccw,
                          std::vector<TriangleIndex>* tris_out,
                          std::vector<Vec2>* verts_out) {
  tris_out->clear();
  verts_out->clear();
  if (points.size() < 3) {
    return;
  }
  *verts_out = points;

  float xmin = verts_out->front().x;
  float xmax = verts_out->front().x;
  float ymin = verts_out->front().y;
  float ymax = verts_out->front().y;
  for (const Vec2& p : *verts_out) {
    xmin = std::min(xmin, p.x);
    xmax = std::max(xmax, p.x);
    ymin = std::min(ymin, p.y);
    ymax = std::max(ymax, p.y);
  }
  cv::Rect2f rf(xmin - rect_margin, ymin - rect_margin,
                (xmax - xmin) + 2.0F * rect_margin + 1.0F,
                (ymax - ymin) + 2.0F * rect_margin + 1.0F);
  cv::Subdiv2D subdiv(rf);
  for (const Vec2& p : *verts_out) {
    subdiv.insert(cv::Point2f(p.x, p.y));
  }
  std::vector<cv::Vec6f> tlist;
  subdiv.getTriangleList(tlist);
  const int n = static_cast<int>(verts_out->size());

  std::vector<cv::Point2f> clip_poly;
  if (!convex_clip_ccw.empty()) {
    clip_poly.reserve(convex_clip_ccw.size());
    for (const Vec2& v : convex_clip_ccw) {
      clip_poly.emplace_back(v.x, v.y);
    }
  }

  auto nearest_vertex = [&](Vec2 q) -> int {
    int best = 0;
    float best_d = dist_sq(q, (*verts_out)[0]);
    for (int i = 1; i < n; ++i) {
      const float d = dist_sq(q, (*verts_out)[static_cast<std::size_t>(i)]);
      if (d < best_d) {
        best_d = d;
        best = i;
      }
    }
    return best;
  };

  for (const cv::Vec6f& t : tlist) {
    const Vec2 a{t[0], t[1]};
    const Vec2 b{t[2], t[3]};
    const Vec2 c{t[4], t[5]};
    const int ia = nearest_vertex(a);
    const int ib = nearest_vertex(b);
    const int ic = nearest_vertex(c);
    if (ia == ib || ib == ic || ia == ic) {
      continue;
    }
    if (!clip_poly.empty()) {
      const cv::Point2f ctr((a.x + b.x + c.x) / 3.0F, (a.y + b.y + c.y) / 3.0F);
      if (cv::pointPolygonTest(clip_poly, ctr, false) < 0.0) {
        continue;
      }
    }
    tris_out->push_back(TriangleIndex{ia, ib, ic});
  }
}

}  // namespace imagewarp
