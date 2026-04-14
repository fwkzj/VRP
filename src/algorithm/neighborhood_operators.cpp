#include "algorithm/neighborhood_operators.h"

#include <algorithm>
#include <limits>
#include <numeric>
#include <vector>

#include "core/cost.h"

namespace vrp {

namespace {

// Recompute one route load/distance after in-place sequence changes.
void refresh_route(Route& route, const Instance& inst, const DistanceMatrix& dm) {
  route.load = CostEvaluator::route_load(route, inst);
  route.distance = CostEvaluator::route_distance(route, dm);
}

// Remove empty routes and reassign consecutive vehicle ids.
void compact_routes(Solution& sol) {
  std::vector<Route> filtered;
  filtered.reserve(sol.routes.size());
  for (auto& route : sol.routes) {
    if (route.sequence.size() > 2) {
      filtered.push_back(std::move(route));
    }
  }
  for (size_t i = 0; i < filtered.size(); ++i) {
    filtered[i].vehicle_id = static_cast<int>(i);
  }
  sol.routes = std::move(filtered);
}

}  // namespace

bool NeighborhoodOperators::apply_relocate(Solution& sol, const Instance& inst,
                                           const DistanceMatrix& dm, const bool first_improvement) {
  // Candidate stores one improving relocate move.
  struct Candidate {
    int from_route = -1;
    int from_pos = -1;
    int to_route = -1;
    int insert_pos = -1;
    double delta = 0.0;
  };

  Candidate best;
  bool found = false;
  const double base = sol.total_distance; // Current objective used for delta calculation.

  for (int rf = 0; rf < static_cast<int>(sol.routes.size()); ++rf) {
    const auto& r_from = sol.routes[static_cast<size_t>(rf)];
    for (int i = 1; i + 1 < static_cast<int>(r_from.sequence.size()); ++i) {
      const int customer = r_from.sequence[static_cast<size_t>(i)];
      const int demand = inst.nodes[static_cast<size_t>(customer)].demand;

      for (int rt = 0; rt < static_cast<int>(sol.routes.size()); ++rt) {
        const auto& r_to = sol.routes[static_cast<size_t>(rt)];
        for (int ins = 1; ins < static_cast<int>(r_to.sequence.size()); ++ins) {
          if (rf == rt && (ins == i || ins == i + 1)) {
            continue;
          }

          Solution candidate_sol = sol; // Copy-on-evaluate version (correctness first).
          if (rf == rt) {
            auto& route = candidate_sol.routes[static_cast<size_t>(rf)];
            const int node = route.sequence[static_cast<size_t>(i)];
            route.sequence.erase(route.sequence.begin() + i);
            int new_pos = ins;
            if (new_pos > i) {
              --new_pos;
            }
            route.sequence.insert(route.sequence.begin() + new_pos, node);
            refresh_route(route, inst, dm);
          } else {
            auto& from = candidate_sol.routes[static_cast<size_t>(rf)];
            auto& to = candidate_sol.routes[static_cast<size_t>(rt)];
            if (to.load + demand > inst.vehicle_capacity) {
              continue;
            }
            const int node = from.sequence[static_cast<size_t>(i)];
            from.sequence.erase(from.sequence.begin() + i);
            to.sequence.insert(to.sequence.begin() + ins, node);
            refresh_route(from, inst, dm);
            refresh_route(to, inst, dm);
          }

          compact_routes(candidate_sol);
          const double new_cost = CostEvaluator::solution_distance(candidate_sol, dm);
          const double delta = new_cost - base;
          if (delta < -1e-9 && (!found || delta < best.delta)) {
            best = {rf, i, rt, ins, delta};
            found = true;
            if (first_improvement) {
              goto APPLY_RELOCATE;
            }
          }
        }
      }
    }
  }

APPLY_RELOCATE:
  if (!found) {
    return false;
  }

  if (best.from_route == best.to_route) {
    auto& route = sol.routes[static_cast<size_t>(best.from_route)];
    const int node = route.sequence[static_cast<size_t>(best.from_pos)];
    route.sequence.erase(route.sequence.begin() + best.from_pos);
    int new_pos = best.insert_pos;
    if (new_pos > best.from_pos) {
      --new_pos;
    }
    route.sequence.insert(route.sequence.begin() + new_pos, node);
    refresh_route(route, inst, dm);
  } else {
    auto& from = sol.routes[static_cast<size_t>(best.from_route)];
    auto& to = sol.routes[static_cast<size_t>(best.to_route)];
    const int node = from.sequence[static_cast<size_t>(best.from_pos)];
    from.sequence.erase(from.sequence.begin() + best.from_pos);
    to.sequence.insert(to.sequence.begin() + best.insert_pos, node);
    refresh_route(from, inst, dm);
    refresh_route(to, inst, dm);
  }

  compact_routes(sol);
  CostEvaluator::solution_distance(sol, dm);
  return true;
}

bool NeighborhoodOperators::apply_swap(Solution& sol, const Instance& inst, const DistanceMatrix& dm,
                                       const bool first_improvement) {
  // Candidate stores one improving swap move.
  struct Candidate {
    int r1 = -1;
    int p1 = -1;
    int r2 = -1;
    int p2 = -1;
    double delta = 0.0;
  };

  Candidate best;
  bool found = false;
  const double base = sol.total_distance; // Current objective baseline.

  for (int r1 = 0; r1 < static_cast<int>(sol.routes.size()); ++r1) {
    for (int p1 = 1; p1 + 1 < static_cast<int>(sol.routes[static_cast<size_t>(r1)].sequence.size());
         ++p1) {
      const int c1 = sol.routes[static_cast<size_t>(r1)].sequence[static_cast<size_t>(p1)];
      const int d1 = inst.nodes[static_cast<size_t>(c1)].demand;
      for (int r2 = r1; r2 < static_cast<int>(sol.routes.size()); ++r2) {
        const int start_p2 = (r1 == r2) ? p1 + 1 : 1;
        for (int p2 = start_p2;
             p2 + 1 < static_cast<int>(sol.routes[static_cast<size_t>(r2)].sequence.size()); ++p2) {
          const int c2 = sol.routes[static_cast<size_t>(r2)].sequence[static_cast<size_t>(p2)];
          const int d2 = inst.nodes[static_cast<size_t>(c2)].demand;

          if (r1 != r2) {
            const int new_load_1 = sol.routes[static_cast<size_t>(r1)].load - d1 + d2;
            const int new_load_2 = sol.routes[static_cast<size_t>(r2)].load - d2 + d1;
            if (new_load_1 > inst.vehicle_capacity || new_load_2 > inst.vehicle_capacity) {
              continue;
            }
          }

          Solution candidate_sol = sol;
          auto& route1 = candidate_sol.routes[static_cast<size_t>(r1)];
          auto& route2 = candidate_sol.routes[static_cast<size_t>(r2)];
          std::swap(route1.sequence[static_cast<size_t>(p1)], route2.sequence[static_cast<size_t>(p2)]);
          refresh_route(route1, inst, dm);
          if (r1 != r2) {
            refresh_route(route2, inst, dm);
          }
          const double new_cost = CostEvaluator::solution_distance(candidate_sol, dm);
          const double delta = new_cost - base;
          if (delta < -1e-9 && (!found || delta < best.delta)) {
            best = {r1, p1, r2, p2, delta};
            found = true;
            if (first_improvement) {
              goto APPLY_SWAP;
            }
          }
        }
      }
    }
  }

APPLY_SWAP:
  if (!found) {
    return false;
  }

  auto& route1 = sol.routes[static_cast<size_t>(best.r1)];
  auto& route2 = sol.routes[static_cast<size_t>(best.r2)];
  std::swap(route1.sequence[static_cast<size_t>(best.p1)], route2.sequence[static_cast<size_t>(best.p2)]);
  refresh_route(route1, inst, dm);
  if (best.r1 != best.r2) {
    refresh_route(route2, inst, dm);
  }
  CostEvaluator::solution_distance(sol, dm);
  return true;
}

bool NeighborhoodOperators::apply_two_opt(Solution& sol, const Instance& inst, const DistanceMatrix& dm,
                                          const bool first_improvement) {
  // Candidate stores one improving 2-opt reversal.
  struct Candidate {
    int route = -1;
    int left = -1;
    int right = -1;
    double delta = 0.0;
  };

  Candidate best;
  bool found = false;
  const double base = sol.total_distance; // Current objective baseline.

  for (int r = 0; r < static_cast<int>(sol.routes.size()); ++r) {
    const auto& route = sol.routes[static_cast<size_t>(r)];
    if (route.sequence.size() < 5) {
      continue;
    }
    for (int i = 1; i + 2 < static_cast<int>(route.sequence.size()); ++i) {
      for (int j = i + 1; j + 1 < static_cast<int>(route.sequence.size()); ++j) {
        Solution candidate_sol = sol;
        auto& cand_route = candidate_sol.routes[static_cast<size_t>(r)];
        std::reverse(cand_route.sequence.begin() + i, cand_route.sequence.begin() + j + 1);
        refresh_route(cand_route, inst, dm);
        const double new_cost = CostEvaluator::solution_distance(candidate_sol, dm);
        const double delta = new_cost - base;
        if (delta < -1e-9 && (!found || delta < best.delta)) {
          best = {r, i, j, delta};
          found = true;
          if (first_improvement) {
            goto APPLY_2OPT;
          }
        }
      }
    }
  }

APPLY_2OPT:
  if (!found) {
    return false;
  }

  auto& route = sol.routes[static_cast<size_t>(best.route)];
  std::reverse(route.sequence.begin() + best.left, route.sequence.begin() + best.right + 1);
  refresh_route(route, inst, dm);
  CostEvaluator::solution_distance(sol, dm);
  return true;
}

bool NeighborhoodOperators::apply_or_opt(Solution& sol, const Instance& inst, const DistanceMatrix& dm,
                                         const bool first_improvement,
                                         const int max_segment_len) {
  // Candidate stores one improving segment relocation move.
  struct Candidate {
    int from_route = -1;
    int from_start = -1;
    int seg_len = 1;
    int to_route = -1;
    int insert_pos = -1;
    double delta = 0.0;
  };

  Candidate best;
  bool found = false;
  const double base = sol.total_distance; // Current objective baseline.

  const int seg_upper = std::max(1, max_segment_len); // Runtime guard on segment length.

  for (int rf = 0; rf < static_cast<int>(sol.routes.size()); ++rf) {
    const auto& route_from = sol.routes[static_cast<size_t>(rf)];
    const int customer_count = static_cast<int>(route_from.sequence.size()) - 2;
    for (int seg_len = 2; seg_len <= seg_upper; ++seg_len) {
      if (customer_count < seg_len) {
        continue;
      }
      for (int start = 1; start + seg_len - 1 < static_cast<int>(route_from.sequence.size()) - 1;
           ++start) {
        int seg_demand = 0;
        for (int p = start; p < start + seg_len; ++p) {
          seg_demand += inst.nodes[static_cast<size_t>(route_from.sequence[static_cast<size_t>(p)])].demand;
        }

        for (int rt = 0; rt < static_cast<int>(sol.routes.size()); ++rt) {
          const auto& route_to = sol.routes[static_cast<size_t>(rt)];
          for (int ins = 1; ins < static_cast<int>(route_to.sequence.size()); ++ins) {
            if (rf == rt) {
              if (ins >= start && ins <= start + seg_len) {
                continue;
              }
            } else {
              if (route_to.load + seg_demand > inst.vehicle_capacity) {
                continue;
              }
            }

            Solution candidate_sol = sol;
            auto& from = candidate_sol.routes[static_cast<size_t>(rf)];
            auto& to = candidate_sol.routes[static_cast<size_t>(rt)];

            const auto seg_begin = from.sequence.begin() + start;
            const auto seg_end = from.sequence.begin() + start + seg_len;
            std::vector<int> segment(seg_begin, seg_end);
            from.sequence.erase(seg_begin, seg_end);

            int insert_pos = ins;
            if (rf == rt && insert_pos > start) {
              insert_pos -= seg_len;
            }
            to.sequence.insert(to.sequence.begin() + insert_pos, segment.begin(), segment.end());

            refresh_route(from, inst, dm);
            if (rf != rt) {
              refresh_route(to, inst, dm);
            }

            compact_routes(candidate_sol);
            const double new_cost = CostEvaluator::solution_distance(candidate_sol, dm);
            const double delta = new_cost - base;
            if (delta < -1e-9 && (!found || delta < best.delta)) {
              best = {rf, start, seg_len, rt, ins, delta};
              found = true;
              if (first_improvement) {
                goto APPLY_OR_OPT;
              }
            }
          }
        }
      }
    }
  }

APPLY_OR_OPT:
  if (!found) {
    return false;
  }

  auto& from = sol.routes[static_cast<size_t>(best.from_route)];
  auto& to = sol.routes[static_cast<size_t>(best.to_route)];
  const auto seg_begin = from.sequence.begin() + best.from_start;
  const auto seg_end = from.sequence.begin() + best.from_start + best.seg_len;
  std::vector<int> segment(seg_begin, seg_end);
  from.sequence.erase(seg_begin, seg_end);

  int insert_pos = best.insert_pos;
  if (best.from_route == best.to_route && insert_pos > best.from_start) {
    insert_pos -= best.seg_len;
  }
  to.sequence.insert(to.sequence.begin() + insert_pos, segment.begin(), segment.end());

  refresh_route(from, inst, dm);
  if (best.from_route != best.to_route) {
    refresh_route(to, inst, dm);
  }
  compact_routes(sol);
  CostEvaluator::solution_distance(sol, dm);
  return true;
}

bool NeighborhoodOperators::apply_two_opt_star(Solution& sol, const Instance& inst,
                                                const DistanceMatrix& dm,
                                                const bool first_improvement) {
  // Candidate stores one improving inter-route suffix exchange.
  struct Candidate {
    int r1 = -1;
    int cut1 = -1;
    int r2 = -1;
    int cut2 = -1;
    double delta = 0.0;
  };

  Candidate best;
  bool found = false;
  const double base = sol.total_distance; // Current objective baseline.

  for (int r1 = 0; r1 < static_cast<int>(sol.routes.size()); ++r1) {
    for (int r2 = r1 + 1; r2 < static_cast<int>(sol.routes.size()); ++r2) {
      const auto& route1 = sol.routes[static_cast<size_t>(r1)];
      const auto& route2 = sol.routes[static_cast<size_t>(r2)];
      if (route1.sequence.size() < 4 || route2.sequence.size() < 4) {
        continue;
      }

      for (int cut1 = 1; cut1 + 1 < static_cast<int>(route1.sequence.size()); ++cut1) {
        for (int cut2 = 1; cut2 + 1 < static_cast<int>(route2.sequence.size()); ++cut2) {
          Solution candidate_sol = sol;
          auto& cand_r1 = candidate_sol.routes[static_cast<size_t>(r1)];
          auto& cand_r2 = candidate_sol.routes[static_cast<size_t>(r2)];

          std::vector<int> prefix1(cand_r1.sequence.begin(), cand_r1.sequence.begin() + cut1 + 1);
          std::vector<int> suffix1(cand_r1.sequence.begin() + cut1 + 1, cand_r1.sequence.end());
          std::vector<int> prefix2(cand_r2.sequence.begin(), cand_r2.sequence.begin() + cut2 + 1);
          std::vector<int> suffix2(cand_r2.sequence.begin() + cut2 + 1, cand_r2.sequence.end());

          prefix1.insert(prefix1.end(), suffix2.begin(), suffix2.end());
          prefix2.insert(prefix2.end(), suffix1.begin(), suffix1.end());

          cand_r1.sequence = std::move(prefix1);
          cand_r2.sequence = std::move(prefix2);

          refresh_route(cand_r1, inst, dm);
          refresh_route(cand_r2, inst, dm);

          if (cand_r1.load > inst.vehicle_capacity || cand_r2.load > inst.vehicle_capacity) {
            continue;
          }

          compact_routes(candidate_sol);
          const double new_cost = CostEvaluator::solution_distance(candidate_sol, dm);
          const double delta = new_cost - base;
          if (delta < -1e-9 && (!found || delta < best.delta)) {
            best = {r1, cut1, r2, cut2, delta};
            found = true;
            if (first_improvement) {
              goto APPLY_2OPT_STAR;
            }
          }
        }
      }
    }
  }

APPLY_2OPT_STAR:
  if (!found) {
    return false;
  }

  auto& route1 = sol.routes[static_cast<size_t>(best.r1)];
  auto& route2 = sol.routes[static_cast<size_t>(best.r2)];

  std::vector<int> prefix1(route1.sequence.begin(), route1.sequence.begin() + best.cut1 + 1);
  std::vector<int> suffix1(route1.sequence.begin() + best.cut1 + 1, route1.sequence.end());
  std::vector<int> prefix2(route2.sequence.begin(), route2.sequence.begin() + best.cut2 + 1);
  std::vector<int> suffix2(route2.sequence.begin() + best.cut2 + 1, route2.sequence.end());

  prefix1.insert(prefix1.end(), suffix2.begin(), suffix2.end());
  prefix2.insert(prefix2.end(), suffix1.begin(), suffix1.end());

  route1.sequence = std::move(prefix1);
  route2.sequence = std::move(prefix2);

  refresh_route(route1, inst, dm);
  refresh_route(route2, inst, dm);
  compact_routes(sol);
  CostEvaluator::solution_distance(sol, dm);
  return true;
}

}  // namespace vrp
