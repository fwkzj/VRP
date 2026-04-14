#pragma once

#include "algorithm/initial_solution.h"

namespace vrp {

// Build initial solution with Clarke-Wright Savings merge heuristic.
class SavingsConstructor : public IInitialConstructor {
 public:
  // Produces route set by repeatedly merging high-saving route pairs.
  Solution build(const Instance& inst, const DistanceMatrix& dm) override;
};

}  // namespace vrp
