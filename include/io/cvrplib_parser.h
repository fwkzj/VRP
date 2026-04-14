#pragma once

#include <string>

#include "core/types.h"

namespace vrp {

// CVRPLIBParser converts CVRPLIB-format text file into internal Instance struct.
class CVRPLIBParser {
 public:
  // Parse an instance file from disk.
  // Throws std::runtime_error when format is invalid.
  static Instance parse_file(const std::string& file_path);
};

}  // namespace vrp
