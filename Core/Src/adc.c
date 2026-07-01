#include "adc.h"

#define ADC_FULL_SCALE_COUNTS  4095L
#define ADC_VDD_MV             3300L
#define ADC_TEMP_V25_MV        1430L
#define ADC_TEMP_AVG_SLOPE_X10 43L

HAL_StatusTypeDef ADC_ReadTemperatureCentiC(int32_t *temperature_centic)
{
  uint32_t raw;
  int32_t voltage_mv;
  int32_t delta_mv;

  if (temperature_centic == NULL) {
    return HAL_ERROR;
  }

  if (HAL_ADC_Start(&hadc1) != HAL_OK) {
    return HAL_ERROR;
  }

  if (HAL_ADC_PollForConversion(&hadc1, 20U) != HAL_OK) {
    (void)HAL_ADC_Stop(&hadc1);
    return HAL_TIMEOUT;
  }

  raw = HAL_ADC_GetValue(&hadc1);
  (void)HAL_ADC_Stop(&hadc1);

  voltage_mv = (int32_t)(((int64_t)raw * ADC_VDD_MV) / ADC_FULL_SCALE_COUNTS);
  delta_mv = ADC_TEMP_V25_MV - voltage_mv;

  *temperature_centic = 2500L + ((delta_mv * 1000L) / ADC_TEMP_AVG_SLOPE_X10);
  return HAL_OK;
}
