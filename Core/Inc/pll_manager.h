#ifndef PLL_MANAGER_H
#define PLL_MANAGER_H

#include "adf41020.h"
#include "app_config.h"

typedef enum {
  PLL_MANAGER_OK = 0,
  PLL_MANAGER_BAD_INDEX,
  PLL_MANAGER_PLL_ERROR
} PLL_ManagerStatus;

PLL_ManagerStatus PLL_Manager_Init(SPI_HandleTypeDef *spi);
PLL_ManagerStatus PLL_Manager_SetFrequencyMHz(uint8_t index, uint32_t frequency_mhz);
PLL_ManagerStatus PLL_Manager_ApplyFrequencies(const uint32_t *frequencies_mhz, uint8_t count);
uint32_t PLL_Manager_GetFrequencyMHz(uint8_t index);
uint8_t PLL_Manager_GetActiveCount(void);
GPIO_PinState PLL_Manager_ReadLock(uint8_t index);

#endif /* PLL_MANAGER_H */
