#pragma once

#include <etl/algorithm.h>
#include <etl/binary.h>

#include <cstdint>

// ---------------------------------------------------------------------------
// 10 kΩ NTC (R25 = 10 kΩ, B25/50 = 3950) to GND, pulled up to VREF by 10 kΩ.
// 12-bit ADC: code = 4096*R/(R+10k) => R/R25 = code/(4096-code)
//             ln(R/R25) = ln(code) - ln(4096-code).
//
// Integer/fixed-point, no float/division:
//   ln()        -> Q24 (normalised [1,2) mantissa + degree-6 polynomial)
//   temperature -> Q16 (degree-5 polynomial fitted to datasheet R/T,
//                       residual <= 5.5 mK, arithmetic error <= 0.6 mK,
//                       range -40..105 °C).
// ---------------------------------------------------------------------------

namespace app {

// ln(x) * 2^24, for 1 <= x <= 4095.
inline int32_t LnQ24(const uint32_t x) {
  const uint32_t e = 31U - etl::count_leading_zeros(x);  // floor(log2(x))
  const uint32_t u = (x << (15U - e)) - 32768U;          // mantissa-1 in Q15
  // ln(1+u) = u * Q5(u); weighted least squares, |error| <= 3.0e-6.
  static constexpr int32_t kC[7] = {0,        16775146, -8348501, 5313275,
                                    -3225535, 1417784,  -303140};
  int64_t p = kC[6];
  for (int i = 5; i >= 0; --i) p = ((p * u) >> 15) + kC[i];
  return static_cast<int32_t>(p) + static_cast<int32_t>(e) * 11629080;  // e*ln2
}

// Temperature of the NTC in millidegrees Celsius, clamped to the datasheet
// range -40.000 .. 105.000 °C.  Non blocking, no globals, reentrant.
inline int32_t Ntc10kMillidegrees(const uint16_t code) {
  const uint32_t d = etl::clamp<uint32_t>(code, 1U, 4095U);
  const int32_t l = LnQ24(d) - LnQ24(4096U - d);  // ln(R/R25) in Q24
  static constexpr int32_t kC[6] = {1638483434, -1489899208, 98713476, -6397816,
                                    502625,     -37770};  // mK in Q16
  int64_t y = kC[5];
  for (int i = 4; i >= 0; --i) y = ((y * l) >> 24) + kC[i];
  return etl::clamp<int32_t>(static_cast<int32_t>((y + 32768) >> 16), -40000,
                             105000);
}

}  // namespace app
