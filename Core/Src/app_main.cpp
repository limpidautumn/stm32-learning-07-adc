#include "app_main.hpp"

#include <etl/binary.h>
#include <etl/type_traits.h>

#include <cinttypes>
#include <cstddef>
#include <cstdint>

#include "adc.h"
#include "adc.hpp"
#include "adc_internal.hpp"
#include "cyc_cnt.hpp"
#include "etl/algorithm.h"
#include "etl/string.h"
#include "etl/string_stream.h"
#include "iwdg.hpp"
#include "main.h"
#include "ntc.hpp"
#include "pending.hpp"
#include "stm32f1xx_hal_uart.h"
#include "usart.h"

namespace app {

namespace {

// ADC_CHANNEL_4: NTC Thermistor
// ADC_CHANNEL_5: Potentiometer

Adc<ADC_CHANNEL_4, ADC_CHANNEL_5, ADC_CHANNEL_TEMPSENSOR, ADC_CHANNEL_VREFINT>
    adc1(&hadc1);

// Updates the EWMA (exponentially weighted moving average) of the NTC
// temperature, in m°C: avg += alpha * (sample - avg).
void UpdateTempNtcAvg(int32_t temp_ntc, int32_t& temp_ntc_avg) {
  constexpr uint32_t kEwmaScale = 64;  // alpha = 1/64, Ts = 50ms, tau ~= 3.2s
  const int32_t delta = temp_ntc - temp_ntc_avg;
  temp_ntc_avg += etl::round_half_up_unscaled<kEwmaScale>(delta);
}

void Report() {
  constexpr uint32_t kIntervalUs = 50'000;    // 50ms
  constexpr uint32_t kRetryDelayUs = 50'000;  // 50ms
  constexpr size_t kMessageBufferSize = 256;

  // Static storage keeps this buffer valid for the asynchronous UART TX DMA
  // transfer. DMA reads from it until the transfer completes; do not modify or
  // reuse it before HAL_UART_TxCpltCallback (or equivalent completion).
  static etl::string<kMessageBufferSize> message;

  // EWMA of NTC temperature, in m°C.
  static int32_t temp_ntc_avg = 25000;

  if (huart2.gState != HAL_UART_STATE_READY) {
    Pending::Push([] { Report(); }, kRetryDelayUs);
    return;
  }

  // NTC thermistor temperature, in m°C, clamped to [-40000, 105000].
  const auto temp_ntc = app::Ntc::Millidegrees(adc1.Value<ADC_CHANNEL_4>());

  UpdateTempNtcAvg(temp_ntc, temp_ntc_avg);

  // Potentiometer reading, in [0, 4096).
  const auto pot_raw = adc1.Value<ADC_CHANNEL_5>();

  // Internal temperature, in m°C.
  const auto temp_int =
      temp_sensor::ToMilliCelsius(adc1.Value<ADC_CHANNEL_TEMPSENSOR>());

  // Embedded reference voltage, in mV.
  const auto vref_int = vrefint::ToMilliVolt(adc1.Value<ADC_CHANNEL_VREFINT>());

  message.clear();
  etl::string_stream ss(message);
  ss << "temp_ntc=" << temp_ntc << "m°C, temp_ntc_avg=" << temp_ntc_avg
     << "m°C, pot_raw=" << pot_raw << "/4096, temp_int=" << temp_int
     << "m°C, vrefint=" << vref_int << "mV\n";

  const bool sent =
      !message.full() &&
      HAL_UART_Transmit_DMA(&huart2, reinterpret_cast<uint8_t*>(message.data()),
                            static_cast<uint16_t>(message.size())) == HAL_OK;

  Pending::Push([]() { Report(); }, sent ? kIntervalUs : kRetryDelayUs);
}

}  // namespace

void Setup() {
  Iwdg::Setup();
  CycCnt::Enable();

  adc1.Setup();
  adc1.Start();

  Report();
}

void Loop() {
  Pending::Run();
  Iwdg::Refresh();

  adc1.Loop();
}

}  // namespace app

void AppSetup() { app::Setup(); }
void AppLoop() { app::Loop(); }
