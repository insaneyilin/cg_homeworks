#pragma once

#include <cstdint>
#include <utility>
#include <vector>

namespace poissonedit {

// Fills mask[y * w + x] = 1 for pixels whose centers lie inside the closed
// polygon (last edge connects last vertex to first). Vertices are integer pixel
// corners; interior test uses (x + 0.5, y + 0.5). mask size is w * h.
void rasterize_polygon_fill(const std::vector<std::pair<int, int>>& vertices,
                            int w, int h, std::vector<std::uint8_t>* mask_out);

}  // namespace poissonedit
