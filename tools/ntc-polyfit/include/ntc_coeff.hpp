#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "presets.hpp"

// -----------------------------------------------------------------------------
// This header file provides the definitions for coeffs, serving as an interface
// between the curve-fitting algorithms and ntc.hpp. Its implementation differs
// from that of Core/Inc/ntc_coeff.hpp; the latter acts as an output of the
// program and stores the coefficients.
// -----------------------------------------------------------------------------

namespace app::ntc_coeff {

// Non-owning view of coefficients.
struct Coeffs {
  static constexpr std::size_t kLnTerms = presets::FitLn::kNumTerms;
  static constexpr std::size_t kTempTerms = presets::FitTemp::kNumTerms;
  const std::int32_t* ln = nullptr;
  const std::int32_t* temp = nullptr;
};

// Placeholder, to prevent compilation errors.
inline Coeffs kCoeffs = {};

// Storage for coefficients.
struct CoeffsStorage {
  std::vector<std::int32_t> ln;
  std::vector<std::int32_t> temp;

  Coeffs View() const noexcept {
    assert(ln.size() == Coeffs::kLnTerms && temp.size() == Coeffs::kTempTerms);
    return {ln.data(), temp.data()};
  }
};

}  // namespace app::ntc_coeff
