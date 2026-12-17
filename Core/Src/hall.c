#include"hall.h"
#include"timer.h"

extern volatile uint8_t hall_state;

uint32_t VoltageRef = 0U;
uint8_t StartFlag = 0U;

uint32_t DutyA = 0U;
uint32_t DutyB = 0U;
uint32_t DutyC = 0U;

extern volatile uint32_t msTicks;
volatile uint32_t hall_last_change_ms = 0U;

static uint8_t timeout_monitoring = 0U;
static uint32_t timeout_seen_change = 0U;
static uint32_t timeout_last_change_seen_ms = 0U;
static uint32_t timeout_reference_ms = 0U;

static int32_t prepared_phase_a = 0;
static int32_t prepared_phase_b = 0;
static int32_t prepared_phase_c = 0;

static volatile uint32_t hall_edge_count = 0U;


void Initialize_Hall(void)
{
	// PD 0, 1, 2 - Input mode
	GPIOD->MODER &= ~0x3FU;

	// Don't use internal pull up & pull down
	GPIOD->PUPDR &= ~0x3FU;

	// Route PD 0, 1, 2 to EXTI 0, 1, 2 (External Interrupt)
	SYSCFG->EXTICR[0] &= ~0xFU;
	SYSCFG->EXTICR[0] |= 3U;

	SYSCFG->EXTICR[0] &= ~(0xFU << 4);
	SYSCFG->EXTICR[0] |= 3U << 4;

	SYSCFG->EXTICR[0] &= ~(0xFU << 8);
	SYSCFG->EXTICR[0] |= (3U << 8);

	// Enable Rising edge and Falling edge
	EXTI->RTSR |= 0x7U;
	EXTI->FTSR |= 0x7U;

	// Clear pending requests on EXTI 0, 1, 2
	EXTI->PR = 0x7U;

	// Unmask interrupts on EXTI 0, 1, 2
	EXTI->IMR |= 0x7U;

	NVIC_SetPriority(EXTI0_IRQn, 1U);
	NVIC_SetPriority(EXTI1_IRQn, 1U);
	NVIC_SetPriority(EXTI2_IRQn, 1U);

	// Enable EXTI 0, 1, 2 interrupts in the NVIC
	NVIC_EnableIRQ(EXTI0_IRQn);
	NVIC_EnableIRQ(EXTI1_IRQn);
	NVIC_EnableIRQ(EXTI2_IRQn);
}


uint8_t Hall_ReadState(void)
{
	uint32_t pins = GPIOD->IDR;

	uint8_t hall_a = pins & 1U;
	uint8_t hall_b = (pins >> 1) & 1U;
	uint8_t hall_c = (pins >> 2) & 1U;

	return (uint8_t)(hall_a * 4U + hall_b * 2U + hall_c);
}


static void Hall_UpdateState(void)
{
	uint8_t next = Hall_ReadState();
	uint8_t previous = hall_state;

	// Record only actual Hall code changes
	if(next != previous)
	{
		uint8_t changed = (uint8_t)(next ^ previous);

		// Count valid transitions with one changed Hall input
		if((previous >= 1U) && (previous <= 6U) && (next >= 1U) && (next <= 6U) && ((changed == 1U) || (changed == 2U) || (changed == 4U)))
		{
			hall_edge_count++;
		}

		hall_last_change_ms = msTicks;
		hall_state = next;
	}
}


void EXTI0_IRQHandler(void)
{
	if((EXTI->PR & (1U << 0)) != 0U)
	{
		// Clear EXTI0 pending flag
		EXTI->PR = (1U << 0);
		Hall_UpdateState();
	}
}


void EXTI1_IRQHandler(void)
{
	if((EXTI->PR & (1U << 1)) != 0U)
	{
		// Clear pending flag
		EXTI->PR = (1U << 1);
		Hall_UpdateState();
	}
}


void EXTI2_IRQHandler(void)
{
	if((EXTI->PR & (1U << 2)) != 0)
	{
		// Clear pending flag
		EXTI->PR = (1U << 2);
		Hall_UpdateState();
	}
}


void Mask_Channel(uint8_t channel)
{
	switch(channel)
	{
		case 1:
		// Disable CH1 and CH1N (U)
			TIM1->CCER &= ~((1U << 0) | (1U << 2));
			break;

		case 2:
		// Disable CH2 and CH2N (V)
			TIM1->CCER &= ~((1U << 4) | (1U << 6));
			break;

		case 3:
		// Disable CH3 and Ch3N (W)
			TIM1->CCER &= ~((1U << 8) | (1U << 10));
			break;

		default:
			break;
	}
}


void Unmask_Channel(uint8_t channel)
{
	switch(channel)
	{
		case 1:
		// Enable U-phase
			TIM1->CCER |= ((1U << 0) | (1U << 2));
			break;

		case 2:
		// Enable V-phase
			TIM1->CCER |= ((1U << 4) | (1U << 6));
			break;

		case 3:
		// Enable W-phase
			TIM1->CCER |= ((1U << 8) | (1U << 10));
			break;

		default:
			break;
	}
}


