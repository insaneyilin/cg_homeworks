#include "selection.hpp"

namespace lapedit07 {

bool ToggleFixedVertex(int v, SelectionState* io_sel) {
  if (io_sel == nullptr || v < 0) {
    return false;
  }
  io_sel->handle_vertices.erase(v);
  if (io_sel->fixed_vertices.count(v) != 0U) {
    io_sel->fixed_vertices.erase(v);
    return false;
  }
  io_sel->fixed_vertices.insert(v);
  return true;
}

bool ToggleHandleVertex(int v, SelectionState* io_sel) {
  if (io_sel == nullptr || v < 0) {
    return false;
  }
  io_sel->fixed_vertices.erase(v);
  if (io_sel->handle_vertices.count(v) != 0U) {
    io_sel->handle_vertices.erase(v);
    return false;
  }
  io_sel->handle_vertices.insert(v);
  return true;
}

void ClearSelection(SelectionState* io_sel) {
  if (io_sel == nullptr) {
    return;
  }
  io_sel->fixed_vertices.clear();
  io_sel->handle_vertices.clear();
}

std::vector<int> BuildFreeVertices(int vertex_count, const SelectionState& sel) {
  std::vector<int> free_vertices;
  free_vertices.reserve(static_cast<std::size_t>(vertex_count));
  for (int i = 0; i < vertex_count; ++i) {
    if (sel.fixed_vertices.count(i) != 0U || sel.handle_vertices.count(i) != 0U) {
      continue;
    }
    free_vertices.push_back(i);
  }
  return free_vertices;
}

}  // namespace lapedit07
