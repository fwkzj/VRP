#include "algorithm/local_search.h"

#include <algorithm>
#include <functional>
#include <random>
#include <utility>
#include <vector>

#include "algorithm/neighborhood_operators.h"
#include "core/cost.h"

namespace vrp {

namespace {

enum class OperatorId {
  Relocate = 0,
  Swap = 1,
  TwoOpt = 2,
  OrOpt = 3,
  TwoOptStar = 4,
};

struct OperatorEntry {
  OperatorId id;
  bool enabled = false;
  std::function<bool()> run;
};

OperatorStats& stats_for_operator(SearchStats& stats, const OperatorId id) {
  switch (id) {
    case OperatorId::Relocate:
      return stats.relocate;
    case OperatorId::Swap:
      return stats.swap;
    case OperatorId::TwoOpt:
      return stats.two_opt;
    case OperatorId::OrOpt:
      return stats.or_opt;
    case OperatorId::TwoOptStar:
      return stats.two_opt_star;
  }
  return stats.two_opt_star;
}

std::vector<int> build_operator_order(const std::vector<OperatorEntry>& operators) {
  std::vector<int> order;
  order.reserve(operators.size());
  for (int i = 0; i < static_cast<int>(operators.size()); ++i) {
    if (operators[static_cast<size_t>(i)].enabled) {
      order.push_back(i);
    }
  }
  return order;
}

// Keep route load/distance synchronized after a shake move.
void refresh_route_metrics(Route& route, const Instance& inst, const DistanceMatrix& dm) {
  route.load = CostEvaluator::route_load(route, inst);
  route.distance = CostEvaluator::route_distance(route, dm);
}

}  // namespace

LocalSearch::LocalSearch(LocalSearchConfig cfg) : cfg_(std::move(cfg)) {}

SearchStats LocalSearch::improve(Solution& sol, const Instance& inst, const DistanceMatrix& dm) const {
  SearchStats stats;

  // Optional diversification before deterministic improvement loop.
  if (cfg_.shake_moves > 0) {
    apply_random_shake(sol, inst, dm);
    CostEvaluator::solution_distance(sol, dm);
  }

  std::mt19937 rng(cfg_.seed); // RNG used for randomized operator order.

  // Build neighborhood list once; each entry owns one operator callback.
  std::vector<OperatorEntry> operators;
  operators.reserve(5);
  operators.push_back({OperatorId::Relocate, cfg_.enable_relocate,
                       [&]() {
                         return NeighborhoodOperators::apply_relocate(sol, inst, dm,
                                                                      cfg_.first_improvement);
                       }});
  operators.push_back({OperatorId::Swap, cfg_.enable_swap,
                       [&]() {
                         return NeighborhoodOperators::apply_swap(sol, inst, dm,
                                                                  cfg_.first_improvement);
                       }});
  operators.push_back({OperatorId::TwoOpt, cfg_.enable_two_opt,
                       [&]() {
                         return NeighborhoodOperators::apply_two_opt(sol, inst, dm,
                                                                     cfg_.first_improvement);
                       }});
  operators.push_back({OperatorId::OrOpt, cfg_.enable_or_opt,
                       [&]() {
                         return NeighborhoodOperators::apply_or_opt(
                             sol, inst, dm, cfg_.first_improvement, cfg_.or_opt_max_segment_len);
                       }});
  operators.push_back({OperatorId::TwoOptStar, cfg_.enable_two_opt_star,
                       [&]() {
                         return NeighborhoodOperators::apply_two_opt_star(sol, inst, dm,
                                                                          cfg_.first_improvement);
                       }});

  std::vector<int> base_order = build_operator_order(operators); // Enabled operators only.
  if (base_order.empty()) {
    sol.feasible = CostEvaluator::check_solution_feasible(sol, inst);
    return stats;
  }

  int no_improve_rounds = 0; // Consecutive iterations without improvement.
  for (int iter = 0; iter < cfg_.max_iterations; ++iter) {
    ++stats.iterations;

    std::vector<int> order = base_order; // Copy because order may be shuffled.
    if (cfg_.randomize_operator_order) {
      std::shuffle(order.begin(), order.end(), rng);
    }

    bool improved = false; // True when any operator improves in current iteration.
    for (const int idx : order) {
      auto& op = operators[static_cast<size_t>(idx)];
      auto& op_stats = stats_for_operator(stats, op.id);
      ++op_stats.calls;
      if (op.run()) {
        ++op_stats.improvements;
        improved = true;
        break;
      }
    }

    if (improved) {
      ++stats.improving_iterations;
      no_improve_rounds = 0;
    } else {
      ++no_improve_rounds;
      if (no_improve_rounds >= cfg_.max_no_improve_iterations) {
        break;
      }
    }
  }

  CostEvaluator::solution_distance(sol, dm);
  sol.feasible = CostEvaluator::check_solution_feasible(sol, inst);
  return stats;
}

void LocalSearch::apply_random_shake(Solution& sol, const Instance& inst,
                                     const DistanceMatrix& dm) const {
  std::mt19937 rng(cfg_.seed);
  int applied = 0; // Count of successful shake moves.
  int guard = 0;   // Safety counter to avoid long loops on tight instances.

  while (applied < cfg_.shake_moves && guard < cfg_.shake_moves * 20) {
    ++guard;
    if (sol.routes.empty()) {
      break;
    }

    std::uniform_int_distribution<int> route_dist(0, static_cast<int>(sol.routes.size()) - 1);
    const int rf = route_dist(rng); // Source route index.

    auto& from = sol.routes[static_cast<size_t>(rf)];
    if (from.sequence.size() <= 3) {
      continue;
    }

    std::uniform_int_distribution<int> from_pos_dist(1, static_cast<int>(from.sequence.size()) - 2);
    const int from_pos = from_pos_dist(rng); // Position of moved customer.
    const int customer = from.sequence[static_cast<size_t>(from_pos)];
    const int demand = inst.nodes[static_cast<size_t>(customer)].demand;

    const int rt = route_dist(rng); // Target route index.
    auto& to = sol.routes[static_cast<size_t>(rt)];
    if (rf != rt && to.load + demand > inst.vehicle_capacity) {
      continue;
    }

    std::uniform_int_distribution<int> insert_dist(1, static_cast<int>(to.sequence.size()) - 1);
    int insert_pos = insert_dist(rng); // Insertion index in target route sequence.

    if (rf == rt) {
      if (insert_pos == from_pos || insert_pos == from_pos + 1) {
        continue;
      }
      const int node = from.sequence[static_cast<size_t>(from_pos)];
      from.sequence.erase(from.sequence.begin() + from_pos);
      if (insert_pos > from_pos) {
        --insert_pos;
      }
      from.sequence.insert(from.sequence.begin() + insert_pos, node);
      refresh_route_metrics(from, inst, dm);
    } else {
      const int node = from.sequence[static_cast<size_t>(from_pos)];
      from.sequence.erase(from.sequence.begin() + from_pos);
      to.sequence.insert(to.sequence.begin() + insert_pos, node);
      refresh_route_metrics(from, inst, dm);
      refresh_route_metrics(to, inst, dm);
    }
    ++applied;
  }
}

}  // namespace vrp
