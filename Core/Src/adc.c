#include"adc.h"
#include"timer.h"

extern volatile uint32_t msTicks;
static volatile uint8_t adc_fault = 0U;


// TIM2 counter: 54MHz, conversion timneout: 20us
#define ADC_TIMEOUT_TICKS (54U * 20U)

static uint8_t ADC_WaitForConversion(ADC_TypeDef *adc, uint32_t start_ticks)
{
	while((adc->SR & ADC_SR_EOC) == 0U)
	{
		uint32_t now_ticks = TIM2->CNT;
		uint32_t elapsed_ticks;

		// Handle the TIM2 counter wrapping at ARR
		if(now_ticks >= start_ticks)
		{
			elapsed_ticks = now_ticks - start_ticks;
		}
		else
		{
			elapsed_ticks = (TIM2->ARR - start_ticks) + 1U + now_ticks;
		}

		if(elapsed_ticks >= ADC_TIMEOUT_TICKS)
		{
			adc_fault = 1U;
			Disable_PWM();
			return 0U;
		}
	}
	return 1U;
}

void Initialize_ADC(void)
{
	GPIOA->MODER &= ~(3U << (7 * 2));
	GPIOA->MODER |= (3U << (7 * 2));		// GPIOA - PA7: Anlaog

	GPIOA->MODER &= ~(3U << (3 * 2));
	GPIOA->MODER |= (3U << (3 * 2));

	// PA0, PA1, PA2: analog inputs for phase currents
	GPIOA->MODER &= ~0x3FU;
	GPIOA->MODER |= 0x3FU;

	GPIOA->PUPDR &= ~(3U << (7 * 2));
	GPIOA->PUPDR &= ~(3U << (3 * 2));
	GPIOA->PUPDR &= ~0x3FU;
	ADC->CCR = 0x00000000;	// Independent mode, ADC clock: 27MHz

	// ADC sampling time - Channel 0-7 to 15 cycle
	ADC1->SMPR2 = 0x00249249U;
	ADC2->SMPR2 = 0x00249249U;
	ADC3->SMPR2 = 0x00249249U;

	// ADC 1 Configuration - PA0(IN0), PA6(IN6)
	ADC1->CR1 = 0x00000000;
	ADC1->CR2 = 0x00000000;
	ADC1->SQR1 = 0x00000000;
	ADC1->SQR3 = 0x00000000;

	// ADC2 Configuration - PA(IN1), PA7(IN7)
	ADC2->CR1 = 0x00000000;
	ADC2->CR2 = 0x00000000;
	ADC2->SQR1 = 0x00000000;
	ADC2->SQR3 = 0x00000001;

	// ADC3 setting - PA2(IN2), PA2(IN3)
	ADC3->CR1 = 0x00000000;
	ADC3->CR2 = 0x00000000;
	ADC3->SQR1 = 0x00000000;
	ADC3->SQR3 = 0x00000002;

	// Activate ADC
	ADC1->CR2 |= 0x00000001;
	ADC2->CR2 |= 0x00000001;
	ADC3->CR2 |= 0x00000001;
}


uint16_t Throttle_ADC_Read(void)
{
	if(adc_fault != 0U)
		return 0U;

	// Select PA7: ADC2 channel 1
	ADC2->SQR3 = 7U;

	uint32_t start_ticks = TIM2->CNT;
	ADC2->CR2 |= ADC_CR2_SWSTART;

	if(ADC_WaitForConversion(ADC2, start_ticks) == 0U)
		return 0U;

	return (uint16_t)ADC2->DR;
}


float ADC_RawToVoltage(uint16_t raw)
{
	return (float)raw * 3.3f / 4095.0f;
}


uint32_t ADC_HasFault(void)
{
	return adc_fault;
}


uint16_t ADC_BusVoltage_Read(void)
{
	if(adc_fault != 0U)
		return 0U;

	// Select PA3: ADC3 channel 3
	ADC3->SQR3 = 3U;

	uint32_t start_ticks = TIM2->CNT;
	ADC3->CR2 |= ADC_CR2_SWSTART;

	if(ADC_WaitForConversion(ADC3, start_ticks) == 0U)
		return 0U;

	return (uint16_t)ADC3->DR;
}


float ADC_RawToBusVoltage(uint16_t raw)
{
	const float divider_gain = (82000.0f + 4990.0f) / 4990.0f;
	return ADC_RawToVoltage(raw) * divider_gain;
}


uint8_t ADC_PhaseCurrents_Read(ADC_PhaseRaw *sample)
{
	if(adc_fault != 0U)
		return 0U;

	// Select phase-current channels
	ADC1->SQR3 = 0U;
	ADC2->SQR3 = 1U;
	ADC3->SQR3 = 2U;

	uint32_t start_ticks = TIM2->CNT;

	// Start the three conversions
	ADC1->CR2 |= ADC_CR2_SWSTART;
	ADC2->CR2 |= ADC_CR2_SWSTART;
	ADC3->CR2 |= ADC_CR2_SWSTART;

	// Share one timeout deadline across all three ADCs
	if(ADC_WaitForConversion(ADC1, start_ticks) == 0U)
		return 0U;

	if(ADC_WaitForConversion(ADC2, start_ticks) == 0U)
		return 0U;

	if(ADC_WaitForConversion(ADC3, start_ticks) == 0U)
		return 0U;

	// Read results and clear EOC flags
	sample->u = (uint16_t)ADC1->DR;
	sample->v = (uint16_t)ADC2->DR;
	sample->w = (uint16_t)ADC3->DR;

	return 1U;
}






























