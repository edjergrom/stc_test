#include "watchdog.h"

extern IWDG_HandleTypeDef hiwdg;

void Watchdog_Init(void)
{
  Watchdog_Kick();
}

void Watchdog_Kick(void)
{
  (void)HAL_IWDG_Refresh(&hiwdg);
}
