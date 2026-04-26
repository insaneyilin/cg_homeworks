#pragma once

#include <cstddef>
#include <vector>

namespace imagewarp {

// Solves A x = b with partial pivoting (A is n x n, row-major: A[i*n+j]).
// Overwrites A and b. Returns false if singular.
bool solve_dense_linear_system(std::vector<double>& A, std::vector<double>& b,
                               int n);

}  // namespace imagewarp
