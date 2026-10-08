#include "adc.hpp"

namespace app {}

extern "C" void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc) {
  app::Adc::DispatchConvCplt(hadc);
}
