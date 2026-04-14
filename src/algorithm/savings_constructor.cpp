#include "algorithm/savings_constructor.h"

#include <algorithm>
#include <stdexcept>
#include <vector>

#include "core/cost.h"

namespace vrp {

namespace {

// Pairwise saving candidate for Clarke-Wright merge.
struct Saving {
  int i = -1;          // First customer id.
  int j = -1;          // Second customer id.
  double value = 0.0;  // Saving(i, j) = d(0,i) + d(0,j) - d(i,j).
};

// Temporary mutable route used during merge process.
struct WorkRoute {
  std::vector<int> seq;  // Route sequence (with depot at both ends).
  int load = 0;          // Total demand of route.
  bool active = true;    // False when route is merged into another route.
};

// Check whether node appears at the first customer position.
bool is_head(const std::vector<int>& seq, const int node) {
  return seq.size() >= 3 && seq[1] == node;
}

// Check whether node appears at the last customer position.
bool is_tail(const std::vector<int>& seq, const int node) {
  return seq.size() >= 3 && seq[seq.size() - 2] == node;
}

// Reverse customer order while keeping depot fixed at both ends.
void reverse_inner(std::vector<int>& seq) {
  if (seq.size() <= 3) {
    return;
  }
  std::reverse(seq.begin() + 1, seq.end() - 1);
}

}  // namespace

Solution SavingsConstructor::build(const Instance& inst, const DistanceMatrix& dm) {
  if (inst.nodes.size() <= 1) {
    throw std::runtime_error("Instance should contain at least one customer.");
  }

  std::vector<WorkRoute> routes; // One singleton route per customer initially.
  routes.reserve(inst.nodes.size() - 1);
  std::vector<int> route_of(inst.nodes.size(), -1); // Map customer -> current route index.

  for (int customer = 1; customer < static_cast<int>(inst.nodes.size()); ++customer) {
    const int demand = inst.nodes[static_cast<size_t>(customer)].demand;
    if (demand > inst.vehicle_capacity) {
      throw std::runtime_error("Customer demand exceeds vehicle capacity.");
    }
    WorkRoute route;
    route.seq = {inst.depot_id, customer, inst.depot_id};
    route.load = demand;
    route.active = true;
    route_of[static_cast<size_t>(customer)] = static_cast<int>(routes.size());
    routes.push_back(std::move(route));
  }

  std::vector<Saving> savings; // All pairwise savings sorted descending.
  savings.reserve((inst.nodes.size() - 1) * (inst.nodes.size() - 2) / 2);
  for (int i = 1; i < static_cast<int>(inst.nodes.size()); ++i) {
    for (int j = i + 1; j < static_cast<int>(inst.nodes.size()); ++j) {
      const double value = dm.dist(inst.depot_id, i) + dm.dist(inst.depot_id, j) - dm.dist(i, j);
      savings.push_back({i, j, value});
    }
  }
  std::sort(savings.begin(), savings.end(),
            [](const Saving& a, const Saving& b) { return a.value > b.value; });

  // Greedily apply best available feasible merge by descending savings.
  for (const auto& s : savings) {
    const int i = s.i;
    const int j = s.j;
    const int ri = route_of[static_cast<size_t>(i)];
    const int rj = route_of[static_cast<size_t>(j)];
    if (ri < 0 || rj < 0 || ri == rj) {
      continue;
    }
    auto& route_i = routes[static_cast<size_t>(ri)];
    auto& route_j = routes[static_cast<size_t>(rj)];
    if (!route_i.active || !route_j.active) {
      continue;
    }
    if (route_i.load + route_j.load > inst.vehicle_capacity) {
      continue;
    }

    if (!is_head(route_i.seq, i) && !is_tail(route_i.seq, i)) {
      continue;
    }
    if (!is_head(route_j.seq, j) && !is_tail(route_j.seq, j)) {
      continue;
    }

    if (is_head(route_i.seq, i) && !is_tail(route_i.seq, i)) {
      reverse_inner(route_i.seq);
    }
    if (is_tail(route_j.seq, j) && !is_head(route_j.seq, j)) {
      reverse_inner(route_j.seq);
    }
    if (!is_tail(route_i.seq, i) || !is_head(route_j.seq, j)) {
      continue;
    }

    route_i.seq.pop_back(); // Remove ending depot of i-route before concatenation.
    route_i.seq.insert(route_i.seq.end(), route_j.seq.begin() + 1, route_j.seq.end());
    route_i.load += route_j.load;
    route_j.active = false;

    // Update route ownership for customers moved from j-route into i-route.
    for (size_t p = 1; p + 1 < route_j.seq.size(); ++p) {
      route_of[static_cast<size_t>(route_j.seq[p])] = ri;
    }
  }

  Solution sol;
  int vehicle_id = 0;
  for (auto& wr : routes) {
    if (!wr.active) {
      continue;
    }
    Route r;
    r.vehicle_id = vehicle_id++;
    r.sequence = std::move(wr.seq);
    r.load = wr.load;
    r.distance = CostEvaluator::route_distance(r, dm);
    sol.routes.push_back(std::move(r));
  }

  sol.total_distance = CostEvaluator::solution_distance(sol, dm);
  sol.feasible = CostEvaluator::check_solution_feasible(sol, inst);
  return sol;
}

}  // namespace vrp
