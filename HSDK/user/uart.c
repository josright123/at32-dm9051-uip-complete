#include <stdio.h>
#include <stdarg.h>
#include "at32f413.h"
#include "uart.h"

/* USART1: PA9 = TX, PA10 = RX */
#define PINS_UART					USART1
#define PINS_UART_CRM_CLK			CRM_USART1_PERIPH_CLOCK
#define PINS_UART_TX_GPIO_CRM_CLK	CRM_GPIOA_PERIPH_CLOCK
#define PINS_UART_TX_GPIO			GPIOA
#define PINS_UART_TX_PIN			GPIO_PINS_9
#define PINS_UART_RX_GPIO			GPIOA
#define PINS_UART_RX_PIN			GPIO_PINS_10

void hal_usart_at_command_trans_init_std(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
{
	gpio_init_type gpio_init_struct;

	crm_periph_clock_enable(PINS_UART_CRM_CLK, TRUE);
	crm_periph_clock_enable(PINS_UART_TX_GPIO_CRM_CLK, TRUE);
	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
	gpio_init_struct.gpio_pins = PINS_UART_TX_PIN;
	gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
	gpio_init(PINS_UART_TX_GPIO, &gpio_init_struct);

	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
	gpio_init_struct.gpio_pins = PINS_UART_RX_PIN;
	gpio_init_struct.gpio_pull = GPIO_PULL_UP;
	gpio_init(PINS_UART_RX_GPIO, &gpio_init_struct);

	usart_init(PINS_UART, baudrate, (usart_data_bit_num_type)wordlen,
		(usart_stop_bit_num_type)stop);
	usart_parity_selection_config(PINS_UART, (usart_parity_selection_type)parity);
	usart_transmitter_enable(PINS_UART, TRUE);
	usart_receiver_enable(PINS_UART, TRUE);
	usart_enable(PINS_UART, TRUE);
}

void hal_uart_at_trans_write_byte(uint8_t byte)
{
	while (usart_flag_get(PINS_UART, USART_TDBE_FLAG) == RESET);
	usart_data_transmit(PINS_UART, byte);
}

void hhal_board_print(const uint8_t *src, uint16_t len)
{
	uint16_t k ;
	
	for (k = 0; k < len; k++)
		hal_uart_at_trans_write_byte((uint8_t)*src++);
}

void app_hal_print(const char *format, ...)
{
//	while (*s)
//		hal_uart_at_trans_write_byte((uint8_t)*s++);
	
	char at_tmpstr[256];
	va_list args;
	uint16_t txlen;

	va_start(args, format);
	txlen = vsnprintf(at_tmpstr, sizeof(at_tmpstr), format, args);
	va_end(args);

	if (txlen > sizeof(at_tmpstr) - 1) {
		txlen = sizeof(at_tmpstr) - 1;
	}

	hhal_board_print((const uint8_t *)at_tmpstr, txlen);
}
