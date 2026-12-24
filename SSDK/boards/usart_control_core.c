/* usart_control_core.c
 */
#include <stdio.h>
#include <stdarg.h> //#include <stdio.h>
#include <string.h>
#include "clock-arch.h"
#include "developer_conf.h" //NOT need as //"main_control.h"/"developer_conf.h"
#include "atcommand.h"
#include "etherbridge.h"
#include "trans_level.h"
#include "trans_level2.h"
#if UDP_LOG_EN
#include "udp_log.h"
#endif
#include "hal_system.h"

#define U2_RXQ_SIZE 1024
#define U2_RXQ_MASK (U2_RXQ_SIZE - 1u)
#define U2_TCP_SEND_THRESHOLD (RecData_Size - 128u)
#define U2_RXQ_REPORT_INTERVAL_MS 1000u

volatile uint32_t g_u2_rxq_overflow = 0;
volatile uint32_t atcmd_rx_last_tick = 0;
static uint8_t g_u2_rxq_buf[U2_RXQ_SIZE];
static volatile uint16_t g_u2_rxq_head = 0;
static volatile uint16_t g_u2_rxq_tail = 0;

void u2eth_rx_isr_push_byte(uint8_t b)
{
	uint16_t head = g_u2_rxq_head;
	uint16_t next = (uint16_t)((head + 1u) & U2_RXQ_MASK);

	if (next == g_u2_rxq_tail) {
		g_u2_rxq_overflow++;
		return;
	}

	g_u2_rxq_buf[head] = b;
	g_u2_rxq_head = next;
}

static void u2eth_rxq_overflow_report(void)
{
	static uint32_t reported_overflow = 0;
	static uint32_t last_report_tick = 0;
	uint32_t overflow = g_u2_rxq_overflow;
	uint32_t now;

	if (overflow != reported_overflow) {
		now = atp_mstick();
		if ((uint32_t)(now - last_report_tick) >= U2_RXQ_REPORT_INTERVAL_MS) {
			reported_overflow = overflow;
			last_report_tick = now;
			atm_print("u2, g_u2_rxq_overflow %lu\r\n",
				  (unsigned long)overflow);
		}
	}
}

void u2eth_rx_pop_pending(void)
{
	while (g_u2_rxq_tail != g_u2_rxq_head) {
		uint16_t tail = g_u2_rxq_tail;

		if (at_type.role <= ROLE_TCP_SCLIENT && tcp_connected &&
			(atcmd_flag & ATCMD_FLAG_TRANS_DATA))
			break;

		uint8_t b = g_u2_rxq_buf[tail];
		g_u2_rxq_tail = (uint16_t)((tail + 1u) & U2_RXQ_MASK);

		handle_u2eth_usart2_u8(b);
		atcmd_rx_last_tick = atp_mstick();
		if (at_type.role <= ROLE_TCP_SCLIENT && tcp_connected &&
			atcmd_flag == ATCMD_FLAG_NO_DATA && on_trans_mode() &&
			gt_u32comRbytes >= U2_TCP_SEND_THRESHOLD)
			u2eth_comBytes_guard_ms_to_trans();
	}
	
	/* enter with char ending, or enter without char begin(end also)
	 */
	handle_u2eth_usart2_idle();
	u2eth_rxq_overflow_report();
}

//void UART_CMD_Init_Update(uint32_t baud, uint8_t wordlen, uint8_t parity, uint8_t stop)
//{
//	//UART_Configuration(115200, USART_DATA_8BITS, USART_PARITY_NONE, USART_STOP_1_BIT);
//	wordlen = usart_wordlen_conv(wordlen);
//	parity = usart_parity_conv(parity);
//	stop = xxusart_stop_conv(stop);
//	UART_Configuration(baud, wordlen, parity, stop);
//	
////	uart_pins_init(baud, wordlen, parity, stop);
//}

void usart_at_command_trans_update(void)
{
	UART_CMD_Init_Update(at_show.baudrate, at_show.wordlen ,at_show.parity, at_show.stop); /* AT COMD application configured */
	atm_print("\r\n");
	//atm_print("+@ (%s) debug && udp\r\n", parse_usart_name(TEST_UART_UART));
	atm_print("+@ [%s][%s CHANGE to %u %u %u %u]\r\n",
		PROJECT_MCU_NAME, hal_uart_at_trans_get_name(), //as parse_usart_name(PINS_UART),
		at_show.baudrate, at_show.wordlen ,at_show.parity, at_show.stop);
	atm_print("+@ [%s][serial] interfce\r\n", PROJECT_MCU_NAME);
}

/* common subroutines */

void null_printf(const char *format, ...)
{
}

//void atm_tx(char *head)
//{
//	uint16_t i;
//	//(1)
//	for(i=0; i < strlen(head); i++){
//		u_writeuart2(head[i]);	// direction depend on individual application! (only 'u_writeuart1' is trans from ETH to UART.)
//	}
////	//(2)
////	atm_print("%s", head);
////	//(3)
////	atm_print(head);
//}

/* re-add, support!
 */
//void atcmd_print(const char *format, ...)
//{
//	char at_tmpstr[256];
//	va_list args;
//	uint16_t txlen;
//	//uint16_t i;

//	va_start(args, format);
//	txlen = vsnprintf(at_tmpstr, sizeof(at_tmpstr), format, args);
//	va_end(args);

//	if (txlen > sizeof(at_tmpstr) - 1) {
//		txlen = sizeof(at_tmpstr) - 1;
//	}

//	hal_uart_at_trans_write((const uint8_t *)at_tmpstr, txlen);
//	//for(i=0; i<txlen; i++) {
//	//	u_writeuart2(at_tmpstr[i]);	
//	//}
//}

//void atcmd_printf(const char *format, ...)
//{
//	char at_tmpstr[256];
//	va_list args;
//	uint16_t txlen;
//	//uint16_t i;

//	va_start(args, format);
//	txlen = vsnprintf(at_tmpstr, sizeof(at_tmpstr), format, args);
//	va_end(args);

//	if (txlen > sizeof(at_tmpstr) - 1) {
//		txlen = sizeof(at_tmpstr) - 1;
//	}

//	hal_uart_at_trans_write((const uint8_t *)at_tmpstr, txlen);
//	//for(i=0; i<txlen; i++) {
//	//	u_writeuart2(at_tmpstr[i]);	
//	//}
//}
