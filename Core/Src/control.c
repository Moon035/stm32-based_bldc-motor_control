#include "control.h"
#include "hall.h"
#include "timer.h"
#include "current.h"
#include "motor_config.h"

#define PWM_TEST_MAX_PERCENT 10U
#define MOTOR_OUTPUT_ENABLED 1U
#define HALL_STARTUP_TIMEOUT_MS 1000U
#define HALL_RUNNING_TIMEOUT_MS 1000U

volatile uint32_t pwm_enable_count = 0U;
volatile uint32_t pwm_cr1_snapshot = 0U;
volatile uint32_t pwm_bdtr_snapshot = 0U;
volatile uint32_t pwm_ccer_snapshot = 0U;
volatile uint32_t pwm_command_snapshot = 0U;
volatile uint8_t pwm_hall_snapshot = 0U;

volatile uint32_t pwm_command_peak = 0U;
volatile uint32_t pwm_ccr1_at_peak = 0U;
volatile uint32_t pwm_ccr2_at_peak = 0U;
volatile uint32_t pwm_ccr3_at_peak = 0U;

static volatile ControlState control_state = CONTROL_STOPPED;
static volatile uint8_t start_ready = 0U;
static volatile ControlFault control_fault = CONTROL_FAULT_NONE;


static void Control_StopOutput(void)
{
	// Disable hardware before clearing the command
	Disable_PWM();
	StartFlag = 0U;
	VoltageRef = 0U;
	Hall_ResetTimeout();
}


void Control_TripFault(ControlFault fault)
{
	if(fault == CONTROL_FAULT_NONE)
		return;

	uint32_t saved_primask = __get_PRIMASK();
	__disable_irq();

	// Preserve the first fault
	if(control_state != CONTROL_FAULT)
	{
		control_fault = fault;
		control_state = CONTROL_FAULT;
	}

	start_ready = 0U;
	Control_StopOutput();

	__set_PRIMASK(saved_primask);
}


void Control_Init(void)
{
	// Disable outputs and clear the drive command
	Disable_PWM();
	StartFlag = 0U;
	VoltageRef = 0U;

	control_state = CONTROL_STOPPED;
	control_fault = CONTROL_FAULT_NONE;
	start_ready = 0U;

	Hall_ResetTimeout();

}


ControlState Control_GetState(void)
{
	return control_state;
}


ControlFault Control_GetFault(void)
{
	return control_fault;
}


uint8_t Control_IsStartReady(void)
{
	return start_ready;
}



void Control_Update(uint8_t press_event, float throttle_percent, uint8_t hall_code, uint8_t throttle_fault)
{
	start_ready = 0U;

	// Require a configured current limit
	if(!(MOTOR_OVERCURRENT_LIMIT_A > 0.0f))
	{
		Control_TripFault(CONTROL_FAULT_CONFIGURATION);
		return;
	}

	// Stop on an over-limit current sample
	if(Current_GetMaxAbs() >= MOTOR_OVERCURRENT_LIMIT_A)
	{
		Control_TripFault(CONTROL_FAULT_OVERCURRENT);
		return;
	}

	// Keep outputs disabled till bench validation is complete
	if(MOTOR_OUTPUT_ENABLED == 0U)
	{
		Disable_PWM();
		StartFlag = 0U;
	}

	// Monitor only while drive outputs are enabled
	uint8_t drive_active = (uint8_t)((control_state == CONTROL_ARMED) && (StartFlag != 0U) && (PWM_IsOutputEnabled() != 0U));

	uint8_t hall_timeout = Hall_HasTimedOut(drive_active, HALL_STARTUP_TIMEOUT_MS, HALL_RUNNING_TIMEOUT_MS);


	// Preserve the first fault till reinitialization
	if(control_state != CONTROL_FAULT)
	{
		if(throttle_fault != 0U)
			control_fault = CONTROL_FAULT_THROTTLE;
		else if((hall_code < 1U) || (hall_code > 6U))
			control_fault = CONTROL_FAULT_HALL;
		else if(!(throttle_percent >= 0.0f && throttle_percent <= 100.0f))
			control_fault = CONTROL_FAULT_COMMAND;
		else if(hall_timeout != 0U)
			control_fault = CONTROL_FAULT_HALL_TIMEOUT;

		if(control_fault != CONTROL_FAULT_NONE)
			control_state = CONTROL_FAULT;
	}


	// Keep faults latched till reinitialization
	if(control_state == CONTROL_FAULT)
	{
		Control_StopOutput();
		return;
	}

	// Start only with the throttle released
	start_ready = (uint8_t)(throttle_percent == 0.0f);

	// One press arms; the next press stops
	if(press_event != 0U)
	{
		if(control_state == CONTROL_ARMED)
		{
			control_state = CONTROL_STOPPED;
		}
		else if(start_ready != 0U)
		{
			control_state = CONTROL_ARMED;
		}
	}

	// Clear the command while stopped
	if(control_state != CONTROL_ARMED)
	{
		Control_StopOutput();
		return;
	}

	// Map throttle to the limited PWM command
	VoltageRef = (uint32_t)(throttle_percent * (float)CNT_MAX * (float)PWM_TEST_MAX_PERCENT / 10000.0f);

	// Stop outputs when the throttle command is zero
	if(VoltageRef == 0U)
	{
		Control_StopOutput();
		return;
	}

	// Preview the command with outputs disabled
	if(MOTOR_OUTPUT_ENABLED == 0U)
	{
		Disable_PWM();
		StartFlag = 0U;
		Hall_ResetTimeout();
		return;
	}

	// Read the latest Hall input before preparing outputs
	uint8_t latest_hall = Hall_ReadState();

	if((latest_hall < 1U) || (latest_hall > 6U))
	{
		control_fault = CONTROL_FAULT_HALL;
		control_state = CONTROL_FAULT;
		start_ready = 0U;
		Control_StopOutput();
		return;
	}

	// Prepare the phase pattern before enabling outputs
	StartFlag = 1U;
	Update_Switching_Pattern(latest_hall);

	// Don't enable outputs if pattern preparation stopped the drive
	if((StartFlag == 0U) || (VoltageRef == 0U))
	{
		Control_StopOutput();
		return;
	}

	// Enable the prepared phase outputs
	Enable_PWM();

	// Record compare values at the highest command
	if(VoltageRef > pwm_command_peak)
	{
		pwm_ccr1_at_peak = TIM1->CCR1;
		pwm_ccr2_at_peak = TIM1->CCR2;
		pwm_ccr3_at_peak = TIM1->CCR3;
		pwm_command_peak = VoltageRef;
	}

	// Capture the first output-enable attempt
	if(pwm_enable_count == 0U)
	{
		pwm_cr1_snapshot = TIM1->CR1;
		pwm_bdtr_snapshot = TIM1->BDTR;
		pwm_ccer_snapshot = TIM1->CCER;
		pwm_command_snapshot = VoltageRef;
		pwm_hall_snapshot = latest_hall;
		pwm_enable_count = 1U;
	}

	// Start or continue Hall timeout monitoring
	if(Hall_HasTimedOut(PWM_IsOutputEnabled(), HALL_STARTUP_TIMEOUT_MS, HALL_RUNNING_TIMEOUT_MS) != 0U)
	{
		control_fault = CONTROL_FAULT_HALL_TIMEOUT;
		control_state = CONTROL_FAULT;
		start_ready = 0U;
		Control_StopOutput();
	}
}




















