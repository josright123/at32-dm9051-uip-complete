/**
  **************************************************************************
  * @file     at32f403a_407_board.c
  * @version  v2.0.0
  * @date     2020-11-02
  * @brief    set of firmware functions to manage leds and push-button.
  *           initialize delay function.
  **************************************************************************
  *                       Copyright notice & Disclaimer
  *
  * The software Board Support Package (BSP) that is made available to
  * download from Artery official website is the copyrighted work of Artery.
  * Artery authorizes customers to use, copy, and distribute the BSP
  * software and its related documentation for the purpose of design and
  * development in conjunction with Artery microcontrollers. Use of the
  * software is governed by this copyright notice and the following disclaimer.
  *
  * THIS SOFTWARE IS PROVIDED ON "AS IS" BASIS WITHOUT WARRANTIES,
  * GUARANTEES OR REPRESENTATIONS OF ANY KIND. ARTERY EXPRESSLY DISCLAIMS,
  * TO THE FULLEST EXTENT PERMITTED BY LAW, ALL EXPRESS, IMPLIED OR
  * STATUTORY OR OTHER WARRANTIES, GUARANTEES OR REPRESENTATIONS,
  * INCLUDING BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY,
  * FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT.
  *
  **************************************************************************
  */
#include <stdarg.h> //#include <stdio.h>
#include <string.h>
#include "at32f413_board.h"
#include "at32f413_clock.h"

#include "uipopt.h"
#include "developer_conf.h"
#include "main_control.h" //"developer_conf.h"
//#include "etherbridge.h"
//#include "trans_level.h"
//#include "trans_level2.h"
#include "trans_strings.h"

#define UART_USE_SEMIHOST_EN 				1  //temp (v.s. 'MICROLIB' in Options --> Target)

void USART1_IRQHandler(void)
{
	int16_t byte = hal_uart_at_trans_try_read_byte();

	if (byte >= 0)
		u2eth_rx_isr_push_byte((uint8_t)byte);
}

void USART2_IRQHandler(void)
{
//	(void)hal_uart_debug_try_read_byte();
	int16_t byte = hal_uart_debug_try_read_byte();
	
	if (byte >= 0) {
		if (byte == 0x0d) {
			SER_PutChar(byte);
			SER_PutChar(lf());
		}
	}
		
}

//void CLK_Configuration_f413(void)
//{
//	nvic_priority_group_config(NVIC_PRIORITY_GROUP_4);
//	system_clock_config();
//}

//void CLK_Configuration(void)
//{
//	CLK_Configuration_f413();
//}

//void usart_debug_udp_print_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
//{
//}

//int SER_PutChar(int ch)
//{
//	while (usart_flag_get(TEST_UART_UART, USART_TDBE_FLAG) == RESET);
//	usart_data_transmit(TEST_UART_UART, ch);
//	return ch;
//}

#if UART_USE_SEMIHOST_EN
#if (__ARMCC_VERSION > 6000000)
__asm (".global __use_no_semihosting\n\t");
void _sys_exit(int x)
{
	x = x;
}
void _ttywrch(int ch)
{
	ch = ch;
}
FILE __stdout;
#else
#ifdef __CC_ARM
#pragma import(__use_no_semihosting)
struct __FILE
{
	int handle;
};
FILE __stdout;
void _sys_exit(int x)
{
	x = x;
}
void _ttywrch(int ch)
{
	ch = ch;
}
#endif
#endif
#endif

#if defined (__GNUC__) && !defined (__clang__)
int _write(int fd, char *pbuffer, int size)
{
	for (int i = 0; i < size; i++)
		__io_putchar(*pbuffer++);
	return size;
}
#endif

//static const char *usart_name[] = {
//	"USART1", "USART2", "USART3", "USART_UNKNOW"
//};

//static const char *parse_usart_name(usart_type *usart_x)
//{
//	if (usart_x == USART1)
//		return usart_name[0];
//	if (usart_x == USART2)
//		return usart_name[1];
//	if (usart_x == USART3)
//		return usart_name[2];
//	return usart_name[3];
//}

//const char *usart_at_command_trans_name(void)
//{
//	return parse_usart_name(PINS_UART);
//}

//void usart_at_command_trans_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
//{
//}

//void atcmd_uart_echo_erase(void)
//{
//#if COMMAND_MODE_ECHO_MODE
//	while (usart_flag_get(PINS_UART, USART_TDBE_FLAG) == RESET);
//	usart_data_transmit(PINS_UART, (uint8_t)'\b');
//	while (usart_flag_get(PINS_UART, USART_TDBE_FLAG) == RESET);
//	usart_data_transmit(PINS_UART, (uint8_t)' ');
//	while (usart_flag_get(PINS_UART, USART_TDBE_FLAG) == RESET);
//	usart_data_transmit(PINS_UART, (uint8_t)'\b');
//#endif
//}

//void atcmd_uart_echo_char(char ch)
//{
//#if COMMAND_MODE_ECHO_MODE
//	while (usart_flag_get(PINS_UART, USART_TDBE_FLAG) == RESET);
//	usart_data_transmit(PINS_UART, ch);
//#endif
//}

//void data_mode_uart_echo_char(char ch)
//{
//#if DATA_MODE_ECHO_MODE
//	while (usart_flag_get(PINS_UART, USART_TDBE_FLAG) == RESET);
//	usart_data_transmit(PINS_UART, ch);
//#endif
//}

//void hook_u_writeuart2(uint8_t c)
//{
//	u_writeuart2(c);
//}

//void u_send_uart2_buf(const uint8_t *src, uint16_t len)
//{
//}

/**
 * atcmd_resp_cmd(char *uartTXstr) : at uart response message.
 * AT command: kaconfig 10 5 5
 */
//void atcmd_resp_cmd(const char *uartTXstr)
//{
//		uint8_t txlen = strlen(uartTXstr);
//		//uint8_t i;
//		
//		hook_u_writeuart2('+');

//		u_send_uart2_buf((const uint8_t *)uartTXstr, txlen);
//		//for(i=0; i<txlen; i++) {
//		//	hook_u_writeuart2(uartTXstr[i]);	
//		//}

//		atcmd_baseline();
//}
