#include <stdio.h>
#include <stdarg.h> //#include <stdio.h>
#include <string.h>
#include "clock-arch.h"
#include "developer_conf.h"
#include "etherbridge.h"
#include "trans_level.h"
#include "trans_level2.h"

extern volatile uint32_t atcmd_rx_last_tick;

void atcmd_uart_echo_char(char ch); //.device dependent
void data_mode_uart_echo_char(char ch); //.device dependent

void handle_u2eth_usart2_idle(void)
{
	/* 透傳模式的 idle-guard 收尾：透傳中，UART 靜默達 guard 且緩衝有 pending
	 * 資料，就把整包標記為就緒。涵蓋兩類「不以 LF 收尾」的情形：
	 *   (1) bare "+++"（無 CR/LF 的 escape 序列）
	 *   (2) 透傳 payload 本身不帶 LF 的 raw byte stream
	 * 之後由主迴圈依內容判斷：is_escape_plus() 命中就走斷線，否則整包透傳送出。
	 * 只在透傳模式生效，避免 AT command 模式互動輸入被 idle 切成半行指令。 */
	if (atcmd_flag == ATCMD_FLAG_NO_DATA &&
	    gt_u32comRbytes > 0u &&
	    (atp_mstick() - atcmd_rx_last_tick) >= TRANS_ESCAPE_GUARD_MS) {
		if (u2eth_comBytes_guard_ms_to_trans())
			return;

		if (atcmd_flag == ATCMD_FLAG_NO_DATA &&
		    gt_u32comRbytes > 0u &&
		    (atp_mstick() - atcmd_rx_last_tick) >= ATCMD_ESCAPE_GUARD_MS) {
			if ((at_type.role == 3) &&
			    (g_u8RecData[0] == '+' &&
			     g_u8RecData[1] == '+' &&
			     g_u8RecData[2] == '+')) {
				atcmd_resp_cmd("UDP Connection hasn't establish, can't disconnect...");
			} else {
				if (gt_u32comRbytes < (RecData_Size - 2u)) {
					g_u8RecData[gt_u32comRbytes++] = '\r';
					g_u8RecData[gt_u32comRbytes] = '\0';
					atcmd_flag = ATCMD_FLAG_ATCMD_DATA;
					return;
				}
			}
			atcmd_resp_cmd("Drop data...");
			clear_trans_uart_pending();
		}
	}
}

void handle_u2eth_usart2_u8(uint8_t c)
{
	if (on_trans_mode() || is_udp_conn_rdy()) { //=on_trans_out_mode()= on_trans_mode() || is_udp_conn_rdy()
		uart_handle_trans_mode_char(c);
	} else {
		uart_handle_cmd_mode_char(c);
	}
}

uint8_t is_cr(char c) {
	return (c == '\r');
}

char lf(void)
{
	return '\n';
}

uint8_t is_cr_lf(char c) {
	return (c == '\r') || (c == '\n');
//	if ((c == '\r') || (c == '\n')) {
//		return 1;
//	}
//	return 0;
}

void uart_handle_trans_mode_char(uint8_t c)
{
	if (gt_u32comRbytes < (RecData_Size -2u)) {
		g_u8RecData[gt_u32comRbytes++] = c;
		#if DATA_MODE_ECHO_MODE
		data_mode_uart_echo_char(c);
		if (is_cr(c)) {
			g_u8RecData[gt_u32comRbytes++] = lf();
			data_mode_uart_echo_char(lf());
		}
		#endif
	}
}

#define ATCMD_UART_BACKSPACE 0x08u
#define ATCMD_UART_DEL       0x7Fu

static int atcmd_uart_is_erase_char(char ch) {
    unsigned char uch;

    uch = (unsigned char)ch;
    return (uch == ATCMD_UART_BACKSPACE) || (uch == ATCMD_UART_DEL);
}

