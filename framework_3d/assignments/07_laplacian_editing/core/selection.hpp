#pragma once

#include <unordered_set>
#include <vector>

namespace lapedit07 {

enum class EditMode {
  kSelectFixed = 0,
  kSelectHandles = 1,
  kDragHandles = 2,
};

struct SelectionState {
  std::unordered_set<int> fixed_vertices;
  std::unordered_set<int> handle_vertices;
};

bool ToggleFixedVertex(int v, SelectionState* io_sel);
bool ToggleHandleVertex(int v, SelectionState* io_sel);
void ClearSelection(SelectionState* io_sel);
std::vector<int> BuildFreeVertices(int vertex_count, const SelectionState& sel);

}  // namespace lapedit07
