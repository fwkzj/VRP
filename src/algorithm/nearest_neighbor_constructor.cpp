#include "algorithm/nearest_neighbor_constructor.h"

#include <limits>
#include <stdexcept>
#include <vector>

#include "core/cost.h"

namespace vrp {

Solution NearestNeighborConstructor::build(const Instance& inst, const DistanceMatrix& dm) {
  if (inst.nodes.empty()) {
    throw std::runtime_error("Cannot build initial solution on empty instance.");
  }

  std::vector<bool> served(inst.nodes.size(), false); // True after customer assigned.
  served[static_cast<size_t>(inst.depot_id)] = true;
  int remaining = static_cast<int>(inst.nodes.size()) - 1; // Unserved customer count.
  int vehicle_id = 0;                                      // Incremental route id.

  Solution sol;

  while (remaining > 0) {
    Route route;
    route.vehicle_id = vehicle_id++;
    route.sequence.push_back(inst.depot_id);
    int current = inst.depot_id; // Current last node in route.
    int current_load = 0;        // Current route load.

    while (true) {
      int best_next = -1; // Best feasible unserved customer for this step.
      double best_dist = std::numeric_limits<double>::max();

      for (size_t node_idx = 0; node_idx < inst.nodes.size(); ++node_idx) {
        const int node = static_cast<int>(node_idx);
        if (served[node_idx] || node == inst.depot_id) {
          continue;
        }
        const int demand = inst.nodes[node_idx].demand;
        if (current_load + demand > inst.vehicle_capacity) {
          continue;
        }
        const double d = dm.dist(current, node);
        if (d < best_dist) {
          best_dist = d;
          best_next = node;
        }
      }

      if (best_next == -1) {
        break;
      }

      route.sequence.push_back(best_next); // Extend route by nearest feasible node.
      served[static_cast<size_t>(best_next)] = true;
      current_load += inst.nodes[static_cast<size_t>(best_next)].demand;
      current = best_next;
      --remaining;
    }

    if (route.sequence.size() == 1) {
      throw std::runtime_error(
          "Failed to build feasible route. Check if any customer demand exceeds capacity.");
    }

    route.sequence.push_back(inst.depot_id);
    route.load = current_load;
    route.distance = CostEvaluator::route_distance(route, dm);
    sol.routes.push_back(std::move(route));
  }

  sol.total_distance = CostEvaluator::solution_distance(sol, dm);
  sol.feasible = CostEvaluator::check_solution_feasible(sol, inst);
  return sol;
}

}  // namespace vrp
