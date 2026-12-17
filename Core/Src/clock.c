#include"clock.h"

volatile uint32_t msTicks = 0U;

void Initialize_MCU(void)
{
	//Improve performance, using data cache
	SCB_EnableICache();		// Enable L1 instruction cache
	SCB_EnableDCache();		// Enable L1 data cache

	// Configure ART, prefetch and Flash wait states
	FLASH->ACR = 0x00000307U;
	while((FLASH->ACR & 0xFU) != 7U);	// wait till Flash latency is set

	//HSE, PLL configuration. System Clock: 216MHz
	RCC->CR |= 0x00010001U;	// Turn on HSI, HSE
	while((RCC->CR & 0x00000002) == 0);	// Wait till HSI is ready
	RCC->CFGR = 0x00000000;		// SYSCLK = HSI till we setup PLL
	while((RCC->CFGR & 0x0000000C) != 0);	// wait till SYSCLK = HSI

	RCC->CR = 0x00010001;	// PLL off, HSE on, HSI on
	while((RCC->CR & (1U << 25)) != 0U);	// wait till PLL is stopped
	while((RCC->CR & (1U << 17)) == 0U);	// wait till HSE is ready

	RCC->PLLCFGR = 8U				// PLLM: / 8
				| (216U << 6)		// PLLN: x 216
				| (1U << 22)		// PLL: source: HSE
				| (9U << 24);		// PLLQ: /9 (48MHz)
	RCC->CR |= 1U << 24;			// Enable PLL
	while((RCC->CR & 0x02000000) == 0); // wait till PLL is ready

	// Configure Over-drive to use 216MHz
	RCC->APB1ENR |= 0x10000000;		// PWREN
	PWR->CR1 |= 0x00010000;			// over-drive enable
	while((PWR->CSR1 & 0x00010000) == 0);	// Check over-drive
	PWR->CR1 |= 0x00020000;					// over-drive switching enable
	while((PWR->CSR1 & 0x00020000) == 0);	// Check over-drive switching

	// Final Clock.
		//  SYSCLK = PLL
		// AHB = 216MHz
		// APB1CLK, APB2CLK = 54MHz
	RCC->CFGR = 2U					// SYSCLK: PLL
			 | (0U << 4)			// AHB: /1 (216MHz)
			 | (5U << 10)			// APB1: /4 (54MHz)
			 | (5U << 13)			// APB2: /4 (54MHz)
			 | (2U << 21)			// MCO1: source: HSE
			 | (6U << 27);			// MCO2: SYSCLK / 4

	RCC->DCKCFGR1 = 0x01000000;		// TIMxCLK = 216MHz
	while((RCC->CFGR & 0x0000000C) != 0x00000008);		// wait till SYSCLK = PLL
	SystemCoreClock = 216000000U;		// Update HCLK frequency
	RCC->CR |= 0x00080000;		// Clock Security System on



	// Enable I/O Compensation
	RCC->APB2ENR |= 0x00004000;		// Peripheral Clock (SYSCFG = 1)
	SYSCFG->CMPCR = 0x00000001;		// Enable compensation cell
	while((SYSCFG->CMPCR & (1U << 8)) == 0U);	// Wait until I/O compensation is ready

	// Activate DAC clock
	RCC->APB1ENR |= RCC_APB1ENR_DACEN;

	// Activate GPIOA - PA4, PA5: DAC channel 1, 2 output
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

	// USART2, related GPIO
	RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

	// Enable Bluetooth UART clock
	RCC->APB1ENR |= RCC_APB1ENR_USART3EN;

	// Activate GPIOD - PD5, PD6: USART2 TX, RX
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;

	// Activate TIM2 Clock - 216MHz
	RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

	// ADC1, ADC2, ADC3, TIM1
	RCC->APB2ENR |= 0x00000701;		// Enable ADC1, ADC2, ADC2, TIM1 Clock
	RCC->AHB1ENR |= 0x0000001F;
}


void SysTick_Init(void)
{
	// Reload for a 1ms period at 216MHz
	SysTick->LOAD = 215999U;

	// Clear current counter value
	SysTick->VAL = 0U;

	NVIC_SetPriority(SysTick_IRQn, 0U);

	// Use CPU clock, enable interrupt and counter
	SysTick->CTRL = 7U;
}



void Delay_ms(uint32_t time_ms)
{
	uint32_t start = msTicks;

	while((uint32_t)(msTicks - start) < time_ms)
	{

	}
}



















