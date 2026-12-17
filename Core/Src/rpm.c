#include"rpm.h"
#include"hall.h"
#include<stdint.h>

#define MOTOR_POLE_PAIRS 4U
#define HALL_EDGES_PER_REV (6U * MOTOR_POLE_PAIRS)
#define RPM_WINDOW_MS 250U

extern volatile uint32_t msTicks;

static uint32_t last_ms = 0U;
static uint32_t last_edges = 0U;
static float motor_rpm = 0.0f;

void RPM_Init(void)
{
	last_ms = msTicks;
	last_edges = Hall_GetEdgeCount();
	motor_rpm = 0.0f;
}


void RPM_Update(void)
{
	uint32_t now_ms = msTicks;
	uint32_t elapsed_ms = now_ms - last_ms;

	if(elapsed_ms < RPM_WINDOW_MS)
		return;

	uint32_t edges = Hall_GetEdgeCount();
	uint32_t delta_edges = edges - last_edges;

	// Calculate speed from the elapsed time
	motor_rpm = ((float)delta_edges * 60000.0f) / ((float)HALL_EDGES_PER_REV * (float)elapsed_ms);
	last_edges = edges;
	last_ms = now_ms;
}


float RPM_GetValue(void)
{
	return motor_rpm;
}
