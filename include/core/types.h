#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace vrp {

// Node represents one location in the routing graph.
// Convention: node id 0 is always the depot.
struct Node {
  int id = -1;       // Stable internal id used by solver and distance matrix.
  double x = 0.0;    // X coordinate (EUC_2D plane from CVRPLIB format).
  double y = 0.0;    // Y coordinate (EUC_2D plane from CVRPLIB format).
  int demand = 0;    // Customer demand; for depot this value must be 0.
};

// Vehicle metadata. Current solver assumes homogeneous fleet capacity.
struct Vehicle {
  int id = -1;        // Vehicle id used when printing route plans.
  int capacity = 0;   // Maximum load this vehicle can carry.
};

// Full CVRP instance parsed from input file.
struct Instance {
  std::string name;                        // Instance name (e.g., A-n32-k5).
  std::string comment;                     // Optional comment in instance file.
  std::string edge_weight_type = "EUC_2D"; // Distance metric declaration.
  int dimension = 0;                       // Number of nodes including depot.
  int vehicle_capacity = 0;                // Shared vehicle capacity bound Q.
  int depot_id = 0;                        // Depot node id (normalized to 0).
  std::vector<Node> nodes;                 // Node index equals node id.
};

// One vehicle route from depot back to depot.
struct Route {
  int vehicle_id = -1;         // Vehicle assigned to this route.
  std::vector<int> sequence;   // Visit order, e.g. [0, 3, 8, 1, 0].
  int load = 0;                // Sum of customer demands on this route.
  double distance = 0.0;       // Route travel distance under current metric.
};

// Complete solution containing multiple routes.
struct Solution {
  std::vector<Route> routes;   // All active routes.
  double total_distance = 0.0; // Sum of all route distances.
  bool feasible = false;       // Whether capacity + visit constraints hold.
};

}  // namespace vrp
