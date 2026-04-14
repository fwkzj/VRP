#pragma once

#include <string>
#include <vector>

#include "algorithm/search_stats.h"
#include "core/types.h"

namespace vrp {

// EvalResult stores all metrics needed for console output and CSV export.
struct EvalResult {
  std::string instance_name;          // Instance id/name.
  std::string init_method;            // Initial solution method (nn/savings).
  std::string ls_method;              // Local-search mode (none/full).
  unsigned int seed = 0;              // RNG seed used by solver.
  int max_iterations = 0;             // Configured LS max iterations.
  int max_no_improve_iterations = 0;  // Configured stagnation stop threshold.
  bool first_improvement = true;      // Whether first-improvement strategy is used.
  bool enable_or_opt = true;          // Whether Or-opt is enabled.
  bool enable_two_opt_star = true;    // Whether 2-opt* is enabled.
  int or_opt_max_segment_len = 3;     // Max segment length for Or-opt.
  bool randomize_operator_order = false; // Whether operator order was shuffled.
  int shake_moves = 0;                // Number of pre-LS shake moves.
  double initial_distance = 0.0;      // Objective before local search.
  double final_distance = 0.0;        // Objective after local search.
  double runtime_ms = 0.0;            // End-to-end runtime in milliseconds.
  int iterations = 0;                 // Actual LS iterations executed.
  bool feasible = false;              // Final solution feasibility flag.
  SearchStats search_stats;           // Operator-level search counters.
  std::vector<int> route_loads;       // Load per route for capacity diagnostics.
};

// Evaluator renders metrics as human-readable summary and CSV rows.
class Evaluator {
 public:
  // Print solve summary and route details to stdout.
  static void print_summary(const EvalResult& result, const Solution& solution);
  // Return CSV header line matching to_csv_row order.
  static std::string csv_header();
  // Serialize one EvalResult into CSV row.
  static std::string to_csv_row(const EvalResult& result);
};

}  // namespace vrp
