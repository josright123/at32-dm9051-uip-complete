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

void USART2_IRQHandler(void)
{
	int16_t byte = hal_uart_at_trans_try_read_byte();

	if (byte >= 0)
		u2eth_rx_isr_push_byte((uint8_t)byte);
}

/* (No Used) TEST_UART_UART also as TEST_UART_UART
 * (No Used)
 */
void USART3_IRQHandler(void)
{
	(void)hal_uart_debug_try_read_byte();
}

//int fputc(int c, FILE *f)
//{
//#if UDP_LOG_EN
//	udp_log_putc(c);
//#endif
//	return (SER_PutChar(c));
//}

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

#if 0
	// ------------------------------------------------------------------------------------
	//extern volatile unsigned int gt_u32comRbytes;
	//void _u2eth_rx_pop_u32comBytes_poll(void)
	//{
	////    eth_netif_linkup = (uint8_t)(dm9051_status() ? 1u : 0u);
	//    /* 透傳模式的 idle-guard 收尾：透傳中，UART 靜默達 guard 且緩衝有 pending
	//     * 資料，就把整包標記為就緒。涵蓋兩類「不以 LF 收尾」的情形：
	//     *   (1) bare "+++"（無 CR/LF 的 escape 序列）
	//     *   (2) 透傳 payload 本身不帶 LF 的 raw byte stream
	//     * 之後由主迴圈依內容判斷：is_escape_plus() 命中就走斷線，否則整包透傳送出。
	//     * 只在透傳模式生效，避免 AT command 模式互動輸入被 idle 切成半行指令。 */
	//    if ((atcmd_flag == ATCMD_FLAG_NO_DATA) && gt_u32comRbytes > 0u && _on_trans_out_mode() &&
	//        (atp_mstick() - atcmd_rx_last_tick) >= _ATCMD_ESCAPE_GUARD_MS) {
	////        g_u8RecData[gt_u32comRbytes] = '\0';
	//        atcmd_flag |= _ATCMD_FLAG_TRANS_DATA;
	//    }
	//}
	//void u2eth_rx_pop_u32comBytes_poll(void)
	//{
	////    eth_netif_linkup = (uint8_t)(dm9051_status() ? 1u : 0u);
	//	/* _on_trans_mode() _is_udp_conn_rdy() .NOT _on_trans_out_mode() below: */
	//}
#endif
