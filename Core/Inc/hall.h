
#ifndef INC_HALL_H_
#define INC_HALL_H_
#include"stm32f767xx.h"

extern uint32_t VoltageRef;
extern uint8_t StartFlag;
extern volatile uint32_t hall_last_change_ms;

void Initialize_Hall(void);
uint8_t Hall_ReadState(void);
void Set_Phases(int32_t phaseA, int32_t phaseB, int32_t phaseC);
void Mask_Channel(uint8_t channel);
void Unmask_Channel(uint8_t channel);
void Update_Switching_Pattern(uint8_t hall_state);
void Hall_ResetTimeout(void);
uint8_t Hall_HasTimedOut(uint8_t drive_active, uint32_t startup_timeouut_ms, uint32_t running_timeout_ms);
uint32_t Hall_GetEdgeCount(void);

#endif /* INC_HALL_H_ */
