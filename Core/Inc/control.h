
#ifndef INC_CONTROL_H_
#define INC_CONTROL_H_

#include<stdint.h>

typedef enum
{
	CONTROL_STOPPED = 0,
	CONTROL_ARMED,
	CONTROL_FAULT
} ControlState;

typedef enum
{
	CONTROL_FAULT_NONE = 0,
	CONTROL_FAULT_THROTTLE,
	CONTROL_FAULT_HALL,
	CONTROL_FAULT_COMMAND,
	CONTROL_FAULT_HALL_TIMEOUT,
	CONTROL_FAULT_CURRENT_SENSOR,
	CONTROL_FAULT_OVERCURRENT,
	CONTROL_FAULT_ADC,
	CONTROL_FAULT_CONFIGURATION
} ControlFault;

void Control_Init(void);
void Control_Update(uint8_t press_event, float throttle_percent, uint8_t hall_code, uint8_t throttle_fault);
ControlState Control_GetState(void);
uint8_t Control_IsStartReady(void);
ControlFault Control_GetFault(void);
void Control_TripFault(ControlFault fault);

#endif /* INC_CONTROL_H_ */
