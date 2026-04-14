#include "core/distance_matrix.h"

#include <cmath>
#include <stdexcept>

namespace vrp {

namespace {
// Compute CVRPLIB EUC_2D distance (rounded Euclidean distance).
double euclidean_distance(const Node& a, const Node& b) {
  const double dx = a.x - b.x;
  const double dy = a.y - b.y;
  return std::round(std::sqrt(dx * dx + dy * dy));
}
}  // namespace

DistanceMatrix::DistanceMatrix(const Instance& instance) {
  if (instance.nodes.empty()) {
    throw std::runtime_error("Instance has no nodes.");
  }
  const int n = static_cast<int>(instance.nodes.size()); // Number of nodes including depot.
  matrix_.assign(static_cast<size_t>(n), std::vector<double>(static_cast<size_t>(n), 0.0));

  // Fill only upper triangle then mirror to exploit symmetry.
  for (int i = 0; i < n; ++i) {
    for (int j = i + 1; j < n; ++j) {
      const double d = euclidean_distance(instance.nodes[static_cast<size_t>(i)],
                                          instance.nodes[static_cast<size_t>(j)]);
      matrix_[static_cast<size_t>(i)][static_cast<size_t>(j)] = d;
      matrix_[static_cast<size_t>(j)][static_cast<size_t>(i)] = d;
    }
  }
}

double DistanceMatrix::dist(const int from, const int to) const {
  // at() provides bounds checking during development/debug.
  return matrix_.at(static_cast<size_t>(from)).at(static_cast<size_t>(to));
}

int DistanceMatrix::size() const { return static_cast<int>(matrix_.size()); }

}  // namespace vrp
