#include "app_main.hpp"

#include "adc.h"
#include "adc.hpp"
#include "cyc_cnt.hpp"
#include "iwdg.hpp"
#include "pending.hpp"

namespace app {

namespace {

Adc<ADC_CHANNEL_4, ADC_CHANNEL_5, ADC_CHANNEL_TEMPSENSOR, ADC_CHANNEL_VREFINT>
    adc1(&hadc1);

}  // namespace

void Setup() {
  Iwdg::Setup();
  CycCnt::Enable();

  adc1.Setup();
  adc1.Start();
}

void Loop() {
  Pending::Run();
  Iwdg::Refresh();

  adc1.Loop();
}

}  // namespace app

void AppSetup() { app::Setup(); }
void AppLoop() { app::Loop(); }
