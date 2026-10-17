#pragma once

#include <etl/algorithm.h>
#include <etl/binary.h>

#include <cstdint>

// -----------------------------------------------------------------------------
// 10 kΩ NTC to GND, pulled up to VREF by 10 kΩ. 12-bit ADC.
// Usage: int32_t t_mdeg = app::Ntc10kMillidegrees(adc_code);
// For details on the implementation principles, please refer to docs/ntc.zh.md.
// -----------------------------------------------------------------------------

namespace app {

static_assert((int64_t{-1} >> 1) == int64_t{-1});

// Approx ln(x) in Q24, for 1<=x<=4095.
inline int32_t LnQ24(const uint32_t x) {
  static constexpr int32_t kLn2Q24 = 11629080;
  const uint32_t e = 31U - etl::count_leading_zeros(x);
  const uint32_t u = (x << (11U - e)) - 2048U;
  static constexpr int32_t kC[7] = {0,        16775146, -8348501, 5313275,
                                    -3225535, 1417784,  -303140};
  int64_t p = kC[6];
  for (int i = 5; i >= 0; --i) p = ((p * u) >> 11) + kC[i];
  return static_cast<int32_t>(p) + static_cast<int32_t>(e) * kLn2Q24;
}

// NTC temperature in m°C, clamped to [-40000, 105000].
inline int32_t Ntc10kMillidegrees(const uint16_t code) {
  const uint32_t d = etl::clamp<uint32_t>(code, 1U, 4095U);
  const int32_t l = LnQ24(d) - LnQ24(4096U - d);
  static constexpr int32_t kC[6] = {1638483434, -1489899208, 98713476,
                                    -6397816,   502625,      -37770};
  int64_t y = kC[5];
  for (int i = 4; i >= 0; --i) y = ((y * l) >> 24) + kC[i];
  return etl::clamp<int32_t>(static_cast<int32_t>(y >> 16), -40000, 105000);
}

}  // namespace app
