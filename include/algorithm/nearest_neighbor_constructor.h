#pragma once

#include "algorithm/initial_solution.h"

namespace vrp {

// Build initial solution using greedy nearest-neighbor extension under capacity.
class NearestNeighborConstructor : public IInitialConstructor {
 public:
  // Returns feasible multi-route solution or throws when demand is infeasible.
  Solution build(const Instance& inst, const DistanceMatrix& dm) override;
};

}  // namespace vrp
