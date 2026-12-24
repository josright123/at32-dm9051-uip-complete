/*******************************************
* etherbridge.c
*
*******************************************/
#include "stdio.h"
#include "developer_conf.h"
#include "uip_keepalive_uip_close.h"
//#include "mh22xx.h"
typedef uint32_t  u32;
typedef uint16_t u16;
typedef uint8_t  u8;
//#include "mh2203_board.h"
#include "app_call.h"
#include "atcommand.h"
#include "appcommand.h"
#include "etherbridge.h"
#include "uip_keepalive.h"
//#include "uip_ipspp_options.h"
#include "trans_level.h"
#include <string.h>
#include <stdlib.h>
#include "uip_buf_access.h"
#include "hal_system.h"

static void udp_uart_function_layer_show_once(void);
//static 
uint16_t uart_tx_pending_offset = 0;

//int udp_printf_is_reserved_port(uint16_t port)
//{
//    unsigned int i;
//    for (i = 0; i < UDP_PRINTF_RESERVED_PORT_COUNT; i++) {
//        if (udp_printf_reserved_ports[i].port == port) {
//            return 1;
//        }
//    }
//    return 0;
//}

//static uint8_t is_reserved_udp_conn(uint8_t c)
//{
//	return udp_printf_is_reserved_port(HTONS(uip_udp_conns[c].lport)) ? 1u : 0u;
//}

/* [除錯用] Dump 整張 uip_udp_conns[] 表，只要該 slot 有 bind(lport!=0) 就印一行，
 * 不代表本次操作有送資料給它。呼叫端傳入的 head（如 "to send"/"to send2"）只是
 * 標示「這是在哪個時間點 dump 的」的標籤，不是「即將送給這個連線」的意思。
 *
 * 因此表裡常會看到跟本次 role 無關的 slot，例如 DNS resolver 用過的那條
 * (ripaddr=DNS server, rport=53)：DNS 查完後該 slot 不會釋放，之後每次
 * dump 都會被列出，但實際上早已沒有任何流量會再送去那裡。真正這次送出資料
 * 的目標，是下方走 uip_udp_conn（單數，本 role 綁定的那條）的 uip_send()，
 * 與這裡列出哪些 slot 完全無關。 */
/* count_udp_peer_conn(): 只數「屬於本次 at_type.u_lport、非 reserved、且已
 * 綁定對端 (rport!=0)」的 UDP 連線，也就是真正的透傳 peer。wildcard listener
 * (rport==0) 不算——因為 UDP_KEEP_LISTENER 開啟時，+++ 只刪 peer、保留
 * listener，此時用本函式才能正確判斷「是否還有對端連著」，不會被留存的
 * listener 誤導成「還有連線」。
 *
 * 必須用 lport 限定在「這個 u_lport」：uip_udp_conns[] 是全域共用表，DNS
 * resolver（resolv.c）、DHCP client（dhcpc.c）等其他子系統用完的 conn 也會
 * 留在表裡（lport!=0 且 rport!=0，且不吃 udp_printf 的 reserved port 排除）。
 * 若不比對 lport，board 只要曾經做過一次 DNS 查詢或 DHCP，+++ 就會被這條
 * 無關的殘留 slot 永久卡住，判斷成「還有連線」而回不到 AT command mode。
 * 現由 udp_bridge_poll_pending_tx()、bridge_tx_chunk_to_peers()、UDP TX
 * 無 peer 防呆三處共用同一套規則，避免各自維護一份而分岔。 */
//static uint8_t count_udp_peer_conn(void)
//{
//	uint8_t c, n = 0;
//	for (c = 0; c < UIP_UDP_CONNS; c++) {
//		if (is_reserved_udp_conn(c))
//			continue;
//		if (HTONS(uip_udp_conns[c].lport) != at_type.u_lport)
//			continue;
//		if ((uip_udp_conns[c].lport != 0) && (uip_udp_conns[c].rport != 0))
//			n++;
//	}
//	return n;
//}

/* Get sect_len (named total, in fact the one pcs of a 'trans_len')
 * current: gt_u32comRbytes ;current and keep
 * generate: sect_count (total)
 * case 1: == gt_u32comRbytes
 * case 2: == 0xFFFFu
 * case 3: == at_type.trans_len
 * case 4: == tailer
 */
