#include "command.h"

#include "adc.h"
#include "app_config.h"
#include "pll_manager.h"
#include "settings.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static UART_HandleTypeDef *command_uart;
static char command_buffer[APP_UART_RX_BUFFER_SIZE];
static uint8_t command_length;

static char Command_ToUpper(char ch)
{
  if ((ch >= 'a') && (ch <= 'z')) {
    return (char)(ch - ('a' - 'A'));
  }
  return ch;
}

static uint8_t Command_Equals(const char *left, const char *right)
{
  while ((*left != '\0') && (*right != '\0')) {
    if (Command_ToUpper(*left) != Command_ToUpper(*right)) {
      return 0U;
    }
    left++;
    right++;
  }

  return ((*left == '\0') && (*right == '\0')) ? 1U : 0U;
}

static void Command_Write(const char *text)
{
  const char line_end[] = "\r\n";

  if ((command_uart == NULL) || (text == NULL)) {
    return;
  }

  (void)HAL_UART_Transmit(command_uart, (uint8_t *)text, (uint16_t)strlen(text), 100U);
  (void)HAL_UART_Transmit(command_uart, (uint8_t *)line_end, (uint16_t)(sizeof(line_end) - 1U), 100U);
}

static void Command_PrintFrequency(uint8_t pll_index)
{
  char response[40];
  uint32_t frequency_mhz = PLL_Manager_GetFrequencyMHz(pll_index);

  (void)snprintf(response, sizeof(response), "PLL %u FREQ %lu MHz",
                 (unsigned int)pll_index, (unsigned long)frequency_mhz);
  Command_Write(response);
}

static void Command_PrintTemperature(void)
{
  char response[32];
  int32_t temp;
  int32_t whole;
  int32_t frac;

  if (ADC_ReadTemperatureCentiC(&temp) != HAL_OK) {
    Command_Write("ERR ADC");
    return;
  }

  whole = temp / 100L;
  frac = temp % 100L;

  if (frac < 0) {
    frac = -frac;
  }

  (void)snprintf(response, sizeof(response), "TEMP %ld.%02ld C",
                 (long)whole, (long)frac);
  Command_Write(response);
}

static void Command_SaveSettings(void)
{
  Settings_Record settings;

  if (Settings_BuildFromRuntime(&settings) != SETTINGS_OK) {
    Command_Write("ERR SETTINGS");
    return;
  }

  if (Settings_Save(&settings) == SETTINGS_OK) {
    Command_Write("SAVED");
  } else {
    Command_Write("ERR FLASH");
  }
}

static uint8_t Command_ParseIndex(const char *text, uint8_t *index)
{
  char *end_ptr;
  unsigned long value;

  if ((text == NULL) || (index == NULL)) {
    return 0U;
  }

  value = strtoul(text, &end_ptr, 10);
  if ((*end_ptr != '\0') || (value >= PLL_Manager_GetActiveCount())) {
    return 0U;
  }

  *index = (uint8_t)value;
  return 1U;
}

static void Command_HandleFrequency(uint8_t pll_index, const char *argument)
{
  char *end_ptr;
  unsigned long frequency_mhz;

  if (argument == NULL) {
    Command_Write("ERR ARG");
    return;
  }

  frequency_mhz = strtoul(argument, &end_ptr, 10);
  if ((*end_ptr != '\0') || (frequency_mhz == 0UL)) {
    Command_Write("ERR ARG");
    return;
  }

  if (PLL_Manager_SetFrequencyMHz(pll_index, (uint32_t)frequency_mhz) == PLL_MANAGER_OK) {
    Command_Write("OK");
  } else {
    Command_Write("ERR FREQ");
  }
}

static void Command_PrintHelp(void)
{
  Command_Write("FREQ?");
  Command_Write("FREQ <MHz>");
  Command_Write("PLL <n> FREQ?");
  Command_Write("PLL <n> FREQ <MHz>");
  Command_Write("TEMP?");
  Command_Write("LOCK?");
  Command_Write("SAVE");
}

static void Command_ProcessLine(char *line)
{
  char *token0;
  char *token1;
  char *token2;
  char *token3;
  uint8_t pll_index = 0U;

  token0 = strtok(line, " \t");
  token1 = strtok(NULL, " \t");
  token2 = strtok(NULL, " \t");
  token3 = strtok(NULL, " \t");

  if (token0 == NULL) {
    return;
  }

  if (Command_Equals(token0, "HELP")) {
    Command_PrintHelp();
    return;
  }

  if (Command_Equals(token0, "TEMP?")) {
    Command_PrintTemperature();
    return;
  }

  if (Command_Equals(token0, "SAVE")) {
    Command_SaveSettings();
    return;
  }

  if (Command_Equals(token0, "LOCK?")) {
    Command_Write((PLL_Manager_ReadLock(0U) == GPIO_PIN_SET) ? "LOCK 1" : "LOCK 0");
    return;
  }

  if (Command_Equals(token0, "PLL")) {
    if ((Command_ParseIndex(token1, &pll_index) == 0U) || (token2 == NULL)) {
      Command_Write("ERR PLL");
      return;
    }

    if (Command_Equals(token2, "FREQ?")) {
      Command_PrintFrequency(pll_index);
      return;
    }

    if (Command_Equals(token2, "FREQ")) {
      Command_HandleFrequency(pll_index, token3);
      return;
    }

    Command_Write("ERR CMD");
    return;
  }

  if (Command_Equals(token0, "FREQ?")) {
    Command_PrintFrequency(0U);
    return;
  }

  if (Command_Equals(token0, "FREQ")) {
    Command_HandleFrequency(0U, token1);
    return;
  }

  Command_Write("ERR CMD");
}

void Command_Init(UART_HandleTypeDef *uart)
{
  command_uart = uart;
  command_length = 0U;
  Command_Write("READY");
}

void Command_Task(void)
{
  uint8_t byte;

  if (command_uart == NULL) {
    return;
  }

  while (HAL_UART_Receive(command_uart, &byte, 1U, 0U) == HAL_OK) {
    if ((byte == '\r') || (byte == '\n')) {
      if (command_length > 0U) {
        command_buffer[command_length] = '\0';
        Command_ProcessLine(command_buffer);
        command_length = 0U;
      }
      continue;
    }

    if (command_length < (APP_UART_RX_BUFFER_SIZE - 1U)) {
      command_buffer[command_length++] = (char)byte;
    } else {
      command_length = 0U;
      Command_Write("ERR LINE");
    }
  }
}
