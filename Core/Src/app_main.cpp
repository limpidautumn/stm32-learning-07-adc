#include "app_main.hpp"

#include <cinttypes>
#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "adc.h"
#include "adc.hpp"
#include "cyc_cnt.hpp"
#include "iwdg.hpp"
#include "main.h"
#include "pending.hpp"
#include "usart.h"

namespace app {

Adc adc2(&hadc2);

namespace {
constexpr uint32_t kAdcMax = 0x0fffu;
constexpr uint32_t kAdcVrefMv = 3300u;
uint32_t pa5_value = 0;
void TrigAdc() {
  constexpr uint32_t kTrigDelayUs = 50000;  // 50ms
  adc2.Start();
  Pending::Push([]() { TrigAdc(); }, kTrigDelayUs);
}
void XmitValue() {
  static uint8_t buf[255];
  const uint32_t pa5_voltage_mv = pa5_value * kAdcVrefMv / kAdcMax;
  const std::size_t len =
      snprintf(reinterpret_cast<char*>(buf), sizeof(buf),
               "%" PRIu32 ", %" PRIu32 ".%03" PRIu32 "V\n", pa5_value,
               pa5_voltage_mv / 1000, pa5_voltage_mv % 1000);
  HAL_UART_Transmit_IT(&huart2, buf, len);
}
void SaveValue() {
  pa5_value = adc2.Value();
  Pending::Push([]() { XmitValue(); });
}
}  // namespace

void Setup() {
  Iwdg::Setup();

  CycCnt::Enable();
  Adc::Setup();

  adc2.SetCallback([]() { SaveValue(); });
  TrigAdc();
}

void Loop() {
  Pending::Run();
  Iwdg::Refresh();
}

}  // namespace app

void AppSetup() { app::Setup(); }
void AppLoop() { app::Loop(); }
