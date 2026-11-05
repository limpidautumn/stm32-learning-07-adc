#pragma once

#include <string>

namespace args {

struct Options {
  std::string tr_table_path;
  std::string output_header_path;
  std::string log_path;
};

Options ParseArgs(int argc, char* argv[]);

}  // namespace args
