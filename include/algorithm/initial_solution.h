#pragma once

#include "core/distance_matrix.h"
#include "core/types.h"

namespace vrp {

// Interface for constructing an initial feasible CVRP solution.
class IInitialConstructor {
 public:
  virtual ~IInitialConstructor() = default;
  // Build initial solution from instance and precomputed distances.
  virtual Solution build(const Instance& inst, const DistanceMatrix& dm) = 0;
};

}  // namespace vrp
