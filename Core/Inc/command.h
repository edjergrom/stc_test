#ifndef COMMAND_H
#define COMMAND_H

#include "stm32f1xx_hal.h"

void Command_Init(UART_HandleTypeDef *uart);
void Command_Task(void);

#endif /* COMMAND_H */
