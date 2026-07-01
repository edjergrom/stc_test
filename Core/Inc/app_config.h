#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>

#define APP_PLL_MAX_COUNT              2U
#define APP_PLL_ACTIVE_COUNT           1U

#define APP_ADF_REFERENCE_HZ           100000000UL
#define APP_ADF_DEFAULT_FREQUENCY_MHZ  12800UL
#define APP_ADF_R_COUNTER              400U
#define APP_ADF_PRESCALER              16U
#define APP_ADF_DEFAULT_CP_CODE        7U

#define APP_UART_RX_BUFFER_SIZE        64U

#define APP_FLASH_PAGE_SIZE            0x400U
#define APP_FLASH_SETTINGS_ADDRESS     0x0801FC00UL

#endif /* APP_CONFIG_H */
