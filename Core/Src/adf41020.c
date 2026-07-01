#include "adf41020.h"

#define ADF41020_LATCH_R_COUNTER       0x0UL
#define ADF41020_LATCH_N_COUNTER       0x1UL
#define ADF41020_LATCH_FUNCTION        0x2UL
#define ADF41020_LATCH_INITIALIZATION  0x3UL

#define ADF41020_MUX_DIGITAL_LOCK      0x1UL

static uint8_t ADF41020_PrescalerCode(uint16_t prescaler)
{
  switch (prescaler) {
    case 8U:
      return 0U;
    case 16U:
      return 1U;
    case 32U:
      return 2U;
    case 64U:
      return 3U;
    default:
      return 0xFFU;
  }
}

static uint8_t ADF41020_SelectCpCode(uint32_t frequency_mhz, uint8_t default_code)
{
  if (frequency_mhz < 6000UL) {
    return 4U;
  }
  if (frequency_mhz < 12000UL) {
    return 6U;
  }
  return default_code;
}

static uint32_t ADF41020_BuildFunctionLatch(const ADF41020_Handle *handle, uint8_t cp_code, uint32_t latch_control)
{
  uint32_t word = latch_control & 0x3UL;
  uint8_t prescaler_code = ADF41020_PrescalerCode(handle->prescaler);

  word |= ((uint32_t)(ADF41020_MUX_DIGITAL_LOCK & 0x7UL) << 4);
  word |= (1UL << 7);
  word |= ((uint32_t)(cp_code & 0x7U) << 15);
  word |= ((uint32_t)(cp_code & 0x7U) << 18);
  word |= ((uint32_t)(prescaler_code & 0x3U) << 22);

  return word & 0x00FFFFFFUL;
}

static ADF41020_Status ADF41020_BuildCounterLatches(const ADF41020_Handle *handle, uint32_t frequency_mhz, uint32_t *r_latch, uint32_t *n_latch)
{
  uint64_t frequency_hz;
  uint64_t pfd_hz;
  uint64_t step_hz;
  uint64_t n_value;
  uint32_t a_counter;
  uint32_t b_counter;
  uint8_t prescaler_code;

  if ((handle == NULL) || (r_latch == NULL) || (n_latch == NULL) ||
      (handle->reference_hz == 0UL) || (handle->r_counter == 0U) ||
      (handle->prescaler == 0U)) {
    return ADF41020_BAD_ARGUMENT;
  }

  prescaler_code = ADF41020_PrescalerCode(handle->prescaler);
  if (prescaler_code == 0xFFU) {
    return ADF41020_BAD_ARGUMENT;
  }

  pfd_hz = (uint64_t)handle->reference_hz / (uint64_t)handle->r_counter;
  if (pfd_hz == 0ULL) {
    return ADF41020_BAD_ARGUMENT;
  }

  frequency_hz = (uint64_t)frequency_mhz * 1000000ULL;
  step_hz = 4ULL * pfd_hz;
  if ((frequency_hz == 0ULL) || ((frequency_hz % step_hz) != 0ULL)) {
    return ADF41020_NOT_ALIGNED;
  }

  n_value = frequency_hz / step_hz;
  a_counter = (uint32_t)(n_value % handle->prescaler);
  b_counter = (uint32_t)(n_value / handle->prescaler);

  if ((a_counter > 63UL) || (b_counter > 8191UL) || (b_counter < 3UL) ||
      (b_counter < a_counter)) {
    return ADF41020_OUT_OF_RANGE;
  }

  *r_latch = ((((uint32_t)handle->r_counter) & 0x3FFFUL) << 2) |
             ADF41020_LATCH_R_COUNTER;
  *n_latch = (((uint32_t)prescaler_code & 0x3UL) << 22) |
             ((b_counter & 0x1FFFUL) << 8) |
             ((a_counter & 0x3FUL) << 2) |
             ADF41020_LATCH_N_COUNTER;

  return ADF41020_OK;
}

