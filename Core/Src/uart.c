#include"uart.h"

#define UART_TX_BUFFER_SIZE 192U

static char uart_tx_buffer[UART_TX_BUFFER_SIZE];
static volatile uint32_t uart_tx_length = 0U;
static volatile uint32_t uart_tx_index = 0U;
static volatile uint8_t uart_tx_busy = 0U;


void Initialize_UART(void)
{
	// Clear PD5 and PD6 mode bits
	GPIOD->MODER &= ~((3U << (5 * 2)) | (3U << (6 * 2)));

	// Set PD5 and PD6 to alternate-function mode
	GPIOD->MODER |= (2U << (5 * 2)) | (2U << (6 * 2));

	// Select AF7 (USART2) for PD5 and PD6
	GPIOD->AFR[0] &= ~((0xFU << (5 * 4)) | (0xFU << (6 * 4)));
	GPIOD->AFR[0] |= (7U << (5 * 4)) | (7U << (6 * 4));

	// PD5 TX: push-pull output
	GPIOD->OTYPER &= ~(1U << 5);

	// PD5 TX: high output speed
	GPIOD->OSPEEDR &= ~(3U << (5 * 2));
	GPIOD->OSPEEDR |= (2U << (5 * 2));

	// PD5: no pull, PD6: RX: pull-up
	GPIOD->PUPDR &= ~((3U << ( 5 * 2)) | (3U << (6 * 2)));
	GPIOD->PUPDR |= (1U << (6 * 2));

	// Disable USART2 and reset frame settings
	USART2->CR1 = 0U;

	// One stop bit
	USART2->CR2 = 0U;

	// No hardware flow control
	USART2->CR3 = 0U;

	// USART2 clock source - PCLK1
	RCC->DCKCFGR2 &= ~RCC_DCKCFGR2_USART2SEL;

	// Baud rate: 9600bps at 54 MHz
	USART2->BRR = 5625U;

	// Enable transmitter and receiver
	USART2->CR1 |= USART_CR1_TE | USART_CR1_RE;

	// Enable USART2
	USART2->CR1 |= USART_CR1_UE;

	// Wait till transmitter and receiver are ready
	while((USART2->ISR & (USART_ISR_TEACK | USART_ISR_REACK)) != (USART_ISR_TEACK | USART_ISR_REACK));

	// Give motor control higher priority than UART
	NVIC_SetPriority(USART2_IRQn, 3U);

	// Clear pending requests and enable the interrupt
	NVIC_ClearPendingIRQ(USART2_IRQn);
	NVIC_EnableIRQ(USART2_IRQn);

}


void UART_SendChar(char data)
{
	// Wait till the transmit data register is empty
	while((USART2->ISR & USART_ISR_TXE) == 0U);

	// Write one byte to transmit
	USART2->TDR = (uint8_t)data;
}


void UART_SendString(const char *text)
{
	while(*text != '\0')
	{
		UART_SendChar(*text);
		text++;
	}
}


void USART2_IRQHandler(void)
{
	// Handle transmit requessts only
	if(((USART2->CR1 & USART_CR1_TXEIE) != 0U) && ((USART2->ISR & USART_ISR_TXE) != 0U))
	{
		if(uart_tx_index < uart_tx_length)
		{
			// Send the next byte
			USART2->TDR = (uint8_t)uart_tx_buffer[uart_tx_index];
			uart_tx_index++;
		}
		else
		{
			// Release the buffer after all bytes are submitted
			USART2->CR1 &= ~USART_CR1_TXEIE;
			uart_tx_busy = 0U;
		}
	}
}


uint8_t UART_TrySendString(const char *text)
{
	uint32_t length = 0U;

	// Reject requests while transmitting
	if(uart_tx_busy != 0U)
		return 0U;

	// Check message length
	while(text[length] != '\0')
	{
		if(length >= (UART_TX_BUFFER_SIZE - 1U))
			return 0U;

		length++;
	}

	// Copy the message into the transmit buffer
	for(uint32_t i = 0U; i < length; i++)
	{
		uart_tx_buffer[i] = text[i];
	}

	uart_tx_index = 0U;
	uart_tx_length = length;
	uart_tx_busy = 1U;

	// Start interrupt-driven transmission
	USART2->CR1 |= USART_CR1_TXEIE;

	return 1U;
}


























