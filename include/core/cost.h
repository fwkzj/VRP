#pragma once

#include "core/distance_matrix.h"
#include "core/types.h"

namespace vrp {

// CostEvaluator centralizes distance, load and feasibility calculations.
class CostEvaluator {
 public:
  // Compute one route distance using route sequence.
  static double route_distance(const Route& route, const DistanceMatrix& dm);
  // Recompute each route distance and return total solution distance.
  static double solution_distance(Solution& sol, const DistanceMatrix& dm);
  // Compute total demand of customers in the route.
  static int route_load(const Route& route, const Instance& inst);
  // Check whether route load <= vehicle capacity.
  static bool check_capacity(const Route& route, const Instance& inst);
  // Verify full CVRP feasibility:
  // 1) each route starts/ends at depot
  // 2) no customer duplicated or missing
  // 3) each route respects capacity
  static bool check_solution_feasible(const Solution& sol, const Instance& inst);
};

}  // namespace vrp
