#pragma once

#include <vector>

#include "vec2.hpp"

namespace imagewarp {

struct TriangleIndex {
  int i0 = 0;
  int i1 = 0;
  int i2 = 0;
};

// Builds a Delaunay triangulation of points inside rect using cv::Subdiv2D,
// returns triangles as vertex indices. Drops triangles whose centroid falls
// outside a convex polygon (optional); if poly empty, keeps all.
void triangulate_subdiv2d(const std::vector<Vec2>& points, float rect_margin,
                          const std::vector<Vec2>& convex_clip_ccw,
                          std::vector<TriangleIndex>* tris_out,
                          std::vector<Vec2>* verts_out);

}  // namespace imagewarp
