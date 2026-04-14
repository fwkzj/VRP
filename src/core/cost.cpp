#include "core/cost.h"

#include <unordered_set>
#include <vector>

namespace vrp {

double CostEvaluator::route_distance(const Route& route, const DistanceMatrix& dm) {
  if (route.sequence.size() < 2) {
    return 0.0;
  }
  double total = 0.0; // Accumulated edge distance along route sequence.
  for (size_t i = 1; i < route.sequence.size(); ++i) {
    total += dm.dist(route.sequence[i - 1], route.sequence[i]);
  }
  return total;
}

double CostEvaluator::solution_distance(Solution& sol, const DistanceMatrix& dm) {
  double total = 0.0; // Sum of route distances.
  for (auto& route : sol.routes) {
    route.distance = route_distance(route, dm);
    total += route.distance;
  }
  sol.total_distance = total;
  return total;
}

int CostEvaluator::route_load(const Route& route, const Instance& inst) {
  int load = 0; // Total customer demand on this route.
  for (const int node_id : route.sequence) {
    if (node_id == inst.depot_id) {
      continue;
    }
    load += inst.nodes[static_cast<size_t>(node_id)].demand;
  }
  return load;
}

bool CostEvaluator::check_capacity(const Route& route, const Instance& inst) {
  return route_load(route, inst) <= inst.vehicle_capacity;
}

bool CostEvaluator::check_solution_feasible(const Solution& sol, const Instance& inst) {
  if (inst.nodes.empty()) {
    return false;
  }
  std::vector<int> visited(inst.nodes.size(), 0); // Visit count for each node id.
  visited[static_cast<size_t>(inst.depot_id)] = 1;

  // Validate per-route structural and capacity constraints.
  for (const auto& route : sol.routes) {
    if (route.sequence.size() < 2) {
      return false;
    }
    if (route.sequence.front() != inst.depot_id || route.sequence.back() != inst.depot_id) {
      return false;
    }
    if (!check_capacity(route, inst)) {
      return false;
    }
    for (size_t i = 1; i + 1 < route.sequence.size(); ++i) {
      const int node_id = route.sequence[i];
      if (node_id == inst.depot_id) {
        return false;
      }
      if (node_id < 0 || node_id >= static_cast<int>(inst.nodes.size())) {
        return false;
      }
      visited[static_cast<size_t>(node_id)] += 1; // Count customer visits.
    }
  }

  // Each customer must be served exactly once.
  for (size_t i = 1; i < visited.size(); ++i) {
    if (visited[i] != 1) {
      return false;
    }
  }
  return true;
}

}  // namespace vrp
