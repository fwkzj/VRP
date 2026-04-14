#pragma once

#include "algorithm/search_stats.h"
#include "core/distance_matrix.h"
#include "core/types.h"

namespace vrp {

// Runtime controls for local-search improvement phase.
struct LocalSearchConfig {
  bool enable_relocate = true;      // Enable relocate neighborhood.
  bool enable_swap = true;          // Enable swap neighborhood.
  bool enable_two_opt = true;       // Enable intra-route 2-opt.
  bool enable_or_opt = true;        // Enable Or-opt segment relocation.
  bool enable_two_opt_star = true;  // Enable inter-route 2-opt*.

  int max_iterations = 400;              // Hard upper bound of LS iterations.
  int max_no_improve_iterations = 120;   // Early-stop threshold for stagnation.
  int or_opt_max_segment_len = 3;        // Max segment length for Or-opt.

  bool first_improvement = true;         // Stop neighborhood scan at first gain.
  bool randomize_operator_order = false; // Shuffle operator order each iteration.
  int shake_moves = 0;                   // Random perturbation moves before LS.
  unsigned int seed = 2026;              // RNG seed for reproducibility.
};

// LocalSearch applies configured neighborhoods until stop conditions are met.
class LocalSearch {
 public:
  explicit LocalSearch(LocalSearchConfig cfg);
  // Improve input solution in place and return detailed search statistics.
  SearchStats improve(Solution& sol, const Instance& inst, const DistanceMatrix& dm) const;

 private:
  // Apply random feasible relocation moves to diversify starting point.
  void apply_random_shake(Solution& sol, const Instance& inst, const DistanceMatrix& dm) const;
  LocalSearchConfig cfg_;  // Search hyper-parameters.
};

}  // namespace vrp
