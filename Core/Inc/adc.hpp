#pragma once

#include <etl/array.h>

#include <cstddef>
#include <cstdint>

#include "main.h"

namespace app {

namespace internal {

// Returns the position of a channel ID in the compile-time scan sequence.
template <uint32_t... ChannelIds>
constexpr std::size_t ChannelIndex(const uint32_t channel_id) {
  constexpr uint32_t kChannels[] = {ChannelIds...};
  for (std::size_t i = 0; i < sizeof...(ChannelIds); ++i) {
    if (kChannels[i] == channel_id) return i;
  }
  return sizeof...(ChannelIds);
}

}  // namespace internal

// Type-erased DMA dispatch shared by all ADC template instances.
class AdcBase {
 public:
  AdcBase(const AdcBase&) = delete;
  AdcBase& operator=(const AdcBase&) = delete;

  static void DispatchHalfCplt(const ADC_HandleTypeDef* const handle) {
    if (active_ != nullptr && active_->hadc_ == handle) active_->OnHalfCplt();
  }

  static void DispatchConvCplt(const ADC_HandleTypeDef* const handle) {
    if (active_ != nullptr && active_->hadc_ == handle) active_->OnConvCplt();
  }

  static void DispatchError(const ADC_HandleTypeDef* const handle) {
    if (active_ != nullptr && active_->hadc_ == handle) active_->error_ = true;
  }

 protected:
  AdcBase() = default;
  ~AdcBase() {
    if (active_ == this) active_ = nullptr;
  }

  void Init(ADC_HandleTypeDef* const hadc) {
    if (active_ != nullptr) Error_Handler();
    hadc_ = hadc;
    active_ = this;
  }

  ADC_HandleTypeDef* hadc_ = nullptr;
  volatile bool running_ = false;
  volatile bool ready_ = false;
  volatile bool error_ = false;

 private:
  inline static AdcBase* active_ = nullptr;

  virtual void OnHalfCplt() = 0;
  virtual void OnConvCplt() = 0;
};

// ADC with a fixed channel sequence. The template order must match the ADC rank
// order.
template <uint32_t... ChannelIds>
class Adc final : public AdcBase {
 public:
  static constexpr std::size_t kChannelCount = sizeof...(ChannelIds);
  static_assert(kChannelCount > 0U, "At least one ADC channel is required");

  explicit Adc(ADC_HandleTypeDef* const hadc) { Init(hadc); }

  Adc(const Adc&) = delete;
  Adc& operator=(const Adc&) = delete;

  // Calibrates the ADC once before DMA conversion starts.
  void Setup() {
    if (HAL_ADCEx_Calibration_Start(hadc_) != HAL_OK) Error_Handler();
  }

  // Starts scan conversion with circular DMA.
  void Start() {
    if (hadc_->DMA_Handle == nullptr ||
        hadc_->Init.NbrOfConversion != kChannelCount)
      Error_Handler();
    if (HAL_ADC_Start_DMA(hadc_, reinterpret_cast<uint32_t*>(dma_.data()),
                          static_cast<uint32_t>(dma_.size())) != HAL_OK)
      Error_Handler();
    running_ = true;
  }

  void Loop() {
    if (!running_ || !error_) return;

    Stop();
    ready_ = false;
    error_ = false;
    Start();
  }

  void Stop() {
    if (HAL_ADC_Stop_DMA(hadc_) != HAL_OK) Error_Handler();
    running_ = false;
  }

  // Returns the latest stable sample for the compile-time channel.
  template <uint32_t ChannelId>
  uint16_t Value() const {
    constexpr std::size_t kIndex =
        internal::ChannelIndex<ChannelIds...>(ChannelId);
    static_assert(kIndex < kChannelCount, "ADC channel not in sequence");
    return stable_[kIndex];
  }

 private:
  void OnHalfCplt() override { Copy(dma_.data()); }
  void OnConvCplt() override { Copy(dma_.data() + kChannelCount); }

  // Copies one completed half of the circular DMA buffer into stable storage.
  void Copy(const uint16_t* const source) {
    etl::copy_n(source, kChannelCount, stable_.begin());
    ready_ = true;
  }

  etl::array<uint16_t, 2U * kChannelCount> dma_{};
  etl::array<uint16_t, kChannelCount> stable_{};
};

}  // namespace app
