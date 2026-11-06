#pragma once

#include <etl/algorithm.h>
#include <etl/binary.h>

#include <cstddef>
#include <cstdint>

#include "ntc_coeff.hpp"

// -----------------------------------------------------------------------------
// 10 kΩ NTC to GND, pulled up to VREF by 10 kΩ. 12-bit ADC.
// Usage: int32_t t_mdeg = app::Ntc10kMillidegrees(adc_code);
// For internals on the implementation principles, please refer to
// docs/ntc.zh.md.
// -----------------------------------------------------------------------------

namespace app {

static_assert((int64_t{-1} >> 1) == int64_t{-1});

namespace internal {

[[nodiscard]] inline uint32_t CountLeadingZeros(const uint32_t x) {
#if defined(NTC_POLYFIT)
  return static_cast<uint32_t>(__builtin_clz(x));
#else
  return etl::count_leading_zeros(x);
#endif
}

// Approx ln(x) in Q24, for 1<=x<=4095.
inline int32_t LnQ24(const ntc_coeff::Coeffs& c, const uint32_t x) {
  static constexpr int32_t kLn2Q24 = 11629080;
  const uint32_t e = 31U - CountLeadingZeros(x);
  const uint32_t u = (x << (11U - e)) - 2048U;
  int64_t p = c.ln[ntc_coeff::Coeffs::kLnTerms - 1];
  for (std::size_t i = ntc_coeff::Coeffs::kLnTerms - 2; ~i; --i)
    p = ((p * u) >> 11) + c.ln[i];
  return static_cast<int32_t>(p) + static_cast<int32_t>(e) * kLn2Q24;
}

// NTC temperature in m°C, clamped to [-40000, 105000].
inline int32_t Millidegrees(const ntc_coeff::Coeffs& c, const uint16_t code) {
  const uint32_t d = etl::clamp<uint32_t>(code, 1U, 4095U);
  const int32_t l = LnQ24(c, d) - LnQ24(c, 4096U - d);
  int64_t y = c.temp[ntc_coeff::Coeffs::kTempTerms - 1];
  for (std::size_t i = ntc_coeff::Coeffs::kTempTerms - 2; ~i; --i)
    y = ((y * l) >> 24) + c.temp[i];
  return etl::clamp<int32_t>(static_cast<int32_t>(y >> 16), -40000, 105000);
}

}  // namespace internal

class Ntc {
 public:
  // Production: coefficients are compile-time constants.
  inline static int32_t Millidegrees(const uint16_t code) {
    return internal::Millidegrees(ntc_coeff::kCoeffs, code);
  }

  // Fitting: coefficients come from the caller.
  inline static int32_t LnQ24(const ntc_coeff::Coeffs& c, const uint32_t x) {
    return internal::LnQ24(c, x);
  }
  inline static int32_t Millidegrees(const ntc_coeff::Coeffs& c,
                                     const uint16_t code) {
    return internal::Millidegrees(c, code);
  }
};

}  // namespace app
