#pragma once

#include <chrono>

namespace vrp {

// Timer is a lightweight wall-clock timer for runtime measurement.
class Timer {
 public:
  // Start timing at construction.
  Timer() : start_(std::chrono::steady_clock::now()) {}

  // Return elapsed milliseconds since construction.
  [[nodiscard]] double elapsed_ms() const {
    const auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(end - start_).count();
  }

 private:
  std::chrono::steady_clock::time_point start_; // Start timestamp.
};

}  // namespace vrp
