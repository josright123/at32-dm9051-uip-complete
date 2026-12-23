#include <stdint.h>
#include <stdarg.h> //#include <stdio.h>
#include <string.h>
#include "at32f413.h"

void hal_uart_debug_write_byte(uint8_t byte)
{
//	/* Temp: Can do connect TEST_UART_UART to print-out
//	* no tx test_uart_uart,
//	* because (1) May be No wire these pins, no need tx
//	* because (2) May be initial to USART2(e.g.) not well complete, so hang here ! possible !
//	*/
	while(usart_flag_get(USART1, USART_TDBE_FLAG) == RESET); //_PRINT_UART
	usart_data_transmit(USART1, byte); //_PRINT_UART
}

/* (No connect no Effect) TEST_UART_UART also as TEST_UART_UART
 * (No connect no Effect)
 */
int SER_PutChar(int ch)
{
	hal_uart_debug_write_byte(ch);
	return ch;
}
