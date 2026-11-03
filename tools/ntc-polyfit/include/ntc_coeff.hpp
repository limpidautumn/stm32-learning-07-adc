#pragma once

#include <cstddef>
#include <cstdint>

// -----------------------------------------------------------------------------
// This header file provides the definitions for coeffs, serving as an interface
// between the curve-fitting algorithms and ntc.hpp. Its implementation differs
// from that of Core/Inc/ntc_coeff.hpp; the latter acts as an output of the
// program and stores the coefficients.
// -----------------------------------------------------------------------------

namespace app::ntc_coeff {

struct Coeffs {
  static constexpr std::size_t kLnTerms = 7;
  static constexpr std::size_t kTempTerms = 6;
  std::int32_t ln[kLnTerms];
  std::int32_t temp[kTempTerms];
};

inline Coeffs kCoeffs = {};

}  // namespace app::ntc_coeff
