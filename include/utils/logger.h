#pragma once

#include <iostream>
#include <string>

namespace vrp {

// Logger provides minimal tagged stdout/stderr logging helpers.
class Logger {
 public:
  // Print informational message.
  static void info(const std::string& msg) { std::cout << "[INFO] " << msg << '\n'; }
  // Print warning message.
  static void warn(const std::string& msg) { std::cout << "[WARN] " << msg << '\n'; }
  // Print error message.
  static void error(const std::string& msg) { std::cerr << "[ERROR] " << msg << '\n'; }
};

}  // namespace vrp
