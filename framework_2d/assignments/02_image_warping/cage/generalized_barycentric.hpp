#pragma once

#include <vector>

#include "vec2.hpp"

namespace imagewarp {

enum class BarycentricKind { kWachspress, kMeanValue, kDiscreteHarmonic };

// Convex polygon vertices in CCW order. Computes positive weights that sum
// to 1 for y strictly inside (approximate on boundary).
void generalized_barycentric_weights(const std::vector<Vec2>& poly_ccw, Vec2 y,
                                     BarycentricKind kind,
                                     std::vector<float>* weights_out);

// Centroid of polygon (average of vertices).
Vec2 polygon_centroid(const std::vector<Vec2>& poly);

}  // namespace imagewarp
