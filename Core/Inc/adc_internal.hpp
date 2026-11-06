#pragma once

#include <cstdint>

#include "etl/scaled_rounding.h"

namespace app {

namespace temp_sensor {
// Converts a raw internal temperature sensor reading to millidegrees Celsius.
constexpr int32_t ToMilliCelsius(uint16_t sample_value) {
  return 25000 +
         etl::round_half_up_unscaled<2752>(915200000 - 515625 * sample_value);
}
}  // namespace temp_sensor

namespace vrefint {
// Converts a raw sample to measured VREFINT voltage (mV).
constexpr int32_t ToMilliVolt(uint16_t sample_value) {
  return (static_cast<int32_t>(sample_value) * 3300 + 2048) >> 12;
}
}  // namespace vrefint

}  // namespace app
