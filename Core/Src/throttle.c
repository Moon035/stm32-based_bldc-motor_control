#include"throttle.h"

#define THROTTLE_OFF_RAW 670U
#define THROTTLE_ON_RAW 690U
#define THROTTLE_MAX_RAW 3276U

// Temporary value
#define THROTTLE_VALID_MIN_RAW 500U
#define THROTTLE_VALID_MAX_RAW 3500U

static uint8_t throttle_active = 0U;
static volatile uint8_t throttle_fault = 0U;

void Throttle_UpdateActive(uint16_t raw)
{
	if(raw <= THROTTLE_OFF_RAW)
		throttle_active = 0;

	else if(raw >= THROTTLE_ON_RAW)
		throttle_active = 1U;
}



float Throttle_GetPercent(uint16_t raw)
{
	// Keep the command at 0 till reset
	if((raw < THROTTLE_VALID_MIN_RAW) || (raw > THROTTLE_VALID_MAX_RAW))
		throttle_fault = 1U;

	if(throttle_fault != 0U)
	{
		throttle_active = 0U;
		return 0.0f;
	}


	Throttle_UpdateActive(raw);

	if(throttle_active == 0U)
		return 0.0f;

	if(raw >= THROTTLE_MAX_RAW)
	{
		return 100.0f;
	}

	return ((float)raw - (float)THROTTLE_OFF_RAW)
			* 100.0f
			/ (float)(THROTTLE_MAX_RAW - THROTTLE_OFF_RAW);
}



uint8_t Throttle_HasFault(void)
{
	return throttle_fault;
}











