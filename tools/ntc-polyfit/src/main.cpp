#include <algorithm>
#include <filesystem>
#include <iostream>
#include <random>
#include <stdexcept>

#include "de.hpp"
#include "fit.hpp"
#include "isv_calc.hpp"
#include "ntc.hpp"

namespace fs = std::filesystem;

namespace {

fs::path ParsePath(int argc, char* argv[]) {
  if (argc != 2) throw std::invalid_argument("expected exactly one file path");
  return fs::path{argv[1]};
}

}  // namespace

signed main(int argc, char* argv[]) {
  auto tr_table_path = ParsePath(argc, argv);
  return 0;
}
