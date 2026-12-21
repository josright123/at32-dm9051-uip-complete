#include <stdio.h>
#include <stdint.h>

#include "sdk_build_config.h"
//#include "developer_common_local.h" // To do split
#include "hal_system.h"
int SER_PutChar(int ch);

#ifndef UART_PUTCHAR_UDP_LOG_EN
#define UART_PUTCHAR_UDP_LOG_EN UDP_LOG_EN
#endif

#if UART_PUTCHAR_UDP_LOG_EN
#include "main_control.h" //..............mnknkn..............
#include "udp_log.h"
#endif

#if ACTIVE_MCU == MCU_MH2203
uint16_t usart_wordlen_conv(uint8_t wordlen);
uint16_t usart_parity_conv(uint8_t parity);
uint16_t xxusart_stop_conv(uint8_t stop);

uint16_t usart_wordlen_conv(uint8_t wordlen)
{
	//"Current  wordlen %u: must be 8\r\n".
	return (wordlen == 9) ? USART_WordLength_9b : USART_WordLength_8b;
}

uint16_t usart_parity_conv(uint8_t parity)
{
	//atm_print("Current  parity %u: must be 0, 1 or 2\r\n".
	if (parity == 1)
		return USART_Parity_Odd;
	if (parity == 2)
		return USART_Parity_Even;
	return USART_Parity_No;
}

uint16_t xxusart_stop_conv(uint8_t stop)
{
	//atm_print("Current  stop %u: must be 1 or 2\r\n".
	return (stop == 2) ? USART_StopBits_2 : USART_StopBits_1;
}
#else
uint8_t usart_wordlen_conv(uint8_t wordlen);
uint8_t usart_parity_conv(uint8_t parity);
uint8_t xxusart_stop_conv(uint8_t stop);

/* wordlen: 8 -> USART_DATA_8BITS(0x00), 9 -> USART_DATA_9BITS(0x01) */
uint8_t usart_wordlen_conv(uint8_t wordlen)
{
	//"Current  wordlen %u: must be 8\r\n".
	return (wordlen == 9) ? 0x01 : 0x00;
}

/* parity: 0 -> USART_PARITY_NONE(0x00), 1 -> USART_PARITY_ODD(0x02), 2 -> USART_PARITY_EVEN(0x01) */
uint8_t usart_parity_conv(uint8_t parity)
{
	//atm_print("Current  parity %u: must be 0, 1 or 2\r\n".
	if (parity == 1)
		return 0x02;
	if (parity == 2)
		return 0x01;
	return 0x00;
}

/* stop: 1 -> USART_STOP_1_BIT(0x00), 2 -> USART_STOP_2_BIT(0x02) */
uint8_t xxusart_stop_conv(uint8_t stop)
{
	//atm_print("Current  stop %u: must be 1 or 2\r\n".
	return (stop == 2) ? 0x02 : 0x00;
}
#endif

void uart_print_init(uint32_t baudrate, uint16_t wordlen, uint16_t parity, uint16_t stop)
{
//	//UART_Configuration(115200, USART_DATA_8BITS, USART_PARITY_NONE, USART_STOP_1_BIT);
//	UART_Configuration(baudrate, wordlen, parity, stop);
	
	wordlen = usart_wordlen_conv(wordlen);
	parity = usart_parity_conv(parity);
	stop = xxusart_stop_conv(stop);
	hal_uart_debug_init(baudrate, wordlen, parity, stop);

	//uart_pins_init(baudrate, wordlen, parity, stop);
}

void UART_CMD_Init_Update(uint32_t baud, uint16_t wordlen, uint16_t parity, uint16_t stop)
{
	wordlen = usart_wordlen_conv(wordlen);
	parity = usart_parity_conv(parity);
	stop = xxusart_stop_conv(stop);
	hal_uart_at_trans_init(baud, wordlen, parity, stop);
	
	//uart_cmd_init(baud, wordlen, parity, stop);
}

void usart_debug_udp_print_setup(void)
{
	uart_print_init(115200, 8 , 0, 1); //project_board_init(115200, 8 , 0, 1);
}

void usart_at_command_trans_setup(void)
{
	UART_CMD_Init_Update(115200, 8 , 0, 1); /* AT COMD temp configured */
}

/* common subroutines */

#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)

PUTCHAR_PROTOTYPE
{
#if UART_PUTCHAR_UDP_LOG_EN && UDP_LOG_EN
  udp_log_putc(ch);
#endif

  return SER_PutChar(ch);
}

#if defined(__CC_ARM)
/* No-semihosting retarget (ARMCC 5 / Keil MDK).
 * Without this, the full C library runs _initio() before main(), which
 * calls _sys_open() to open the semihosting console ":tt" and stops at
 * BKPT 0xAB when no semihosting host handles it, so main() never runs.
 * Providing __stdout/__stdin/__stderr plus fputc (above) keeps printf()
 * on the board UART and keeps _initio/_sys_open out of the image. */
#pragma import(__use_no_semihosting_swi)

struct __FILE { int handle; };
FILE __stdout;
FILE __stdin;
FILE __stderr;

int ferror(FILE *f)
{
  (void)f;
  return EOF;
}

void _ttywrch(int ch)
{
  SER_PutChar(ch);
}

void _sys_exit(int return_code)
{
  (void)return_code;
  while (1) {
  }
}
#endif /* defined(__CC_ARM) */
