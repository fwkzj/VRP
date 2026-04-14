#pragma once

#include <vector>

#include "core/types.h"

namespace vrp {

// DistanceMatrix precomputes pairwise distances for fast lookup during search.
class DistanceMatrix {
 public:
  // Build N x N matrix from instance coordinates.
  explicit DistanceMatrix(const Instance& instance);

  // Return distance between two node ids.
  [[nodiscard]] double dist(int from, int to) const;
  // Return matrix dimension (number of nodes).
  [[nodiscard]] int size() const;

 private:
  std::vector<std::vector<double>> matrix_; // Symmetric dense distance matrix.
};

}  // namespace vrp
