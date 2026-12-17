
#ifndef INC_UART_H_
#define INC_UART_H_

#include "stm32f767xx.h"

void Initialize_UART(void);
void UART_SendChar(char data);
void UART_SendString(const char *text);
uint8_t UART_TrySendString(const char *text);
void USART2_IRQHandler(void);

#endif /* INC_UART_H_ */