static uint16_t trans_uart_pending_total(void)
{
	uint16_t total = (gt_u32comRbytes > 0xFFFFu) ? 0xFFFFu : (uint16_t)gt_u32comRbytes;

	if ((at_type.trans_len != 0u) && (total >= at_type.trans_len)) {
		total = at_type.trans_len;
	}		
	
	/* same as above */
	//if (total > TransData_Size)
	//	total = TransData_Size; //chunk_len is to one pcs length to send, do to adjusted and mdofied
	
	//while 'total' is 'Trans_len', total is the last one pcs length to send
	if (total > (gt_u32comRbytes - uart_tx_pending_offset))
		total = gt_u32comRbytes - uart_tx_pending_offset;

	return total;
}

/* Get chunk_len in the sect_count (in a 'trans_len')
 * uart_tx_pending_offset; start as 0
 * chunk_len is 'sect_len' - uart_tx_pending_offset, which
 * is remain_size during transfering a 'sect_len'
 */
//static uint16_t trans_uart_pending_chunk_len(void)
//{
//	uint16_t total = trans_uart_pending_total();

//	if (uart_tx_pending_offset >= total)
//		return 0u;

//	total = (uint16_t)(total - uart_tx_pending_offset);
//	if (total > TransData_Size)
//		total = TransData_Size;
//	return total;
//}

/* 只計「屬於 bridge 透傳埠且已 ESTABLISHED」的 TCP 連線數。
 * 用於 UART->TCP 送出後的清除判斷，避免把 yes web(80)/ no ~debug(~5100/~5001/~5002)
 * 或yes殘留(TIME_WAIT 等) 連線一併算入，導致計數永遠對不上而無法清除。
 */
static uint8_t count_tcp_uart_tx_conn(void)
{
	uint8_t c, n = 0;
	for(c = 0; c < UIP_CONNS; c++){
		if (tcp_bridge_conn_match(&uip_conns[c]))
			n++;
	}
	return n;
}

#if 0
/* So I lose my tcp_arp_need(), To be checked!
 */

//static 
void tcp_uart_function_layer_send(struct bridge_conn_state *ka)
{
	uint8_t disconnect = 0;
	if (g_u8RecData[0] == '+') {
		disconnect = recv_cmd_auto_disconnect(ROLE_UDP_SCLIENT);
	}

	#if 1
	//[manual tcp_arp_need()]
	if (tcp_arp_need()) {
		if (arp_need_limit()) {
			#if HAPPEN_DEBUG
			/* Debug: What first send got "No route, not send" ?
			 */
			atm_print("HAPPEN_DEBUG code lines. (only sometimes happen!)\r\n");
			sprintf(at_tmpstr, "route now, ARP send"); //"drop, No send"
			atcmd_resp_cmd(at_tmpstr);
			#endif
			uip_arp_out();
			tapdev_send(); //check as "ethernetif_output()"
		} else {
			#if HAPPEN_DEBUG
			/* Debug: What first send got "No route, not send" ?
			 */
			atm_print("HAPPEN_DEBUG code lines. (only sometimes happen!)\r\n");
			sprintf(at_tmpstr, "No route, not send"); //"drop, No send"
			atcmd_resp_cmd(at_tmpstr);
			#endif

			arp_need_new(); //give up
			/* No route, we give up this UART2 incoming dada. */
			/* as if(at_type.trans_len == 0) below, near below: */
			clear_trans_uart_pending();
		}
		return;
	}
	#endif

	if (!disconnect) {
		uip_send(g_u8RecData, gt_u32comRbytes);
	}
	set_conn_private_flag(ka, 0);
	if (is_tcp_trans_all_clear()) {
		clear_trans_uart_pending();
	}
}
#endif

