#include "experiment/evaluator.h"

#include <iomanip>
#include <iostream>
#include <sstream>

namespace vrp {

namespace {

// Convert route load vector to pipe-separated text (for one CSV column).
std::string join_route_loads(const std::vector<int>& loads) {
  std::ostringstream oss;
  for (size_t i = 0; i < loads.size(); ++i) {
    oss << loads[i];
    if (i + 1 < loads.size()) {
      oss << '|';
    }
  }
  return oss.str();
}

}  // namespace

void Evaluator::print_summary(const EvalResult& result, const Solution& solution) {
  // Human-readable solve summary for terminal inspection.
  std::cout << "========== CVRP Solve Summary ==========\n";
  std::cout << "Instance          : " << result.instance_name << '\n';
  std::cout << "Init Constructor  : " << result.init_method << '\n';
  std::cout << "Local Search      : " << result.ls_method << '\n';
  std::cout << "Seed              : " << result.seed << '\n';
  std::cout << "LS Config         : max_iter=" << result.max_iterations
            << ", max_no_improve=" << result.max_no_improve_iterations
            << ", first_improvement=" << (result.first_improvement ? 1 : 0)
            << ", or_opt=" << (result.enable_or_opt ? 1 : 0)
            << ", two_opt_star=" << (result.enable_two_opt_star ? 1 : 0)
            << ", random_op_order=" << (result.randomize_operator_order ? 1 : 0)
            << ", shake=" << result.shake_moves << '\n';
  std::cout << std::fixed << std::setprecision(2);
  std::cout << "Initial Distance  : " << result.initial_distance << '\n';
  std::cout << "Final Distance    : " << result.final_distance << '\n';
  std::cout << "Improvement       : "
            << (result.initial_distance > 1e-9
                    ? (result.initial_distance - result.final_distance) / result.initial_distance * 100.0
                    : 0.0)
            << "%\n";
  std::cout << "Runtime (ms)      : " << result.runtime_ms << '\n';
  std::cout << "Iterations        : " << result.iterations << '\n';
  std::cout << "Feasible          : " << (result.feasible ? "YES" : "NO") << '\n';
  std::cout << "Route Count       : " << solution.routes.size() << '\n';
  std::cout << "Operator Stats    : relocate(" << result.search_stats.relocate.calls << '/'
            << result.search_stats.relocate.improvements << "), swap("
            << result.search_stats.swap.calls << '/' << result.search_stats.swap.improvements
            << "), two_opt(" << result.search_stats.two_opt.calls << '/'
            << result.search_stats.two_opt.improvements << "), or_opt("
            << result.search_stats.or_opt.calls << '/' << result.search_stats.or_opt.improvements
            << "), two_opt_star(" << result.search_stats.two_opt_star.calls << '/'
            << result.search_stats.two_opt_star.improvements << ")\n";
  std::cout << "========================================\n\n";

  // Detailed route-level output.
  for (const auto& route : solution.routes) {
    std::cout << "Vehicle " << route.vehicle_id << " | load=" << route.load
              << " | distance=" << route.distance << " | path: ";
    for (size_t i = 0; i < route.sequence.size(); ++i) {
      std::cout << route.sequence[i];
      if (i + 1 < route.sequence.size()) {
        std::cout << " -> ";
      }
    }
    std::cout << '\n';
  }
}

std::string Evaluator::csv_header() {
  // Keep this order synchronized with to_csv_row().
  return "instance,init,ls,seed,max_iterations,max_no_improve,first_improvement,"
         "enable_or_opt,enable_two_opt_star,or_opt_max_segment_len,randomize_operator_order,shake_moves,"
         "initial_distance,final_distance,improvement_pct,runtime_ms,"
         "iterations,improving_iterations,feasible,route_count,route_loads,"
         "relocate_calls,relocate_improve,swap_calls,swap_improve,two_opt_calls,two_opt_improve,"
         "or_opt_calls,or_opt_improve,two_opt_star_calls,two_opt_star_improve";
}

std::string Evaluator::to_csv_row(const EvalResult& result) {
  // Improvement percentage relative to initial solution.
  const double improvement_pct =
      result.initial_distance > 1e-9
          ? (result.initial_distance - result.final_distance) / result.initial_distance * 100.0
          : 0.0;

  std::ostringstream oss; // CSV row builder.
  oss << result.instance_name << ',' << result.init_method << ',' << result.ls_method << ','
      << result.seed << ',' << result.max_iterations << ',' << result.max_no_improve_iterations
      << ',' << (result.first_improvement ? 1 : 0) << ',' << (result.enable_or_opt ? 1 : 0) << ','
      << (result.enable_two_opt_star ? 1 : 0) << ',' << result.or_opt_max_segment_len << ','
      << (result.randomize_operator_order ? 1 : 0) << ',' << result.shake_moves << ','
      << std::fixed << std::setprecision(2) << result.initial_distance << ',' << result.final_distance
      << ',' << improvement_pct << ',' << result.runtime_ms << ','
      << result.iterations << ',' << result.search_stats.improving_iterations << ','
      << (result.feasible ? "YES" : "NO") << ',' << result.route_loads.size() << ','
      << '"' << join_route_loads(result.route_loads) << '"' << ','
      << result.search_stats.relocate.calls << ',' << result.search_stats.relocate.improvements
      << ',' << result.search_stats.swap.calls << ',' << result.search_stats.swap.improvements << ','
      << result.search_stats.two_opt.calls << ',' << result.search_stats.two_opt.improvements << ','
      << result.search_stats.or_opt.calls << ',' << result.search_stats.or_opt.improvements << ','
      << result.search_stats.two_opt_star.calls << ','
      << result.search_stats.two_opt_star.improvements;
  return oss.str();
}

}  // namespace vrp
