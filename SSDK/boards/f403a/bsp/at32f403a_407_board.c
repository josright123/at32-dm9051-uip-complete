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
#include "uipopt.h"
#include "developer_conf.h"
#include "main_control.h"
#include "etherbridge.h"
#include "trans_level.h"
#include "trans_level2.h"
#include "trans_strings.h"

void USART1_IRQHandler(void)
{
	int16_t byte = hal_uart_at_trans_try_read_byte();

	if (byte >= 0)
		u2eth_rx_isr_push_byte((uint8_t)byte);
}

/* (No Used) TEST_UART_UART also as TEST_UART_UART
 * (No Used)
 */
void USART2_IRQHandler(void)
{
	(void)hal_uart_debug_try_read_byte();
}

// ------------------------------------------------------------------------------------
/* support printf function, usemicrolib is unnecessary */
	#if (__ARMCC_VERSION > 6000000)
	  __asm (".global __use_no_semihosting\n\t");
	  void _sys_exit(int x)
	  {
		x = x;
	  }
	  /* __use_no_semihosting was requested, but _ttywrch was */
	  void _ttywrch(int ch)
	  {
		ch = ch;
	  }
	  FILE __stdout; // 只保留這裡
	#else
	 #ifdef __CC_ARM
	  #pragma import(__use_no_semihosting)
	  struct __FILE
	  {
		int handle;
	  };
	  FILE __stdout; // 或只保留這裡
	  void _sys_exit(int x)
	  {
		x = x;
	  }
	  /* __use_no_semihosting was requested, but _ttywrch was */
	  void _ttywrch(int ch)
	  {
		ch = ch;
	  }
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

#if 0

	int fgetc1(void)
	{
		uint8_t data;
		while (usart_flag_get(PINS_UART, USART_RDBF_FLAG) == RESET) //_USART1, or PINS_UART
			;

		data = usart_data_receive(PINS_UART); //_USART1, or PINS_UART
		return (int) data;
	}

	int fget_pin_c2(void)
	{
		uint8_t data;
		while (usart_flag_get(PINS_UART, USART_RDBF_FLAG) == RESET)
			;

		data = usart_data_receive(PINS_UART);
		return (int) data;
	}
#endif
