// Image warping assignment 02 — build target: image_warping_02

#include <cstdio>

#include "warp_app.hpp"

int main() {
  try {
    imagewarp::WarpApp app;
    return app.run();
  } catch (const std::exception& e) {
    std::fprintf(stderr, "Error: %s\n", e.what());
    return 1;
  }
}
