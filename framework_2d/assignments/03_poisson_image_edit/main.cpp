// Poisson image editing assignment 03 — build target: poisson_edit_03

#include <cstdio>

#include "poisson_app.hpp"

int main() {
  try {
    poissonedit::PoissonApp app;
    return app.run();
  } catch (const std::exception& e) {
    std::fprintf(stderr, "Error: %s\n", e.what());
    return 1;
  }
}
