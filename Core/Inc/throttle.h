#ifndef INC_THROTTLE_H_
#define INC_THROTTLE_H_

#include<stdint.h>

void Throttle_UpdateActive(uint16_t raw);
float Throttle_GetPercent(uint16_t raw);
uint8_t Throttle_HasFault(void);


#endif /* INC_THROTTLE_H_ */
