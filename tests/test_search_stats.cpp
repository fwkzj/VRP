#include <cassert>
#include <iostream>

#include "algorithm/local_search.h"
#include "algorithm/savings_constructor.h"
#include "core/distance_matrix.h"
#include "io/cvrplib_parser.h"

int main() {
  const auto inst = vrp::CVRPLIBParser::parse_file("data/samples/toy_21.vrp");
  const vrp::DistanceMatrix dm(inst);

  vrp::SavingsConstructor ctor;
  vrp::Solution sol = ctor.build(inst, dm);

  vrp::LocalSearchConfig cfg;
  cfg.max_iterations = 80;
  cfg.max_no_improve_iterations = 30;
  cfg.enable_or_opt = true;
  cfg.enable_two_opt_star = true;
  cfg.first_improvement = true;
  cfg.seed = 2026;
  cfg.shake_moves = 1;
  cfg.randomize_operator_order = true;

  const double before = sol.total_distance;
  vrp::LocalSearch ls(cfg);
  const vrp::SearchStats stats = ls.improve(sol, inst, dm);

  assert(stats.iterations >= 1);
  assert(stats.relocate.calls + stats.swap.calls + stats.two_opt.calls + stats.or_opt.calls +
             stats.two_opt_star.calls >=
         stats.iterations);
  assert(sol.feasible);
  assert(sol.total_distance <= before + 1e-6);

  std::cout << "test_search_stats passed\n";
  return 0;
}
