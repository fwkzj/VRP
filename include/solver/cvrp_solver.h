#pragma once

#include <memory>

#include "algorithm/initial_solution.h"
#include "algorithm/local_search.h"
#include "algorithm/search_stats.h"
#include "core/types.h"

namespace vrp {

// Output bundle from one solve run.
struct SolveOutput {
  Solution initial;         // Solution directly from constructor heuristic.
  Solution improved;        // Solution after local-search improvement.
  SearchStats search_stats; // Iteration/operator metrics from local search.
};

// CVRPSolver composes initial constructor + local search into one pipeline.
class CVRPSolver {
 public:
  // constructor: ownership of initial constructor strategy.
  // local_search: configured local-search engine.
  CVRPSolver(std::unique_ptr<IInitialConstructor> constructor, LocalSearch local_search);
  // Solve one instance and return both initial and improved solutions.
  SolveOutput solve(const Instance& inst) const;

 private:
  std::unique_ptr<IInitialConstructor> constructor_; // Initial solution strategy.
  LocalSearch local_search_;                         // Improvement strategy.
};

}  // namespace vrp
