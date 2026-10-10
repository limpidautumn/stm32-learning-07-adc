#include "adc.hpp"

extern "C" void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc) {
  app::AdcBase::DispatchHalfCplt(hadc);
}

extern "C" void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc) {
  app::AdcBase::DispatchConvCplt(hadc);
}

extern "C" void HAL_ADC_ErrorCallback(ADC_HandleTypeDef* hadc) {
  app::AdcBase::DispatchError(hadc);
}
