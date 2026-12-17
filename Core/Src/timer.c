#include"timer.h"
#include"gpio.h"
#include"hall.h"
#include"throttle.h"
#include"adc.h"
#include"control.h"
#include"current.h"
#include"motor_config.h"

volatile uint32_t tim1_update_count = 0U;
extern volatile float throttle_percent;
extern volatile uint32_t switch_press_count;

extern volatile uint16_t throttle_adc;
extern volatile float throttle_voltage;

extern volatile uint16_t bus_voltage_adc;
extern volatile float bus_voltage;

extern volatile float current_u_debug;
extern volatile float current_v_debug;
extern volatile float current_w_debug;
extern volatile uint8_t current_sample_valid_debug;

volatile float overcurrent_u_snapshot = 0.0f;
volatile float overcurrent_v_snapshot = 0.0f;
volatile float overcurrent_w_snapshot = 0.0f;
volatile uint8_t overcurrent_captured = 0.0f;

volatile uint8_t overcurrent_hall_snapshot = 0U;
volatile uint32_t overcurrent_command_snapshot = 0U;


void Initialize_TIM2(void)
{
	// Stop TIM2
	TIM2->CR1 &= ~1U;

	// Counter clock: 216MHz / 4 = 54MHz
	TIM2->PSC = 3U;

	// Counter wraps every sec
	TIM2->ARR = 53999999U;

	// Reset counter
	TIM2->CNT = 0U;

	// Apply prescaler setting
	TIM2->EGR = TIM_EGR_UG;

	// Clear timer status flags
	TIM2->SR = 0U;

	// Start TIM2
	TIM2->CR1 |= 1U;
}


void Initialize_PWM(void)
{
	// Stop and reset counter configuration
	TIM1->CR1 = 0U;

	// Disable main output
	TIM1->BDTR &= ~TIM_BDTR_MOE;

	// Disable all channel outputs
	TIM1->CCER = 0U;

	// Timer Clock: 216MHz
	TIM1->PSC = 0U;

	// 20kHz with center-aligned counting
	TIM1->ARR = CNT_MAX;

	// One update event per PWM period
	TIM1->RCR = 1U;

	// Center-aligned mode
	TIM1->CR1 |= (3U << 5);

	// CH1, CH2: PWM mode 2, CCR preload enabled
	TIM1->CCMR1 = 0x7878U;

	// CH3: PWM mode 2, CCR preload enabled
	TIM1->CCMR2 = 0x0078U;

	// CH1, CH2, CH3: Initial compare value
	TIM1->CCR1 = CNT_MAX;
	TIM1->CCR2 = CNT_MAX;
	TIM1->CCR3 = CNT_MAX;

	// URS: restrict update interrupt / DMA requests
	TIM1->CR1 |= (1U << 2);

	// PE8 - PE13: AF1 (TIM1)
	GPIOE->AFR[1] &= ~0x00FFFFFFU;
	GPIOE->AFR[1] |= 0x00111111U;

	// Very high output speed
	GPIOE->OSPEEDR |= 0x0FFF0000U;

	// Alternate-function mode
	GPIOE->MODER &= ~0x0FFF0000U;
	GPIOE->MODER |= 0x0AAA0000U;

	// Dead-time encoding
	TIM1->BDTR = TIM_BDTR_OSSI | TIM_BDTR_OSSR | 180U;

	// TRGO source: update event
	TIM1->CR2 = (2U << 4);

	// Reset counter
	TIM1->CNT = 0U;

	// Apply buffered settings
	TIM1->EGR = TIM_EGR_UG;

	// Clear timer status flags
	TIM1->SR = 0U;

	// Allow timekeeping and Hall capture to preempt control
	NVIC_SetPriority(TIM1_UP_TIM10_IRQn, 2U);

	// Clear pending NVIC request
	NVIC_ClearPendingIRQ(TIM1_UP_TIM10_IRQn);

	// Enable update interrupt
	TIM1->DIER = TIM_DIER_UIE;

	// Enable IRQ in NVIC
	NVIC_EnableIRQ(TIM1_UP_TIM10_IRQn);

	// Start TIM1 counter
	TIM1->CR1 |= TIM_CR1_CEN;
}


