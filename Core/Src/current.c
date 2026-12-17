#include"current.h"
#include"adc.h"
#include"clock.h"
#include"timer.h"

// 2mOhm shunt with a gain of 22
#define CURRENT_VOLTS_PER_AMP 0.044f
#define CURRENT_CAL_SAMPLES 64U

static float offset_u = 0.0f;
static float offset_v = 0.0f;
static float offset_w = 0.0f;

static uint8_t calibrated = 0U;
static PhaseCurrent phase_current = {0.0f, 0.0f, 0.0f};


void Current_Init(void)
{
	offset_u = 0.0f;
	offset_v = 0.0f;
	offset_w = 0.0f;

	phase_current = (PhaseCurrent){0.0f, 0.0f, 0.0f};
	calibrated = 0U;
}


uint8_t Current_IsCalibrated(void)
{
	return calibrated;
}


PhaseCurrent Current_GetValue(void)
{
	return phase_current;
}


uint8_t Current_Calibrate(void)
{
	uint32_t sum_u = 0U;
	uint32_t sum_v = 0U;
	uint32_t sum_w = 0U;
	ADC_PhaseRaw sample;
	calibrated = 0U;

	// Calibrate only before the PWM timer starts
	if((TIM1->CR1 & TIM_CR1_CEN) != 0U)
		return 0U;

	Disable_PWM();

	for(uint32_t i=0U; i < CURRENT_CAL_SAMPLES; i++)
	{
		// Space calibration samples by 1ms
		Delay_ms(1U);

		if(ADC_PhaseCurrents_Read(&sample) == 0U)
			return 0U;

		// Reject readings at the ADC limits
		if((sample.u == 0U) || (sample.u >= 4095U) ||
			sample.v == 0U || (sample.v >= 4095U) ||
			sample.w == 0U || (sample.w >= 4095U))
		{
			return 0U;
		}

		sum_u += sample.u;
		sum_v += sample.v;
		sum_w += sample.w;
	}

	// Store each phase's zero-current ADC level
	offset_u = (float)sum_u / (float)CURRENT_CAL_SAMPLES;
	offset_v = (float)sum_v / (float)CURRENT_CAL_SAMPLES;
	offset_w = (float)sum_w / (float)CURRENT_CAL_SAMPLES;

	calibrated = 1U;
	return 1U;
}


uint8_t Current_Update(void)
{
	ADC_PhaseRaw sample;

	// Require successful zero-current calibration
	if(calibrated == 0U)
		return 0U;

	if(ADC_PhaseCurrents_Read(&sample) == 0U)
		return 0U;

	// Reject saturated current readings
	if((sample.u == 0U) || (sample.u >= 4095U) || (sample.v == 0U) || (sample.v >= 4095U) || (sample.w == 0U) || (sample.w >= 4095U))
	{
		return 0U;
	}

	// Convert signed ADC differences into amperes
	const float amps_per_count = 3.3f / 4095.0f / CURRENT_VOLTS_PER_AMP;

	PhaseCurrent measured;

	measured.u = ((float)sample.u - offset_u) * amps_per_count;
	measured.v = ((float)sample.v - offset_v) * amps_per_count;
	measured.w = ((float)sample.w - offset_w) * amps_per_count;

	phase_current = measured;

	return 1U;
}


float Current_GetMaxAbs(void)
{
	float u = phase_current.u;
	float v = phase_current.v;
	float w = phase_current.w;

	// Compare current magnitude
	if(u < 0.0f)
		u = -u;

	if(v < 0.0f)
		v = -v;

	if(w < 0.0f)
		w = -w;

	float maximum = u;

	if(v > maximum)
		maximum = v;

	if(w > maximum)
		maximum = w;

	return maximum;
}



















