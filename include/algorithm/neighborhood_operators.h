#pragma once

#include "core/distance_matrix.h"
#include "core/types.h"

namespace vrp {

// NeighborhoodOperators applies one improving local-search move per call.
class NeighborhoodOperators {
 public:
  // Relocate one customer to another position/route.
  static bool apply_relocate(Solution& sol, const Instance& inst, const DistanceMatrix& dm,
                             bool first_improvement);
  // Swap two customers (same or different routes).
  static bool apply_swap(Solution& sol, const Instance& inst, const DistanceMatrix& dm,
                         bool first_improvement);
  // Intra-route 2-opt segment reversal.
  static bool apply_two_opt(Solution& sol, const Instance& inst, const DistanceMatrix& dm,
                            bool first_improvement);
  // Or-opt: move a segment with length in [2, max_segment_len].
  static bool apply_or_opt(Solution& sol, const Instance& inst, const DistanceMatrix& dm,
                           bool first_improvement, int max_segment_len);
  // 2-opt*: exchange route suffixes between two different routes.
  static bool apply_two_opt_star(Solution& sol, const Instance& inst, const DistanceMatrix& dm,
                                 bool first_improvement);
};

}  // namespace vrp