static uint8_t uart_handle_erase_char(char c) {
	if (atcmd_uart_is_erase_char(c)) {
		if(gt_u32comRbytes > 0u) {
			gt_u32comRbytes--;
			g_u8RecData[gt_u32comRbytes] = '\0';
		}
		atcmd_uart_echo_erase();
		return 1;
	}
	return 0;
}

void uart_handle_cmd_mode_char(uint8_t c)
{
	if (uart_handle_erase_char(c))
		return;
		
	if (gt_u32comRbytes < (RecData_Size -2u)) {
		g_u8RecData[gt_u32comRbytes++] = c;
#if COMMAND_MODE_ECHO_MODE
		atcmd_uart_echo_char(c);
#endif
		if (is_cr_lf(c)) {
			/* AT Command is accepted 
			*/
			g_u8RecData[gt_u32comRbytes] = '\0';
			atcmd_flag = ATCMD_FLAG_ATCMD_DATA;
			return;
		}
	}
}

/* Already 'gt_u32comRbytes' > 0
 */
boolean u2eth_comBytes_guard_ms_to_trans(void)
{
	/* To Trans, tcp_connected || is_udp_conn_establish()
	 */
	if (on_trans_mode()) {
		/* Trans Data is accepted 
		*/
		g_u8RecData[gt_u32comRbytes] = '\0';
		/* MAKE ROUTINE */
			if (gt_u32comRbytes == 3 && g_u8RecData[gt_u32comRbytes-1] == '+' &&
				g_u8RecData[gt_u32comRbytes-2] == '+' &&
				g_u8RecData[gt_u32comRbytes-3] == '+') {
				if ((atp_mstick() - atcmd_rx_last_tick) <= ATCMD_ESCAPE_GUARDv_MS)
					return TRUE;
			}
			if (gt_u32comRbytes == 2 && g_u8RecData[gt_u32comRbytes-1] == '+' &&
				g_u8RecData[gt_u32comRbytes-2] == '+') {
				if ((atp_mstick() - atcmd_rx_last_tick) <= ATCMD_ESCAPE_GUARDv_MS)
					return TRUE;
			}
			if (gt_u32comRbytes == 1 && g_u8RecData[gt_u32comRbytes-1] == '+') {
				if ((atp_mstick() - atcmd_rx_last_tick) <= ATCMD_ESCAPE_GUARDv_MS)
					return TRUE;
			}
			
		/* Trans Data is to be
		*/
		atcmd_flag = ATCMD_FLAG_TRANS_DATA;
		set_every_transfering_data_flags();
		return TRUE;
	}

	/* To Trans, is_udp_conn_rdy()
	 */
	if (is_udp_conn_rdy()) {
		/* Trans Data is to be accepted 
		*/
		g_u8RecData[gt_u32comRbytes] = '\0';
		/* MAKE ROUTINE */
			if (gt_u32comRbytes == 3 && g_u8RecData[gt_u32comRbytes-1] == '+' &&
				g_u8RecData[gt_u32comRbytes-2] == '+' &&
				g_u8RecData[gt_u32comRbytes-3] == '+') {
				if ((atp_mstick() - atcmd_rx_last_tick) <= ATCMD_ESCAPE_GUARDv_MS)
					return TRUE;
			}
			if (gt_u32comRbytes == 2 && g_u8RecData[gt_u32comRbytes-1] == '+' &&
				g_u8RecData[gt_u32comRbytes-2] == '+') {
				if ((atp_mstick() - atcmd_rx_last_tick) <= ATCMD_ESCAPE_GUARDv_MS)
					return TRUE;
			}
			if (gt_u32comRbytes == 1 && g_u8RecData[gt_u32comRbytes-1] == '+') {
				if ((atp_mstick() - atcmd_rx_last_tick) <= ATCMD_ESCAPE_GUARDv_MS)
					return TRUE;
			}
			
		/* Trans Data is to be
		*/
		atcmd_flag = ATCMD_FLAG_TRANS_DATA;
		set_every_transfering_data_flags();
		return TRUE;
	}

	return FALSE;
}
