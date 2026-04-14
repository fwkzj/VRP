#include <cassert>
#include <iostream>

#include "io/cvrplib_parser.h"

int main() {
  const auto inst = vrp::CVRPLIBParser::parse_file("data/samples/toy_21.vrp");
  assert(inst.dimension == 21);
  assert(inst.vehicle_capacity == 100);
  assert(static_cast<int>(inst.nodes.size()) == 21);
  assert(inst.nodes[0].demand == 0);
  std::cout << "test_parser passed\n";
  return 0;
}
