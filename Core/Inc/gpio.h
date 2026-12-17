
#ifndef INC_GPIO_H_
#define INC_GPIO_H_
#include"stm32f767xx.h"
void FLT_LED_Init(void);
void FLT_LED_OnOff(uint8_t on);
void Switch_Init(void);
uint8_t Switch_IsPressed(void);
void Switch_ResetPressEvent(void);
uint8_t Switch_GetPressEvent(void);
#endif /* INC_GPIO_H_ */
