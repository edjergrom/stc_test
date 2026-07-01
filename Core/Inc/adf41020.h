#ifndef ADF41020_H
#define ADF41020_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

typedef enum {
  ADF41020_OK = 0,
  ADF41020_ERROR,
  ADF41020_BAD_ARGUMENT,
  ADF41020_OUT_OF_RANGE,
  ADF41020_NOT_ALIGNED,
  ADF41020_HAL_ERROR
} ADF41020_Status;

typedef struct {
  SPI_HandleTypeDef *spi;
  GPIO_TypeDef *le_port;
  uint16_t le_pin;
  GPIO_TypeDef *ce_port;
  uint16_t ce_pin;
  GPIO_TypeDef *muxout_port;
  uint16_t muxout_pin;
  uint32_t reference_hz;
  uint16_t r_counter;
  uint16_t prescaler;
  uint8_t cp_current_code;
  uint32_t frequency_mhz;
} ADF41020_Handle;

typedef struct {
  SPI_HandleTypeDef *spi;
  GPIO_TypeDef *le_port;
  uint16_t le_pin;
  GPIO_TypeDef *ce_port;
  uint16_t ce_pin;
  GPIO_TypeDef *muxout_port;
  uint16_t muxout_pin;
  uint32_t reference_hz;
  uint16_t r_counter;
  uint16_t prescaler;
  uint8_t cp_current_code;
} ADF41020_Config;

ADF41020_Status ADF41020_Init(ADF41020_Handle *handle, const ADF41020_Config *config);
ADF41020_Status ADF41020_SetFrequencyMHz(ADF41020_Handle *handle, uint32_t frequency_mhz);
uint32_t ADF41020_GetFrequencyMHz(const ADF41020_Handle *handle);
GPIO_PinState ADF41020_ReadMuxout(const ADF41020_Handle *handle);

#endif /* ADF41020_H */
