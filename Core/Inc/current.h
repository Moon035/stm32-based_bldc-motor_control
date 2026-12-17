
#ifndef INC_CURRENT_H_
#define INC_CURRENT_H_
#include<stdint.h>

typedef struct
{
	float u;
	float v;
	float w;
}PhaseCurrent;

void Current_Init(void);
uint8_t Current_Calibrate(void);
uint8_t Current_Update(void);
uint8_t Current_IsCalibrated(void);
PhaseCurrent Current_GetValue(void);
float Current_GetMaxAbs(void);

#endif /* INC_CURRENT_H_ */
