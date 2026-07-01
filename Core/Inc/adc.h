#ifndef ADC_H
#define ADC_H

#include "stm32f1xx_hal.h"

extern ADC_HandleTypeDef hadc1;

HAL_StatusTypeDef ADC_ReadTemperatureCentiC(int32_t *temperature_centic);

#endif /* ADC_H */
