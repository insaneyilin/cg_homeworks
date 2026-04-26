#include <cstdio>
#include <exception>

#include "bezier_app.hpp"

int main() {
  try {
    beziercurve::BezierApp app;
    return app.run();
  } catch (const std::exception& e) {
    std::fprintf(stderr, "Error: %s\n", e.what());
    return 1;
  }
}
