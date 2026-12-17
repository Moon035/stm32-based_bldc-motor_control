#include"gpio.h"
#include"clock.h"
#include"adc.h"
#include"throttle.h"
#include"hall.h"
#include"timer.h"
#include"control.h"
#include"uart.h"
#include"tasks.h"
#include"current.h"
#include"ble.h"
#include <stdio.h>

extern volatile uint32_t msTicks;

// Throttle variables
volatile uint16_t throttle_adc = 0U;
volatile float throttle_voltage = 0.0f;
volatile float throttle_percent = 0.0f;

// Hall variable
volatile uint8_t hall_state = 0U;

//debug
volatile uint8_t hall_a_debug = 0U;
volatile uint8_t hall_b_debug = 0U;
volatile uint8_t hall_c_debug = 0U;
volatile uint32_t pd0_mode_debug = 0U;
volatile uint32_t pd0_pull_debug = 0U;
volatile uint32_t tim2_count = 0U;
volatile uint32_t tim2_psc_debug = 0U;
volatile uint32_t tim2_arr_debug = 0U;
volatile uint32_t switch_press_count = 0U;
volatile uint8_t start_ready_debug = 0U;
volatile ControlState control_state_debug = CONTROL_STOPPED;
volatile ControlFault control_fault_debug = CONTROL_FAULT_NONE;
volatile uint32_t pwm_gpio_mode_debug = 0U;
volatile uint32_t pwm_gpio_af_debug = 0U;
volatile float motor_rpm_debug = 0U;
volatile uint16_t bus_voltage_adc = 0U;
volatile float bus_voltage = 0.0f;
volatile uint8_t current_calibrated_debug = 0U;
volatile float current_u_debug = 0.0f;
volatile float current_v_debug = 0.0f;
volatile float current_w_debug = 0.0f;
volatile uint8_t current_sample_valid_debug = 0U;

int main(void)
{
	Initialize_MCU();
	Initialize_UART();
	Initialize_BLE();
	Initialize_TIM2();
	Tasks_Init();
	SysTick_Init();
	Control_Init();

// ------------------- PWM Test Code ------------------------------------------------------
	// Stop counter while configuring test output
//	TIM1->CR1 &= ~TIM_CR1_CEN;
//
//
//	// Set nominal 50% duty
//	TIM1->CCR1 = 2700U;
//
//
//	// Apply buffered settings
//	TIM1->EGR = TIM_EGR_UG;
//	TIM1->SR = 0U;
//
//
//	// Enable CH1 and CH1N only
//	TIM1->CCER = TIM_CCER_CC1E | TIM_CCER_CC1NE;
//
//
//	// Start counter and enable outputs
//	TIM1->CR1 |= TIM_CR1_CEN;
//	TIM1->BDTR |= TIM_BDTR_MOE;
// ----------------------------------------------------------------------------------------




	tim2_psc_debug = TIM2->PSC;
	tim2_arr_debug = TIM2->ARR;

	FLT_LED_Init();
	Switch_Init();
	Switch_ResetPressEvent();
	Initialize_ADC();
	Current_Init();
	current_calibrated_debug = Current_Calibrate();

	if(current_calibrated_debug == 0U)
	{
		Control_TripFault(
				ADC_HasFault() != 0U ? CONTROL_FAULT_ADC : CONTROL_FAULT_CURRENT_SENSOR
		);

		FLT_LED_OnOff(1);

		while(1)
		{
			Tasks_Run();
		}
	}

	Initialize_Hall();

	pd0_mode_debug = GPIOD->MODER & 3U;
	pd0_pull_debug = GPIOD->PUPDR & 3U;

	hall_state = Hall_ReadState();
	Initialize_PWM();


	while(1)
	{
		Tasks_Run();
	}

	return 0;
}
