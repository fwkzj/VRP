#pragma once

#include <string>

namespace vrp {

// Per-operator counters collected during local search.
struct OperatorStats {
  int calls = 0;         // Number of times operator was attempted.
  int improvements = 0;  // Number of attempts that improved objective.
};

// Aggregate search statistics for one solve run.
struct SearchStats {
  int iterations = 0;             // Total local-search outer-loop iterations.
  int improving_iterations = 0;   // Iterations where any operator improved.

  OperatorStats relocate;         // Stats for relocate operator.
  OperatorStats swap;             // Stats for swap operator.
  OperatorStats two_opt;          // Stats for intra-route 2-opt.
  OperatorStats or_opt;           // Stats for Or-opt segment move.
  OperatorStats two_opt_star;     // Stats for inter-route 2-opt*.
};

// Return operator stats by textual name.
inline const OperatorStats& get_operator_stats(const SearchStats& stats,
                                               const std::string& name) {
  if (name == "relocate") {
    return stats.relocate;
  }
  if (name == "swap") {
    return stats.swap;
  }
  if (name == "two_opt") {
    return stats.two_opt;
  }
  if (name == "or_opt") {
    return stats.or_opt;
  }
  return stats.two_opt_star;
}

}  // namespace vrp
