#include <cassert>
#include <iostream>

#include "algorithm/local_search.h"
#include "algorithm/nearest_neighbor_constructor.h"
#include "core/distance_matrix.h"
#include "io/cvrplib_parser.h"

int main() {
  const auto inst = vrp::CVRPLIBParser::parse_file("data/samples/toy_21.vrp");
  const vrp::DistanceMatrix dm(inst);

  vrp::NearestNeighborConstructor nn;
  vrp::Solution sol = nn.build(inst, dm);
  const double before = sol.total_distance;

  vrp::LocalSearchConfig cfg;
  cfg.max_iterations = 50;
  cfg.first_improvement = true;

  vrp::LocalSearch ls(cfg);
  ls.improve(sol, inst, dm);

  assert(sol.feasible);
  assert(sol.total_distance <= before + 1e-6);
  std::cout << "test_operators passed\n";
  return 0;
}
