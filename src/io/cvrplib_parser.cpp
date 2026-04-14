#include "io/cvrplib_parser.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace vrp {

namespace {

// Remove leading and trailing whitespace from one line.
std::string trim(const std::string& s) {
  size_t b = 0;
  while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b])) != 0) {
    ++b;
  }
  size_t e = s.size();
  while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1])) != 0) {
    --e;
  }
  return s.substr(b, e - b);
}

// Convert string to upper-case for case-insensitive keyword matching.
std::string upper(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(),
                 [](const unsigned char c) { return static_cast<char>(std::toupper(c)); });
  return s;
}

// Split "KEY : VALUE" style header line.
void split_kv(const std::string& line, std::string& key, std::string& value) {
  const auto pos = line.find(':');
  if (pos == std::string::npos) {
    key = trim(line);
    value.clear();
    return;
  }
  key = trim(line.substr(0, pos));
  value = trim(line.substr(pos + 1));
}

}  // namespace

Instance CVRPLIBParser::parse_file(const std::string& file_path) {
  std::ifstream fin(file_path);
  if (!fin) {
    throw std::runtime_error("Cannot open instance file: " + file_path);
  }

  Instance inst;
  enum class Section { Header, NodeCoord, Demand, Depot };
  Section section = Section::Header; // Current parser state.

  std::vector<Node> nodes;   // Coordinates parsed from NODE_COORD_SECTION.
  std::vector<int> demands;  // Demand by zero-based node id.
  std::string line;
  while (std::getline(fin, line)) {
    line = trim(line);
    if (line.empty()) {
      continue;
    }
    if (upper(line) == "EOF") {
      break;
    }
    if (upper(line) == "NODE_COORD_SECTION") {
      section = Section::NodeCoord;
      continue;
    }
    if (upper(line) == "DEMAND_SECTION") {
      section = Section::Demand;
      continue;
    }
    if (upper(line) == "DEPOT_SECTION") {
      section = Section::Depot;
      continue;
    }

    if (section == Section::Header) {
      std::string key;
      std::string value;
      split_kv(line, key, value);
      const std::string ukey = upper(key);

      if (ukey == "NAME") {
        inst.name = value;
      } else if (ukey == "COMMENT") {
        inst.comment = value;
      } else if (ukey == "DIMENSION") {
        inst.dimension = std::stoi(value);
      } else if (ukey == "CAPACITY") {
        inst.vehicle_capacity = std::stoi(value);
      } else if (ukey == "EDGE_WEIGHT_TYPE") {
        inst.edge_weight_type = value;
      }
      continue;
    }

    if (section == Section::NodeCoord) {
      std::istringstream iss(line);
      int node_id = -1;
      double x = 0.0;
      double y = 0.0;
      iss >> node_id >> x >> y;
      if (!iss) {
        throw std::runtime_error("Invalid NODE_COORD_SECTION row: " + line);
      }
      if (node_id < 1) {
        throw std::runtime_error("CVRPLIB node id should start from 1.");
      }
      Node node;
      node.id = node_id - 1;  // Convert CVRPLIB 1-based id to internal 0-based id.
      node.x = x;
      node.y = y;
      node.demand = 0;
      nodes.push_back(node);
      continue;
    }

    if (section == Section::Demand) {
      std::istringstream iss(line);
      int node_id = -1;
      int demand = 0;
      iss >> node_id >> demand;
      if (!iss) {
        throw std::runtime_error("Invalid DEMAND_SECTION row: " + line);
      }
      if (node_id < 1) {
        throw std::runtime_error("CVRPLIB demand node id should start from 1.");
      }
      if (demands.size() < static_cast<size_t>(node_id)) {
        demands.resize(static_cast<size_t>(node_id), 0);
      }
      demands[static_cast<size_t>(node_id - 1)] = demand;
      continue;
    }

    if (section == Section::Depot) {
      const int depot_raw = std::stoi(line);
      if (depot_raw == -1) {
        continue;
      }
      if (depot_raw < 1) {
        throw std::runtime_error("Invalid depot id in DEPOT_SECTION.");
      }
      inst.depot_id = depot_raw - 1;
      continue;
    }
  }

  // Fill missing DIMENSION from parsed coordinate count.
  if (inst.dimension == 0) {
    inst.dimension = static_cast<int>(nodes.size());
  }
  if (nodes.empty()) {
    throw std::runtime_error("No nodes parsed from instance.");
  }
  if (static_cast<int>(nodes.size()) != inst.dimension) {
    throw std::runtime_error("Parsed nodes count does not match DIMENSION.");
  }
  if (demands.size() < nodes.size()) {
    demands.resize(nodes.size(), 0);
  }

  // Bind demand values into node objects.
  for (auto& node : nodes) {
    node.demand = demands[static_cast<size_t>(node.id)];
  }

  if (inst.depot_id < 0 || inst.depot_id >= inst.dimension) {
    throw std::runtime_error("Depot id out of range.");
  }

  // Normalize depot to internal node id 0 for simpler solver logic.
  if (inst.depot_id != 0) {
    std::swap(nodes[0], nodes[static_cast<size_t>(inst.depot_id)]);
    for (auto& node : nodes) {
      if (node.id == 0) {
        node.id = inst.depot_id;
      } else if (node.id == inst.depot_id) {
        node.id = 0;
      }
    }
    for (size_t i = 0; i < nodes.size(); ++i) {
      nodes[i].id = static_cast<int>(i);
    }
    inst.depot_id = 0;
  }

  inst.nodes = std::move(nodes);
  return inst;
}

}  // namespace vrp
