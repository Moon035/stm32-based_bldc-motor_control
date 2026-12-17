#include"gpio.h"

extern volatile uint32_t msTicks;

static uint8_t switch_candidate = 0U;
static uint8_t switch_stable = 0U;
static uint8_t switch_armed = 0U;
static uint32_t switch_changed_ms = 0U;

void FLT_LED_Init(void)
{
	RCC->AHB1ENR |= (1U << 2);

	GPIOC->ODR |= (1U << 6);

	GPIOC->MODER &= ~(3U << (6 * 2));
	GPIOC->MODER |= (1U << (6 * 2));

	GPIOC->OSPEEDR |= (3U << (6 * 2));

}

void Switch_Init(void)
{
	RCC->AHB1ENR |= (1U << 3);
	GPIOD->MODER &= ~(3U << (4 * 2));
	GPIOD->PUPDR &= ~(3U << (4 * 2));
	GPIOD->PUPDR |= (1U << (4 * 2));
}

void FLT_LED_OnOff(uint8_t on)
{
	if(on)
	{
		// on: low - LED on
		GPIOC->BSRR = (1U << (6 + 16));
	}
	else
	{
		// on: high - LED off
		GPIOC->BSRR = (1U << 6);
	}
}

uint8_t Switch_IsPressed(void)
{
	// PD4 is LOW when pressed
	return (uint8_t)((GPIOD->IDR & (1U << 4)) == 0U);
}

void Switch_ResetPressEvent(void)
{
	switch_candidate = Switch_IsPressed();
	switch_stable = switch_candidate;
	switch_changed_ms = msTicks;
	switch_armed = 0U;
}

uint8_t Switch_GetPressEvent(void)
{
	uint8_t pressed = Switch_IsPressed();
	uint32_t now = msTicks;

	if(pressed != switch_candidate)
	{
		switch_candidate = pressed;
		switch_changed_ms = now;
	}

	if((now - switch_changed_ms) < 20U)
		return 0U;

	// Arm only after a stable release
	if(switch_candidate == 0U)
	{
		switch_stable = 0U;
		switch_armed = 1U;
		return 0U;
	}

	// Report one event per press
	if(switch_stable == 0U)
	{
		switch_stable = 1U;

		if(switch_armed != 0U)
		{
			switch_armed = 0U;
			return 1U;
		}
	}
	return 0U;
}

















