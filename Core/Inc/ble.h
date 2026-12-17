
#ifndef INC_BLE_H_
#define INC_BLE_H_

#include"stm32f767xx.h"

void Initialize_BLE(void);
uint8_t BLE_TrySendString(const char *text);
void USART3_IRQHandler(void);


#endif /* INC_BLE_H_ */
