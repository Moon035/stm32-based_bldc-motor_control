
#ifndef INC_TIMER_H_
#define INC_TIMER_H_
#include"stm32f767xx.h"

#define CNT_MAX 5400U

uint8_t PWM_IsOutputEnabled(void);

void Initialize_TIM2(void);
void Initialize_PWM(void);
void TIM1_UP_TIM10_IRQHandler(void);
void Disable_PWM(void);
void Enable_PWM(void);

#endif /* INC_TIMER_H_ */
