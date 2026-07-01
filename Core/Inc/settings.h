#ifndef SETTINGS_H
#define SETTINGS_H

#include "app_config.h"
#include "stm32f1xx_hal.h"
#include <stdint.h>

typedef struct {
  uint32_t magic;
  uint16_t version;
  uint16_t size;
  uint8_t pll_count;
  uint8_t reserved[3];
  uint32_t frequency_mhz[APP_PLL_MAX_COUNT];
  uint32_t crc32;
} Settings_Record;

typedef enum {
  SETTINGS_OK = 0,
  SETTINGS_DEFAULTED,
  SETTINGS_ERROR
} Settings_Status;

void Settings_SetDefaults(Settings_Record *settings);
Settings_Status Settings_Load(Settings_Record *settings);
Settings_Status Settings_Save(const Settings_Record *settings);
Settings_Status Settings_BuildFromRuntime(Settings_Record *settings);

#endif /* SETTINGS_H */
