#pragma once

#include <random>

namespace vrp {

// Random wraps mt19937 to provide deterministic pseudo-random sampling.
class Random {
 public:
  // seed: deterministic random seed.
  explicit Random(unsigned int seed) : eng_(seed) {}

  // Sample integer uniformly from inclusive range [l, r].
  int uniform_int(int l, int r) {
    std::uniform_int_distribution<int> dist(l, r);
    return dist(eng_);
  }

 private:
  std::mt19937 eng_; // Random engine state.
};

}  // namespace vrp
