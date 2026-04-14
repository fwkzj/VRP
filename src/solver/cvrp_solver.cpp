#include "solver/cvrp_solver.h"

#include <stdexcept>
#include <utility>

#include "core/distance_matrix.h"

namespace vrp {

CVRPSolver::CVRPSolver(std::unique_ptr<IInitialConstructor> constructor, LocalSearch local_search)
    : constructor_(std::move(constructor)), local_search_(std::move(local_search)) {
  if (!constructor_) {
    throw std::runtime_error("Initial constructor must not be null.");
  }
}

SolveOutput CVRPSolver::solve(const Instance& inst) const {
  DistanceMatrix dm(inst);                 // Shared distance cache for this solve.
  SolveOutput output;
  output.initial = constructor_->build(inst, dm); // Step 1: construct initial solution.
  output.improved = output.initial;              // Step 2: copy for in-place improvement.
  output.search_stats = local_search_.improve(output.improved, inst, dm); // Step 3: improve.
  return output;
}

}  // namespace vrp
