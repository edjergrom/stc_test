#include "pll_manager.h"
#include "main.h"

static ADF41020_Handle pll_devices[APP_PLL_MAX_COUNT];
static uint8_t pll_active_count;

PLL_ManagerStatus PLL_Manager_Init(SPI_HandleTypeDef *spi)
{
  ADF41020_Config config;

  if (spi == NULL) {
    return PLL_MANAGER_PLL_ERROR;
  }

  pll_active_count = APP_PLL_ACTIVE_COUNT;

  config.spi = spi;
  config.le_port = GPIOC;
  config.le_pin = GPIO_PIN_4;
  config.ce_port = GPIOC;
  config.ce_pin = GPIO_PIN_5;
  config.muxout_port = GPIOA;
  config.muxout_pin = GPIO_PIN_6;
  config.reference_hz = APP_ADF_REFERENCE_HZ;
  config.r_counter = APP_ADF_R_COUNTER;
  config.prescaler = APP_ADF_PRESCALER;
  config.cp_current_code = APP_ADF_DEFAULT_CP_CODE;

  if (ADF41020_Init(&pll_devices[0], &config) != ADF41020_OK) {
    return PLL_MANAGER_PLL_ERROR;
  }

  return PLL_MANAGER_OK;
}

PLL_ManagerStatus PLL_Manager_SetFrequencyMHz(uint8_t index, uint32_t frequency_mhz)
{
  if (index >= pll_active_count) {
    return PLL_MANAGER_BAD_INDEX;
  }

  if (ADF41020_SetFrequencyMHz(&pll_devices[index], frequency_mhz) != ADF41020_OK) {
    return PLL_MANAGER_PLL_ERROR;
  }

  return PLL_MANAGER_OK;
}

PLL_ManagerStatus PLL_Manager_ApplyFrequencies(const uint32_t *frequencies_mhz, uint8_t count)
{
  uint8_t index;

  if (frequencies_mhz == NULL) {
    return PLL_MANAGER_PLL_ERROR;
  }

  for (index = 0U; (index < count) && (index < pll_active_count); index++) {
    if (PLL_Manager_SetFrequencyMHz(index, frequencies_mhz[index]) != PLL_MANAGER_OK) {
      return PLL_MANAGER_PLL_ERROR;
    }
  }

  return PLL_MANAGER_OK;
}

uint32_t PLL_Manager_GetFrequencyMHz(uint8_t index)
{
  if (index >= pll_active_count) {
    return 0UL;
  }

  return ADF41020_GetFrequencyMHz(&pll_devices[index]);
}

uint8_t PLL_Manager_GetActiveCount(void)
{
  return pll_active_count;
}

GPIO_PinState PLL_Manager_ReadLock(uint8_t index)
{
  if (index >= pll_active_count) {
    return GPIO_PIN_RESET;
  }

  return ADF41020_ReadMuxout(&pll_devices[index]);
}
