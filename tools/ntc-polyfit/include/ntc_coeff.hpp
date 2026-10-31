#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "params.hpp"

// -----------------------------------------------------------------------------
// This header file provides the definitions for poly_ln::kC and poly_temp::kC,
// serving as an interface between the curve-fitting algorithms and ntc.hpp.
// Its implementation differs from that of Core/Inc/ntc_coeff.hpp; the latter
// acts as an output of the program and stores the coefficients.
// -----------------------------------------------------------------------------

namespace app::ntc_coeff {

namespace poly_ln {
inline std::vector<std::int32_t> kC;
constexpr std::size_t kNumTerms = params::kLnNTerms;
}  // namespace poly_ln

namespace poly_temp {
inline std::vector<std::int32_t> kC;
constexpr std::size_t kNumTerms = params::kTempNTerms;
}  // namespace poly_temp

}  // namespace app::ntc_coeff
