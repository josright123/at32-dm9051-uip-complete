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
int SER_PutChar(int ch);

#define UART_IRQHANDLERS_EN 				1  //temp
#define UART_PUTCHAR_AT_COMMAND_EN	0  //temp

#define UART_USE_SEMIHOST_EN 				1  //temp (v.s. 'MICROLIB' in Options --> Target)

#if UART_IRQHANDLERS_EN
static char lf(void)
{
	return '\n';
}

void USART1_IRQHandler(void)
{
	int16_t byte = hal_uart_at_trans_try_read_byte();

#if UART_PUTCHAR_AT_COMMAND_EN
	if (byte >= 0)
		u2eth_rx_isr_push_byte((uint8_t)byte);
#endif
	/*echo test usart1 */
	uint8_t hi = (byte & 0xf0) >> 4;
	if (hi >= 0xa) hi += 0x41 - 0x0a;
	uint8_t lo = byte & 0xf;
	if (lo >= 0xa) lo += 0x41 - 0x0a;
	SER_PutChar('{');
	SER_PutChar('u');
	SER_PutChar('1');
	SER_PutChar(' ');
	SER_PutChar(hi);
	SER_PutChar(lo);
	SER_PutChar('}');
}

void USART2_IRQHandler(void)
{
//	(void)hal_uart_debug_try_read_byte();
	int16_t byte = hal_uart_debug_try_read_byte();
	
	/*echo test usart2 */
	/*echo test usart1 */
	uint8_t hi = (byte & 0xf0) >> 4;
	if (hi >= 0xa) hi += 0x41 - 0x0a;
	uint8_t lo = byte & 0xf;
	if (lo >= 0xa) lo += 0x41 - 0x0a;
	SER_PutChar('{');
	SER_PutChar('u');
	SER_PutChar('2');
	SER_PutChar(' ');
	SER_PutChar(hi);
	SER_PutChar(lo);
	SER_PutChar('}');
	
	if (byte >= 0) {
		if (byte == 0x0d) {
			SER_PutChar(byte);
			SER_PutChar(lf());
		}
	}
		
}
#endif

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

#if defined (__GNUC__) && !defined (__clang__)
int _write(int fd, char *pbuffer, int size)
{
	for (int i = 0; i < size; i++)
		__io_putchar(*pbuffer++);
	return size;
}
#endif
#endif
#endif //TEST---semihost..

//int SER_PutChar(int ch)
//{
//	while (usart_flag_get(TEST_UART_UART, USART_TDBE_FLAG) == RESET);
//	usart_data_transmit(TEST_UART_UART, ch);
//	return ch;
//}

//void atcmd_uart_echo_char(char ch)
//{
//}

//void data_mode_uart_echo_char(char ch)
//{
//}

//void u_send_uart2_buf(const uint8_t *src, uint16_t len)
//{
//}
