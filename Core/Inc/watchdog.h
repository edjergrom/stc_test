#ifndef WATCHDOG_H
#define WATCHDOG_H

#include "stm32f1xx_hal.h"

void Watchdog_Init(void);
void Watchdog_Kick(void);

#endif /* WATCHDOG_H */
