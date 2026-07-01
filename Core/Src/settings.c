#include "settings.h"
#include "pll_manager.h"

#include <stddef.h>
#include <string.h>

#define SETTINGS_MAGIC    0x504C4C53UL
#define SETTINGS_VERSION  1U
#define CRC32_POLY        0xEDB88320UL

static uint32_t Settings_Crc32(const uint8_t *data, uint32_t length)
{
  uint32_t crc = 0xFFFFFFFFUL;
  uint32_t index;
  uint8_t bit;

  for (index = 0UL; index < length; index++) {
    crc ^= data[index];
    for (bit = 0U; bit < 8U; bit++) {
      if ((crc & 1UL) != 0UL) {
        crc = (crc >> 1) ^ CRC32_POLY;
      } else {
        crc >>= 1;
      }
    }
  }

  return ~crc;
}

static uint32_t Settings_RecordCrc(const Settings_Record *settings)
{
  return Settings_Crc32((const uint8_t *)settings, (uint32_t)offsetof(Settings_Record, crc32));
}

static uint8_t Settings_IsValid(const Settings_Record *settings)
{
  if ((settings->magic != SETTINGS_MAGIC) ||
      (settings->version != SETTINGS_VERSION) ||
      (settings->size != sizeof(Settings_Record)) ||
      (settings->pll_count == 0U) ||
      (settings->pll_count > APP_PLL_MAX_COUNT)) {
    return 0U;
  }

  return (Settings_RecordCrc(settings) == settings->crc32) ? 1U : 0U;
}

void Settings_SetDefaults(Settings_Record *settings)
{
  uint8_t index;

  if (settings == NULL) {
    return;
  }

  (void)memset(settings, 0, sizeof(*settings));
  settings->magic = SETTINGS_MAGIC;
  settings->version = SETTINGS_VERSION;
  settings->size = sizeof(Settings_Record);
  settings->pll_count = APP_PLL_ACTIVE_COUNT;

  for (index = 0U; index < APP_PLL_MAX_COUNT; index++) {
    settings->frequency_mhz[index] = APP_ADF_DEFAULT_FREQUENCY_MHZ;
  }

  settings->crc32 = Settings_RecordCrc(settings);
}

Settings_Status Settings_Load(Settings_Record *settings)
{
  const Settings_Record *stored = (const Settings_Record *)APP_FLASH_SETTINGS_ADDRESS;

  if (settings == NULL) {
    return SETTINGS_ERROR;
  }

  if (Settings_IsValid(stored) != 0U) {
    (void)memcpy(settings, stored, sizeof(*settings));
    return SETTINGS_OK;
  }

  return SETTINGS_DEFAULTED;
}

Settings_Status Settings_Save(const Settings_Record *settings)
{
  Settings_Record record;
  FLASH_EraseInitTypeDef erase = {0};
  uint32_t page_error = 0UL;
  uint32_t address;
  uint32_t offset;
  const uint8_t *bytes;

  if (settings == NULL) {
    return SETTINGS_ERROR;
  }

  (void)memcpy(&record, settings, sizeof(record));
  record.magic = SETTINGS_MAGIC;
  record.version = SETTINGS_VERSION;
  record.size = sizeof(Settings_Record);
  if ((record.pll_count == 0U) || (record.pll_count > APP_PLL_MAX_COUNT)) {
    record.pll_count = APP_PLL_ACTIVE_COUNT;
  }
  record.crc32 = Settings_RecordCrc(&record);

  erase.TypeErase = FLASH_TYPEERASE_PAGES;
  erase.PageAddress = APP_FLASH_SETTINGS_ADDRESS;
  erase.NbPages = 1U;

  if (HAL_FLASH_Unlock() != HAL_OK) {
    return SETTINGS_ERROR;
  }

  if (HAL_FLASHEx_Erase(&erase, &page_error) != HAL_OK) {
    (void)HAL_FLASH_Lock();
    return SETTINGS_ERROR;
  }

  bytes = (const uint8_t *)&record;
  for (offset = 0UL; offset < sizeof(record); offset += 2UL) {
    uint16_t halfword = bytes[offset];
    if ((offset + 1UL) < sizeof(record)) {
      halfword |= ((uint16_t)bytes[offset + 1UL] << 8);
    } else {
      halfword |= 0xFF00U;
    }

    address = APP_FLASH_SETTINGS_ADDRESS + offset;
    if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, address, halfword) != HAL_OK) {
      (void)HAL_FLASH_Lock();
      return SETTINGS_ERROR;
    }
  }

  (void)HAL_FLASH_Lock();

  if (memcmp((const void *)APP_FLASH_SETTINGS_ADDRESS, &record, sizeof(record)) != 0) {
    return SETTINGS_ERROR;
  }

  return SETTINGS_OK;
}

Settings_Status Settings_BuildFromRuntime(Settings_Record *settings)
{
  uint8_t index;

  if (settings == NULL) {
    return SETTINGS_ERROR;
  }

  Settings_SetDefaults(settings);
  settings->pll_count = PLL_Manager_GetActiveCount();

  for (index = 0U; index < settings->pll_count; index++) {
    settings->frequency_mhz[index] = PLL_Manager_GetFrequencyMHz(index);
  }

  settings->crc32 = Settings_RecordCrc(settings);
  return SETTINGS_OK;
}
