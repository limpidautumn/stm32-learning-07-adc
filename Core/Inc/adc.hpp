#pragma once

#include <etl/delegate.h>
#include <etl/vector.h>

#include <cstddef>
#include <cstdint>

#include "main.h"

namespace app {

// Handle for an ADC instance (ADC1/ADC2/ADC3).
// Each registered instance self-calibrates once in Setup(), and all
// registered instances share a single end-of-conversion dispatch.
class Adc {
 public:
  using Callback = etl::delegate<void()>;

  Adc(const Adc&) = delete;
  Adc& operator=(const Adc&) = delete;

  // Global setup: self-calibrate every registered ADC.
  static void Setup() {
    for (Adc* adc : adcs_) adc->Calibrate();
  }

  // Dispatch for HAL_ADC_ConvCpltCallback (end of regular conversion).
  static void DispatchConvCplt(const ADC_HandleTypeDef* const handle) {
    for (Adc* adc : adcs_) adc->OnConvCplt(handle);
  }

  explicit Adc(ADC_HandleTypeDef* const hadc) : hadc_(hadc) {
    adcs_.push_back(this);
  }
  ~Adc() { Unregister(); }

  // Register the EOC callback (called in interrupt context).
  void SetCallback(const Callback& callback) { callback_ = callback; }

  // Start one regular conversion with the EOC interrupt enabled.
  void Start() {
    if (HAL_ADC_Start_IT(hadc_) != HAL_OK) Error_Handler();
  }

  // Result of the last regular conversion (12-bit, right aligned).
  uint32_t Value() const { return HAL_ADC_GetValue(hadc_); }

 private:
  static constexpr std::size_t kMaxAdcs = 3;
  using AdcList = etl::vector<Adc*, kMaxAdcs>;
  inline static AdcList adcs_;

  void Calibrate() {
    if (HAL_ADCEx_Calibration_Start(hadc_) != HAL_OK) Error_Handler();
  }

  void OnConvCplt(const ADC_HandleTypeDef* const handle) {
    if (handle == hadc_) callback_.call_if();
  }

  void Unregister() {
    for (auto it = adcs_.begin(); it != adcs_.end(); ++it) {
      if (*it == this) {
        adcs_.erase(it);
        return;
      }
    }
  }

  ADC_HandleTypeDef* const hadc_;
  Callback callback_;
};

}  // namespace app