void TIM1_UP_TIM10_IRQHandler(void)
{
	if((TIM1->SR & TIM_SR_UIF) == 0U)
		return;

	// Clear UIF and preserve other flags
	TIM1->SR = ~TIM_SR_UIF;
	tim1_update_count++;

	// Read phase currents before changing ADC channels
	current_sample_valid_debug = Current_Update();

	if(current_sample_valid_debug == 0U)
	{
		Control_TripFault(
				ADC_HasFault() != 0U ? CONTROL_FAULT_ADC : CONTROL_FAULT_CURRENT_SENSOR
		);
		return;
	}

	PhaseCurrent measured = Current_GetValue();

	current_u_debug = measured.u;
	current_v_debug = measured.v;
	current_w_debug = measured.w;

	// Stop immediately when the measured current exceeds the limit
	if((MOTOR_OVERCURRENT_LIMIT_A > 0.0f) && (Current_GetMaxAbs() >= MOTOR_OVERCURRENT_LIMIT_A))
	{
		if(overcurrent_captured == 0U)
		{
			overcurrent_u_snapshot = measured.u;
			overcurrent_v_snapshot = measured.v;
			overcurrent_w_snapshot = measured.w;

			overcurrent_hall_snapshot = Hall_ReadState();
			overcurrent_command_snapshot = VoltageRef;
			overcurrent_captured = 1U;
		}
		Control_TripFault(CONTROL_FAULT_OVERCURRENT);
		return;
	}

	// Read throttle and bus voltage sequently
	uint16_t throttle_raw = Throttle_ADC_Read();
	uint16_t voltage_raw = ADC_BusVoltage_Read();

	if(ADC_HasFault() != 0U)
	{
		Control_TripFault(CONTROL_FAULT_ADC);
		return;
	}

	throttle_adc = throttle_raw;
	throttle_voltage = ADC_RawToVoltage(throttle_raw);
	throttle_percent = Throttle_GetPercent(throttle_raw);

	bus_voltage_adc = voltage_raw;
	bus_voltage = ADC_RawToBusVoltage(voltage_raw);

	// Read one debounced button event
	uint8_t press_event = Switch_GetPressEvent();

	if(press_event != 0U)
		switch_press_count++;

	// Update control using the latest measurement
	uint8_t hall_code = Hall_ReadState();
	uint8_t input_fault = Throttle_HasFault();

	// Update control and commutation at the timer rate
	Control_Update(press_event, throttle_percent, hall_code, input_fault);
}


void Disable_PWM(void)
{
	// Disable main output first
	TIM1->BDTR &= ~TIM_BDTR_MOE;

	// Disable all phase channels
	TIM1->CCER &= ~(
			TIM_CCER_CC1E | TIM_CCER_CC1NE |
			TIM_CCER_CC2E | TIM_CCER_CC2NE |
			TIM_CCER_CC3E | TIM_CCER_CC3NE
	);
}


void Enable_PWM(void)
{
	// Enable main output
	TIM1->BDTR |= TIM_BDTR_MOE;
}


uint8_t PWM_IsOutputEnabled(void)
{
	uint32_t channel_mask =
			TIM_CCER_CC1E | TIM_CCER_CC1NE |
			TIM_CCER_CC2E | TIM_CCER_CC2NE |
			TIM_CCER_CC3E | TIM_CCER_CC3NE;

	return (uint8_t)(
			((TIM1->CR1 & TIM_CR1_CEN) != 0U) &&
			((TIM1->BDTR & TIM_BDTR_MOE) != 0U) &&
			((TIM1->CCER & channel_mask) != 0U)
	);
}


