#if 1
/*
 * bridge_tx_chunk_to_peers(): 從 g_u8RecData 的 pending 資料切一個 chunk，
 * 廣播給本埠「每一條」已連線的 bridge peer（TCP 對每個 uip_conn appcall 各送
 * 一次、UDP 對 uip_udp_conn 這條各送一次）。offset 只在本輪所有連線都送過
 * 這個 chunk（gt_comeDataUsart2 達到連線數）後才前進，否則後面的連線會因
 * offset 已被前一條推進而算出 chunk_len=0，永遠收不到資料。
 *
 * 供 tcp_bridge_appcall() 與 udp_bridge_appcall() 共用：兩邊原本各自抄了一份
 * 「trans_len 已達門檻」與「trans_len 未達門檻」兩支幾乎逐字相同的實作（共
 * 四份），改一次連線廣播的細節要記得改四處。trans_len 是否達門檻其實不影響
 * 這裡的送出邏輯（trans_uart_pending_total() 內部已經處理了 trans_len 的
 * 截斷），故呼叫端不再需要分兩支各自呼叫本函式。
 *
 * 回傳 1 表示本輪確實呼叫了 uip_send()；回傳 0 表示 pending 已空、什麼都沒送
 * （並已呼叫 clear_trans_uart_pending()）。udp_bridge_appcall() 用回傳值判斷
 * 本次 appcall 是否已用掉 uip_send() 的名額，讓 ROLE 5 connect-notify 讓路，
 * 避免同一次 appcall 兩次 uip_send() 互相覆蓋（見該呼叫點註解）。
 */
static uint8_t bridge_tx_chunk_to_peers(uint8_t is_tcp, struct bridge_conn_state *ka)
{
#define DBG_CHUNK 0 //1
#if DBG_CHUNK
	static int gt_comeDataUsart2 = 0;
	//I have my _get_udp_peers_conn()
	//count_udp_peer_conn(); v.s. get_udp_peers_conn();
#endif
	uint8_t conn_count = is_tcp ? count_tcp_uart_tx_conn() : get_udp_peers_conn();

	/* 
	 * This 'pd_chunk_total= pending_chunk_total' is just the 'Trans_len',
	 * If it is NOT the MAX USART enter-limitation, 
	 * We would work to multi-'Trans_len' to exhaust all 'gt_u32comRbytes'
	 */
	uint16_t pd_chunk_total = trans_uart_pending_total();
	//.uint16_t chunk_len = trans_uart_pending_chunk_len();
	//.= ...
	/* 'chunk_len' is to one pcs length to send
	 */
	
//if (pd_chunk_total == 0u) {
//	atm_print("NO-WAY: %s send %u/%u chunk=%u offset=%u/%u\r\n",
//		is_tcp ? "tcp" : "udp",
//		gt_comeDataUsart2, conn_count,
//		pd_chunk_total, uart_tx_pending_offset, gt_u32comRbytes);
//}
//else
	uip_send(g_u8RecData + uart_tx_pending_offset, pd_chunk_total);

	if (is_tcp) {
		/* tcp */
		set_conn_private_flag(ka, 0);

		do {
#if DBG_CHUNK
			gt_comeDataUsart2++;
			atm_print("%s send.chunk %u/%u chunk=%u offset=%u/%u\r\n",
				is_tcp ? "tcp" : "udp",
				gt_comeDataUsart2, conn_count,
				pd_chunk_total, uart_tx_pending_offset, gt_u32comRbytes);
#endif
			
			if (is_tcp_trans_all_clear()) {
				
				uart_tx_pending_offset = (uint16_t)(uart_tx_pending_offset + pd_chunk_total);
#if DBG_CHUNK
				atm_print("%s send.all.done %u/%u chunk=%u offset=%u/%u\r\n",
					is_tcp ? "tcp" : "udp",
					gt_comeDataUsart2, conn_count,
					pd_chunk_total, uart_tx_pending_offset, gt_u32comRbytes);
#endif

				if (uart_tx_pending_offset >= gt_u32comRbytes) {
					clear_trans_uart_pending();
				} else {
					/* Trans Data is to be continue
					*/
					set_every_transfering_data_flags();
				}
#if DBG_CHUNK
				//and temp
				gt_comeDataUsart2 = 0; //temp
#endif
				//.clear_trans_uart_pending();
			}
		} while(0);
	} else {
		/* udp */
		set_udp_conn_private_flag(ka, 0);

		do {
#if DBG_CHUNK
			gt_comeDataUsart2++;
#endif
			
			if (is_udp_trans_all_clear()) {
				
				uart_tx_pending_offset = (uint16_t)(uart_tx_pending_offset + pd_chunk_total);
#if DBG_CHUNK
				atm_print("%s send.all.done %u/%u chunk=%u offset=%u/%u\r\n",
					is_tcp ? "tcp" : "udp",
					gt_comeDataUsart2, conn_count,
					pd_chunk_total, uart_tx_pending_offset, gt_u32comRbytes);
#endif
					
				if (uart_tx_pending_offset >= gt_u32comRbytes) {
					clear_trans_uart_pending();
				} else {
					/* Trans Data is to be continue
					*/
					set_every_transfering_data_flags(); //...
				}
#if DBG_CHUNK
				//and temp
				gt_comeDataUsart2 = 0; //temp
#endif
				//.clear_trans_uart_pending();
			}
		} while(0);
	}
	return 1u;
}
#endif

