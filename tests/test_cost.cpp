#include <cassert>
#include <iostream>

#include "core/cost.h"
#include "core/distance_matrix.h"
#include "io/cvrplib_parser.h"

int main() {
  const auto inst = vrp::CVRPLIBParser::parse_file("data/samples/toy_21.vrp");
  const vrp::DistanceMatrix dm(inst);

  vrp::Route r;
  r.vehicle_id = 0;
  r.sequence = {0, 1, 2, 0};
  r.load = vrp::CostEvaluator::route_load(r, inst);
  r.distance = vrp::CostEvaluator::route_distance(r, dm);

  assert(r.load == inst.nodes[1].demand + inst.nodes[2].demand);
  assert(r.distance > 0.0);
  assert(vrp::CostEvaluator::check_capacity(r, inst));
  std::cout << "test_cost passed\n";
  return 0;
}
