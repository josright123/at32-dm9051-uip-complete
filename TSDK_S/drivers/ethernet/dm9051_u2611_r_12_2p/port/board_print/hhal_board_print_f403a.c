#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
//#include "mh22xx.h"
#include "at32f403a_407_board.h"
#include "at32f403a_407_clock.h"

/**
 * @Definition USART2
 * @brief USART No for B AT command USART interface.
 */
//#define AT32_CMD_USART					USART2 // at cmd usaet interface
#define PINS_UART                       	USART1

/**
 * @file hhal_board_print.c
 * @brief Board print implementation for AT command USART interface.
 */
/* Only for AT command USART interface
 * Only, this function is used for
 * sending data through the AT command USART interface.
 */
//Since previous is process through format and variable arguments, 
// this function now directly sends raw data through the AT command USART interface.
// previous is hal_board_print(const char *format, ...)=
void hhal_board_print(const uint8_t *src, uint16_t len)
{
	uint16_t k ;
	
	for (k = 0; k < len; k++) {
	//void hal_uart_at_trans_write_byte(uint8_t byte)
	//{
	//	while (USART_GetFlagStatus(AT32_CMD_USART, USART_FLAG_TXE) == RESET) {
	//	}
	//	USART_SendData(AT32_CMD_USART, src[k]);
	//}
	//void hal_uart_at_trans_write_byte(uint8_t byte)
	//{
		while(usart_flag_get(PINS_UART, USART_TDBE_FLAG) == RESET);
		usart_data_transmit(PINS_UART, (uint8_t)src[k]);
	//}
	}
}