//static uint8_t bridge_tx_chunk_to_peers_udp(uint8_t is_tcp, struct bridge_conn_state *udp_priv)
//{
//	if ((at_type.trans_len != 0) && gt_u32comRbytes >= at_type.trans_len) {
//		uip_send(g_u8RecData, at_type.trans_len);
//		atcmd_flag = ATCMD_FLAG_NO_DATA; //for udp on trans
//		gt_u32comRbytes = 0;

//	} else if (at_type.trans_len == 0) {
//		/* want to send to every udp connection */
//		uip_send(g_u8RecData, gt_u32comRbytes);
//		set_udp_conn_private_flag(udp_priv, 0); //set_conn_private_flag(udp_priv, 0); //xxx
//		if (is_udp_trans_all_clear()) { //udp_priv
//			clear_trans_uart_pending();
//		}
//	};
//	return 1u;
//}

/* Function description: tcp_bridge_handle_uart_send
 */
//static 
void tcp_uart_function_layer(void) //(struct bridge_conn_state *ka)
{
	//struct bridge_conn_state *ka = ;
	struct bridge_conn_state *ka = (struct bridge_conn_state *)&(uip_conn->appstate.bridge);
//	if (dscnnt_start && atcmd_flag & _ATCMD_FLAG_TRANS_DATA) {
//		uip_send(g_u8RecData, gt_u32comRbytes);
//		set_conn_private_flag(ka, 0);
//		if (is_tcp_trans_all_clear()) {
//			dscnnt_start = FALSE;
//			clear_trans_uart_pending();
//			atm_print("clear dscnnt_start flags!!\r\n");
//		}
//	} else 
	if((atcmd_flag & (ATCMD_FLAG_ATCMD_DATA | ATCMD_FLAG_TRANS_DATA)) && tcp_connected) {
		if (g_u8RecData[0] == '+') {
			if (recv_cmd_auto_disconnect(ROLE_UDP_SCLIENT)) {
				return;
			}
//			uint8_t disconnect = 0;
//			disconnect = recv_cmd_auto_disconnect(ROLE_UDP_SCLIENT);
//			if (disconnect)
//				return;
		}
	#if 1
		bridge_tx_chunk_to_peers(1, ka);
	#endif
//		#if 1
//		if((at_type.trans_len != 0) && gt_u32comRbytes >= at_type.trans_len){
//			uip_send(g_u8RecData, at_type.trans_len);
//			atcmd_flag = ATCMD_FLAG_NO_DATA;
//			gt_u32comRbytes = 0;
//		} else 
//		#endif	
//		if(at_type.trans_len == 0){
//			if (util_start || keyin_mode) {
//				tcp_uart_function_layer_send(ka);
//			}
//		}
	}
}