static ADF41020_Status ADF41020_WriteLatch(ADF41020_Handle *handle, uint32_t word)
{
  uint8_t payload[3];

  if ((handle == NULL) || (handle->spi == NULL) || (handle->le_port == NULL)) {
    return ADF41020_BAD_ARGUMENT;
  }

  payload[0] = (uint8_t)((word >> 16) & 0xFFU);
  payload[1] = (uint8_t)((word >> 8) & 0xFFU);
  payload[2] = (uint8_t)(word & 0xFFU);

  HAL_GPIO_WritePin(handle->le_port, handle->le_pin, GPIO_PIN_RESET);
  if (HAL_SPI_Transmit(handle->spi, payload, sizeof(payload), 100U) != HAL_OK) {
    return ADF41020_HAL_ERROR;
  }
  HAL_GPIO_WritePin(handle->le_port, handle->le_pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(handle->le_port, handle->le_pin, GPIO_PIN_RESET);

  return ADF41020_OK;
}

ADF41020_Status ADF41020_Init(ADF41020_Handle *handle, const ADF41020_Config *config)
{
  if ((handle == NULL) || (config == NULL) || (config->spi == NULL)) {
    return ADF41020_BAD_ARGUMENT;
  }

  handle->spi = config->spi;
  handle->le_port = config->le_port;
  handle->le_pin = config->le_pin;
  handle->ce_port = config->ce_port;
  handle->ce_pin = config->ce_pin;
  handle->muxout_port = config->muxout_port;
  handle->muxout_pin = config->muxout_pin;
  handle->reference_hz = config->reference_hz;
  handle->r_counter = config->r_counter;
  handle->prescaler = config->prescaler;
  handle->cp_current_code = config->cp_current_code;
  handle->frequency_mhz = 0UL;

  if (handle->ce_port != NULL) {
    HAL_GPIO_WritePin(handle->ce_port, handle->ce_pin, GPIO_PIN_SET);
  }
  HAL_GPIO_WritePin(handle->le_port, handle->le_pin, GPIO_PIN_RESET);

  return ADF41020_OK;
}

ADF41020_Status ADF41020_SetFrequencyMHz(ADF41020_Handle *handle, uint32_t frequency_mhz)
{
  uint32_t r_latch;
  uint32_t n_latch;
  uint32_t function_latch;
  uint32_t init_latch;
  uint8_t cp_code;
  ADF41020_Status status;

  if (handle == NULL) {
    return ADF41020_BAD_ARGUMENT;
  }

  status = ADF41020_BuildCounterLatches(handle, frequency_mhz, &r_latch, &n_latch);
  if (status != ADF41020_OK) {
    return status;
  }

  cp_code = ADF41020_SelectCpCode(frequency_mhz, handle->cp_current_code);
  function_latch = ADF41020_BuildFunctionLatch(handle, cp_code, ADF41020_LATCH_FUNCTION);
  init_latch = ADF41020_BuildFunctionLatch(handle, cp_code, ADF41020_LATCH_INITIALIZATION);

  status = ADF41020_WriteLatch(handle, init_latch);
  if (status != ADF41020_OK) {
    return status;
  }
  status = ADF41020_WriteLatch(handle, r_latch);
  if (status != ADF41020_OK) {
    return status;
  }
  status = ADF41020_WriteLatch(handle, function_latch);
  if (status != ADF41020_OK) {
    return status;
  }
  status = ADF41020_WriteLatch(handle, n_latch);
  if (status != ADF41020_OK) {
    return status;
  }

  handle->frequency_mhz = frequency_mhz;
  return ADF41020_OK;
}

uint32_t ADF41020_GetFrequencyMHz(const ADF41020_Handle *handle)
{
  if (handle == NULL) {
    return 0UL;
  }
  return handle->frequency_mhz;
}

GPIO_PinState ADF41020_ReadMuxout(const ADF41020_Handle *handle)
{
  if ((handle == NULL) || (handle->muxout_port == NULL)) {
    return GPIO_PIN_RESET;
  }
  return HAL_GPIO_ReadPin(handle->muxout_port, handle->muxout_pin);
}
