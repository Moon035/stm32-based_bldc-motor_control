#include"tasks.h"
#include"clock.h"
#include"uart.h"
#include"hall.h"
#include"control.h"
#include"gpio.h"
#include"adc.h"
#include"throttle.h"
#include"rpm.h"
#include"current.h"
#include"ble.h"
#include<stdio.h>

extern volatile uint32_t msTicks;

extern volatile uint16_t throttle_adc;
extern volatile float throttle_voltage;

extern volatile float throttle_percent;
extern volatile uint8_t hall_state;

extern volatile uint8_t start_ready_debug;
extern volatile ControlState control_state_debug;
extern volatile ControlFault control_fault_debug;

extern volatile uint8_t hall_a_debug;
extern volatile uint8_t hall_b_debug;
extern volatile uint8_t hall_c_debug;

extern volatile uint32_t tim2_count;
extern volatile uint32_t pwm_gpio_mode_debug;
extern volatile uint32_t pwm_gpio_af_debug;

extern volatile float motor_rpm_debug;

extern volatile uint16_t bus_voltage_adc;
extern volatile float bus_voltage;

extern volatile float current_u_debug;
extern volatile float current_v_debug;
extern volatile float current_w_debug;
extern volatile uint8_t current_sample_valid_debug;

static volatile uint8_t task_10ms_pending = 0U;
static volatile uint8_t task_100ms_pending = 0U;
static volatile uint8_t task_500ms_pending = 0U;
static volatile uint8_t task_1sec_pending = 0U;

static void Task_1ms(void);
static void Task_10ms(void);
static void Task_100ms(void);
static void Task_500ms(void);
static void Task_1sec(void);

void Scheduler(void)
{
	Task_1ms();

	if((msTicks % 10U) == 0U)
		task_10ms_pending = 1U;

	if((msTicks % 100U) == 0U)
		task_100ms_pending = 1U;

	if((msTicks % 500U) == 0U)
		task_500ms_pending = 1U;

	if((msTicks % 1000U) == 0U)
		task_1sec_pending = 1U;
}


static void Task_1ms(void)
{

}


void Tasks_Init(void)
{
	task_10ms_pending = 0U;
	task_100ms_pending = 0U;
	task_500ms_pending = 0U;
	task_1sec_pending = 0U;
	RPM_Init();
}


void Tasks_Run(void)
{
	if(task_1sec_pending != 0U)
	{
		task_1sec_pending = 0U;
		Task_1sec();
	}
	else if(task_10ms_pending != 0U)
	{
		task_10ms_pending = 0U;
		Task_10ms();
	}
	else if(task_100ms_pending != 0U)
	{
		task_100ms_pending = 0U;
		Task_100ms();
	}
	else if(task_500ms_pending != 0U)
	{
		task_500ms_pending = 0U;
		Task_500ms();
	}
}


static void Task_10ms(void)
{
	RPM_Update();
	motor_rpm_debug = RPM_GetValue();
}


static void Task_100ms(void)
{

	// Monitor control status
	start_ready_debug = Control_IsStartReady();
	control_state_debug = Control_GetState();
	control_fault_debug = Control_GetFault();

	// Indicate a latched fault
	FLT_LED_OnOff(control_state_debug == CONTROL_FAULT);

	// Read all Hall inputs from one snapshot
	uint32_t hall_pins = GPIOD->IDR;

	hall_a_debug = (uint8_t)(hall_pins & 1U);
	hall_b_debug = (uint8_t)((hall_pins >> 1) & 1U);
	hall_c_debug = (uint8_t)((hall_pins >> 2) & 1U);

	tim2_count = TIM2->CNT;

	// Monitor PWM pin configuration
	pwm_gpio_mode_debug = (GPIOE->MODER >> 16) & 0xFFFU;
	pwm_gpio_af_debug = GPIOE->AFR[1] & 0xFFFFFFU;
}



static void Task_500ms(void)
{
	uint32_t saved_primask = __get_PRIMASK();
	__disable_irq();

	float throttle_value = throttle_percent;
	float voltage_value = bus_voltage;
	float current_u = current_u_debug;
	float current_v = current_v_debug;
	float current_w = current_w_debug;

	uint8_t hall = hall_state;
	uint32_t command = VoltageRef;
	ControlState state = Control_GetState();
	ControlFault fault = Control_GetFault();

	__set_PRIMASK(saved_primask);

	uint32_t throttle = (uint32_t)throttle_value;
	uint32_t rpm = (uint32_t)RPM_GetValue();
	uint32_t voltage_mv = (uint32_t)(voltage_value * 1000.0f);

	int32_t current_u_ma = (int32_t)(current_u * 1000.0f);
	int32_t current_v_ma = (int32_t)(current_v * 1000.0f);
	int32_t current_w_ma = (int32_t)(current_w * 1000.0f);

	char message[192];

	int length = snprintf(
			message,
			sizeof(message),
			"TH:%lu,HALL:%u,CMD:%lu,STATE:%u,FAULT:%u,RPM:%lu,VDC_MV:%lu,IU_MA:%ld,IV_MA:%ld,IW_MA:%ld\r\n",
			(unsigned long)throttle,
			(unsigned int)hall,
			(unsigned long)command,
			(unsigned int)state,
			(unsigned int)fault,
			(unsigned long)rpm,
			(unsigned long)voltage_mv,
			(long)current_u_ma,
			(long)current_v_ma,
			(long)current_w_ma
	);

	if((length > 0) && ((unsigned int)length < sizeof(message)))
	{
		(void)UART_TrySendString(message);
		(void)BLE_TrySendString(message);
	}
}


static void Task_1sec(void)
{

}



















