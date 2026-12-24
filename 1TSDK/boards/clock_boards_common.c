#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include "hal_system.h"
#include "developer_conf.h"
//#include "main_control.h"
#include "etherbridge.h"
#include "trans_level2.h"

//void CLK_Configuration(void)
//{
//	hal_system_clock_config(); //system_clock_config(); //CLK_Configuration_f403a();
//}

//void CLK_Configuration(void)
//{
//	hal_system_clock_config(); //RCC_ClkConfiguration2(); //CLK_Configuration_mh2203(); //CLK_Configuration_HSI_2030();
//}

void CLK_Configuration(void)
{
	hal_system_clock_config();
}

/* (No connect no Effect) TEST_UART_UART also as TEST_UART_UART
 * (No connect no Effect)
 */
//int SER_PutChar(int ch)
//{
//	#if 1
//	hal_uart_debug_write_byte(ch);
//	#endif
//	return ch;
//}

void atcmd_uart_echo_erase(void)
{
#if COMMAND_MODE_ECHO_MODE
	hal_uart_at_trans_write_byte((uint8_t)'\b');
	hal_uart_at_trans_write_byte((uint8_t)' ');
	hal_uart_at_trans_write_byte((uint8_t)'\b');
#endif
}

#if COMMAND_MODE_ECHO_MODE
void atcmd_uart_echo_char(char ch)
{
	hal_uart_at_trans_write_byte((uint8_t)ch);
}
#endif

#if DATA_MODE_ECHO_MODE
void data_mode_uart_echo_char(char ch)
{
	hal_uart_at_trans_write_byte((uint8_t)ch);
}
#endif

void hook_u_writeuart2(uint8_t c)
{
	if (on_udp_print(c))
		return;

	hal_uart_at_trans_write_byte(c);
}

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

//		hal_uart_at_trans_write((const uint8_t *)uartTXstr, txlen);
//		//for(i=0; i<txlen; i++) {
//		//	hook_u_writeuart2(uartTXstr[i]);	
//		//}

//		atcmd_baseline();
//}

void resp_print(const char *format, ...)
{
	//hhal_print(format, ...);=
	char at_tmpstr[256];
	va_list args;
	uint16_t txlen;

	va_start(args, format);
	txlen = vsnprintf(at_tmpstr, sizeof(at_tmpstr), format, args);
	va_end(args);

	if (txlen > sizeof(at_tmpstr) - 1) {
		txlen = sizeof(at_tmpstr) - 1;
	}

//	hhal_board_print((const uint8_t *)at_tmpstr, txlen);
	hook_u_writeuart2('+');
	hal_uart_at_trans_write((const uint8_t *)at_tmpstr, txlen);
	atcmd_baseline();
}