//static 
void udp_uart_function_layer_send(struct bridge_conn_state *udp_priv)
{
	if (recv_cmd_auto_disconnect(ROLE_UDP_SCLIENT)) {
		return;
	}

	if (!is_udp_conn_establish()) {
		atcmd_role_status_and_conn_count("x", UDP_ENGINEER_LOG | ROLE3_UDP_LOG | ROLE4_UDP_LOG | ROLE5_UDP_LOG); //send by USART
		atm_print("[NOT-CNNT] send %u localport %u ..\r\n", HTONS(uip_udp_conn->rport), HTONS(uip_udp_conn->lport));
		//.atm_print("[NOT-CNNT.ans] send %u localport %u ..\r\n", at_type.udp_rport, at_type.udp_rport);
	}

	if (!(udp_connected & UPDATE_UDP_SEND))
		return;

	if (udp_arp_need()) {
		if (arp_need_limit()) {
			#if HAPPEN_DEBUG
			/* Debug: What first send got "No route, not send" ?
			 */
			atm_print("HAPPEN_DEBUG code lines. (only sometimes happen!)\r\n");
			sprintf(at_tmpstr, "route now, ARP send"); //"drop, No send"
			atcmd_resp_cmd(at_tmpstr);
			#endif
			uip_arp_out();
			tapdev_send(); //check as "ethernetif_output()"
		} else {
			#if HAPPEN_DEBUG
			/* Debug: What first send got "No route, not send" ?
			 */
			atm_print("HAPPEN_DEBUG code lines. (only sometimes happen!)\r\n");
			sprintf(at_tmpstr, "No route, not send"); //"drop, No send"
			atcmd_resp_cmd(at_tmpstr);
			#endif

			arp_need_new(); //give up
			/* No route, we give up this UART2 incoming dada. */
			/* as if(at_type.trans_len == 0) below, near below: */
			clear_trans_uart_pending();
		}
		return;
	}
	
	if (atcmd_flag & (ATCMD_FLAG_ATCMD_DATA | ATCMD_FLAG_TRANS_DATA)) {
	#if 1
		bridge_tx_chunk_to_peers(0, udp_priv); //bridge_tx_chunk_to_peers_udp(0, udp_priv);
	#endif
	}
}

/* called directly from app_call.c
 */
void udp_uart_function_layer(void)
{
	struct bridge_conn_state *udp_priv = (struct bridge_conn_state *)&(uip_udp_conn->appstate.udpapp.bridge);

	//--- PINS_UART, New Layer ---
	if (atcmd_flag && 
		(((at_type.role != ROLE_UDP_SERVER) && (uip_udp_conn->rport == HTONS(at_type.udp_rport))) || /* UDP Role(5), org: HTONS(2000) */
		((at_type.role == ROLE_UDP_SERVER) && (uip_udp_conn->lport == HTONS(at_type.u_lport))))) /* UDP Role(3), org: HTONS(52000) */
	{
		udp_uart_function_layer_show_once();

		//atm_print("uip_send(g_u8RecData, gt_u32comRbytes= %u)\r\n", gt_u32comRbytes);
		//dump_data1((uint8_t *)g_u8RecData, gt_u32comRbytes);
		//dump_data2((uint8_t *)g_u8RecData, gt_u32comRbytes);
	}

	//--- UART2 income data ---
	if(atcmd_flag && (udp_connected & UPDATE_UDP_SEND)) { //UDP
		//udp_print(UDP_HEAD "_appcall [  at_type.trans_len %u (check-)]\r\n", at_type.trans_len);
		udp_uart_function_layer_send(udp_priv);
	}
	#if APPSTATE_LOG
	peek_udp_every_transfering_data_flags("B");
	#endif
}

static void udp_uart_function_layer_show_once(void)
{
	static uint8_t show_once = 1;

	if (!show_once)
		return;

	show_once = 0;

	#if ROLE5_UDP_LOG
	if (!is_udp_conn_establish())
		atm_print("role %u, warn still NOT udp_conn_established!\r\n", at_type.role);
	#endif
	#if ROLE3_UDP_LOG
	if (at_type.role == ROLE_UDP_SERVER)
		atm_print("role 3, Could trans uart to if multi-eth-peers\r\n");
	#endif
	#if ROLE4_UDP_LOG
	if (at_type.role == ROLE_UDP_DCLIENT)
		atm_print("role %u, Could send to only 1 peer\r\n", at_type.role);
	#endif
	#if ROLE5_UDP_LOG
	if (at_type.role == ROLE_UDP_SCLIENT)
		atm_print("role %u, Could send to only 1 peer\r\n", at_type.role);
	#endif
	#if ROLE5_UDP_LOG
	check_udp_conn("(showOnce.comBytes)");
	#endif
	#if ROLE5_UDP_LOG
	prompt_info_uart_to_udp_conn();
	#endif
}
