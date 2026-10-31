#pragma once

#include <cstdint>
#include <ntc_coeff.hpp>
#include <vector>

namespace de {

struct Solution {
  std::vector<std::int32_t> x;
  double cost;
};

}  // namespace de
