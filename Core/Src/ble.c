#include"ble.h"

#define BLE_TX_BUFFER_SIZE 192U

static char ble_tx_buffer[BLE_TX_BUFFER_SIZE];
static volatile uint32_t ble_tx_length = 0U;
static volatile uint32_t ble_tx_index = 0U;
static volatile uint8_t ble_tx_busy = 0U;

void Initialize_BLE(void)
{
	GPIOD->MODER &= ~((3U << 16) | (3U << 18));
	GPIOD->MODER |= (2U << 16) | (2U << 18);

	GPIOD->AFR[1] &= ~((0xFU << 0) | (0xFU << 4));
	GPIOD->AFR[1] |= (7U << 0) | (7U << 4);

	GPIOD->OTYPER &= ~(1U << 8);
	GPIOD->OSPEEDR &= ~(3U << 16);
	GPIOD->OSPEEDR |= (2U << 16);

	GPIOD->PUPDR &= ~((3U << 16) | (3U << 18));
	GPIOD->PUPDR |= (1U << 18);

	USART3->CR1 = 0U;
	USART3->CR2 = 0U;
	USART3->CR3 = 0U;

	RCC->DCKCFGR2 &= ~RCC_DCKCFGR2_USART3SEL;
	USART3->BRR = 5625U;

	ble_tx_length = 0U;
	ble_tx_index = 0U;
	ble_tx_busy = 0U;

	USART3->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;

	while((USART3->ISR & (USART_ISR_TEACK | USART_ISR_REACK)) != (USART_ISR_TEACK | USART_ISR_REACK));

	NVIC_SetPriority(USART3_IRQn, 3U);
	NVIC_ClearPendingIRQ(USART3_IRQn);
	NVIC_EnableIRQ(USART3_IRQn);
}


uint8_t BLE_TrySendString(const char *text)
{
	if((text == 0) || (ble_tx_busy != 0U))
		return 0U;

	uint32_t length = 0U;

	while(text[length] != '\0')
	{
		if(length >= (BLE_TX_BUFFER_SIZE - 1U))
			return 0U;

		length++;
	}

	if(length == 0U)
		return 0U;

	for(uint32_t i = 0U; i < length; i++)
	{
		ble_tx_buffer[i] = text[i];
	}

	ble_tx_index = 0U;
	ble_tx_length = length;
	ble_tx_busy = 1U;

	__DMB();
	USART3->CR1 |= USART_CR1_TXEIE;

	return 1U;
}


void USART3_IRQHandler(void)
{
	if(((USART3->CR1 & USART_CR1_TXEIE) != 0U) && ((USART3->ISR & USART_ISR_TXE) != 0U))
	{
		if(ble_tx_index < ble_tx_length)
		{
			USART3->TDR = (uint8_t)ble_tx_buffer[ble_tx_index];
			ble_tx_index++;
		}
		else
		{
			USART3->CR1 &= ~USART_CR1_TXEIE;
			ble_tx_busy = 0U;
		}
	}
}


