static void Update_PhaseCompare(int32_t phaseA, int32_t phaseB, int32_t phaseC)
{
	DutyA = CNT_MAX - VoltageRef;
	DutyB = CNT_MAX - VoltageRef;
	DutyC = CNT_MAX - VoltageRef;

	// PWM phase, return phase, or disabled phase
	TIM1->CCR1 = (phaseA == 1) ? DutyA :
				 (phaseA == -1) ? CNT_MAX : 0U;

	TIM1->CCR2 = (phaseB == 1) ? DutyB :
				 (phaseB == -1) ? CNT_MAX : 0U;

	TIM1->CCR3 = (phaseC == 1) ? DutyC :
				 (phaseC == -1) ? CNT_MAX : 0U;
}


void Set_Phases(int32_t phaseA, int32_t phaseB, int32_t phaseC)
{
	// Stop if the PWM command is zero or out of range
	if((StartFlag == 0U) || (VoltageRef == 0U) || (VoltageRef > CNT_MAX))	// 0 <, 5400 >
	{
		Disable_PWM();
		return;
	}

	// Update duty only when the same pattern is already enabled
	if((PWM_IsOutputEnabled() != 0U) && (phaseA == prepared_phase_a) && (phaseB == prepared_phase_b) && (phaseC == prepared_phase_c))
	{
		Update_PhaseCompare(phaseA, phaseB, phaseC);
		return;
	}

	// Keep outputs off while preparing the phase pattern
	Disable_PWM();

	// Prepare all three compare values
	Update_PhaseCompare(phaseA, phaseB, phaseC);

	// Enable only the participating channel pairs
	if((phaseA == 1) || (phaseA == -1))
		Unmask_Channel(1);

	if((phaseB == 1) || (phaseB == -1))
		Unmask_Channel(2);

	if((phaseC == 1) || (phaseC == -1))
		Unmask_Channel(3);

	// Load all compare values while main output is disabled
	TIM1->EGR = TIM_EGR_UG;

	//Remember the prepared pattern
	prepared_phase_a = phaseA;
	prepared_phase_b = phaseB;
	prepared_phase_c = phaseC;
}


void Update_Switching_Pattern(uint8_t hall_state)
{
	switch(hall_state)
	{
		case 1U: // 001: U+, V-, W off
			Set_Phases(1, -1, 0);
			break;
		case 2U: // 010: W+, U-, V off
			Set_Phases(-1, 0, 1);
			break;
		case 3U: // 011: W+, V-, U off
			Set_Phases(0, -1, 1);
			break;
		case 4U: // 100: V+, W-, U off
			Set_Phases(0, 1, -1);
			break;
		case 5U: // 101: U+, W-, V off
			Set_Phases(1, 0, -1);
			break;
		case 6U: // 110: V+, U-, W off
			Set_Phases(-1, 1, 0);
			break;

		default:
			// Stop on an invalid Hall code
			Disable_PWM();
			StartFlag = 0U;
			VoltageRef = 0U;
			break;
	}
}


void Hall_ResetTimeout(void)
{
	timeout_monitoring = 0U;
	timeout_seen_change = 0U;
	timeout_last_change_seen_ms = 0U;
	timeout_reference_ms = 0U;
}


uint8_t Hall_HasTimedOut(uint8_t drive_active, uint32_t startup_timeout_ms, uint32_t running_timeout_ms)
{

	// Don't monitor while outputs are disabled
	if(drive_active == 0U)
	{
		Hall_ResetTimeout();
		return 0U;
	}

	// Capture both timestamps without an interrupt btw reads
	uint32_t saved_primask = __get_PRIMASK();
	__disable_irq();

	uint32_t last_change_ms = hall_last_change_ms;
	uint32_t now_ms = msTicks;

	__set_PRIMASK(saved_primask);


	// Begin the startup interval
	if(timeout_monitoring == 0U)
	{
		timeout_monitoring = 1U;
		timeout_seen_change = 0U;
		timeout_last_change_seen_ms = last_change_ms;
		timeout_reference_ms = now_ms;
		return 0U;
	}

	// Switch to running monitoring after a recorded change
	if(last_change_ms != timeout_last_change_seen_ms)
	{
		timeout_seen_change = 1U;
		timeout_last_change_seen_ms = last_change_ms;
		timeout_reference_ms = last_change_ms;
	}

	uint32_t limit_ms;

	if(timeout_seen_change == 0U)
		limit_ms = startup_timeout_ms;
	else
		limit_ms = running_timeout_ms;

	// Zero disables the timeout for the current stage
	if(limit_ms == 0U)
		return 0U;

	return (uint8_t)((uint32_t)(now_ms - timeout_reference_ms) >= limit_ms);
}


uint32_t Hall_GetEdgeCount(void)
{
	return hall_edge_count;
}


















