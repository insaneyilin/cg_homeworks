// MiniDraw assignment 01 — build target: minidraw_01

#include <cstdio>

#include "minidraw_app.hpp"

int main() {
  try {
    minidraw::MinidrawApp app;
    return app.run();
  } catch (const std::exception& e) {
    std::fprintf(stderr, "Error: %s\n", e.what());
    return 1;
  }
}
