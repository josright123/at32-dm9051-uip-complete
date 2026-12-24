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

extern int strcasecmp(const char *s1, const char *s2);
	
/*** AT command *****************/
uint16_t u_txlen = 0;
uint8_t uartTXbuf1[TransData_Size]; // 1 length byte + 1 ID byte + 128 bytes payload

BUF_NO Free_Buf_Now;
BUF_NO Full_Buf_Now;
boolean Buf_Ok; 

char reconn_addr[64] = { 0 }; //char reconn_addr[64]; //remote connect address
char reconn_msg_tmp[] = {"Config Mode~~~!!!"};

/*
 * uart_tx(): Move ethernet data to UART1 buffer
 */
void uart_tx(uint8_t flag) 
{	
	uint16_t i;
		
	if(flag == UIP_PROTO_TCP){
		memcpy(uartTXbuf1, BUFD, u_txlen);		// move ethernet rx data from uip_buf to vartxBuffer.
	}else if(flag == UIP_PROTO_UDP) {
		memcpy(uartTXbuf1, UDPBUFD, u_txlen);
	}
	
	for(i=0; i < u_txlen; i++){
		hook_u_writeuart2(uartTXbuf1[i]);	// direction depend on individual application! (only 'u_writeuart1' is trans from ETH to UART.)
	}
}

/* 取得目前 uip_buf 內 TCP 封包的 remote port（來源 port） */
uint16_t get_input_buf_tcp_rport(void)
{
	/* BUF->srcport 已是 network order，轉回 host order */
	//return HTONS(BUF->srcport);
	return BUF->srcport;
}

void u2eth_tcp_set_close_pending(uint8_t state)
{
	uint8_t c;
	#if UIP_CLOSE_DEBUG
	check_tcp_conn("[tcp.still]");
	#endif
	//effect as: disconnect all, when tcp-server
	//
	// To enum every UIP_CONNS, because 
	//  tcp server role 0, may multi [PC1 client connected][PC2 client connected]
	//  tcp client role 1/2, only connect to [PC1 server]
	//
	if (at_type.role == ROLE_TCP_SERVER) {
		if(state == UIP_PROTO_TCP) {
			/* from ETH */
			/* Only currect uip_conn is to close */
			uint16_t hton_tcp_rport = get_input_buf_tcp_rport();
			for(c = 0; c < UIP_CONNS; c++){ // clear tcp connect table
				if(uip_conns[c].rport == hton_tcp_rport && uip_conns[c].lport == HTONS(at_type.t_lport)) {
					if(uip_conns[c].tcpstateflags == UIP_ESTABLISHED) {
						atm_print("[DISC] req close tcp_conn[%u] rport %u\r\n",
								c, HTONS(uip_conns[c].rport));
						request_bridge_fin_ack(c);
						break; //only one can be
					}
				}
			}
		} else if(state == ROLE_UDP_SCLIENT){
			/* from USART */
			for(c = 0; c < UIP_CONNS; c++){ // clear tcp connect table
				if(uip_conns[c].lport == HTONS(at_type.t_lport)) {
					if(uip_conns[c].tcpstateflags == UIP_ESTABLISHED) {
						#if UIP_CLOSE_DEBUG || 0
						atm_print("[DISC] req close tcp_conn[%u] rport %u\r\n",
								c, HTONS(uip_conns[c].rport));
						#endif
						request_bridge_fin_ack(c);
					}
				}
			}
		}
	}
	if (at_type.role == ROLE_TCP_DCLIENT || at_type.role == ROLE_TCP_SCLIENT) {
		for(c = 0; c < UIP_CONNS; c++){ // clear tcp connect table
			if(uip_conns[c].rport == HTONS(at_type.tcp_rport)) {
				if(uip_conns[c].tcpstateflags == UIP_ESTABLISHED) {
	//				uip_conns[c].tcpstateflags = UIP_CLOSED;
					udp_print("client To appcall to uip_close, tcp_conn[%u] %d:%d:%d:%d rport %u lport %u\r\n", c,
							uip_ipaddr1(uip_conns[c].ripaddr), uip_ipaddr2(uip_conns[c].ripaddr),
							uip_ipaddr3(uip_conns[c].ripaddr), uip_ipaddr4(uip_conns[c].ripaddr), 
							HTONS(uip_conns[c].rport), HTONS(uip_conns[c].lport));
					request_bridge_fin_ack(c);
				}
			}
		}
	}

	/* Only after the close cycle is done should we return to AT mode once
	 * the final TCP bridge channel has been removed. */
	if (get_tcp_conn() == 0) {
		tcp_connected = FALSE;
		atm_print("[AFTER-APP-CALL] [be] 0 tcp conn / NO-WAY \n");
	} else
		null_print("[AFTER-APP-CALL] [will to close] %u tcp conn\n", get_tcp_conn());

}

uint8_t u2eth_udp_connect_clean_task(void)
{
	if (get_udp_conn() == 0)
	//if (_check_udp_conn("the+++") == 0)
	{
		udp_connected = UPDATE_UDP_NULL; //NOT NO-WAY //.atm_print("[NO-WAY] 0 udp conn\n");
		return 1;
	}
	return 0;
}

uint8_t u2eth_udp_delete_conn(uint8_t state)
{
	/* only 0 udp connection, to at-cmd mode */
	if (at_type.role == ROLE_UDP_SERVER) { //disconnect all, when udp-server
		if (state == ROLE_UDP_SCLIENT) {
			delete_udp_conn(0, 0); //disconnect all, when udp-server
			
			{
				uint8_t c, n = 0;
				for(c = 0; c < UIP_UDP_CONNS; c++) {
					 //if (uip_udp_conns[c].lport && 
					 // (uip_udp_conns[c].lport != HTONS(51000) && uip_udp_conns[c].lport != HTONS(7))) 
					 if (is_udp_count_trans_conn(&uip_udp_conns[c])) {
						n++;
						atm_print(" %u", n);
					 }
				}
				atm_print(" {is_udp_count_trans_conn}\r\n");
				//return n;
			}
			{
				uint8_t c, n = 0;
				for(c = 0; c < UIP_UDP_CONNS; c++) {
					 //if (uip_udp_conns[c].lport && 
					 // (uip_udp_conns[c].lport != HTONS(51000) && uip_udp_conns[c].lport != HTONS(7))) 
					 if (is_udp_trans_conn(&uip_udp_conns[c])) {
						n++;
						atm_print(" %u", n);
					 }
				}
				atm_print(" (is_udp_trans_conn)\r\n");
				//return n;
			}
			atm_print("[NOTE] delete_udp_conn(0, 0) get_udp_conn() %u\r\n",
				get_udp_conn());
			return 1;
		} else {
			//.check_udp_conn("s0");
			delete_udp_conn(HTONS(UDPBUF->destport), HTONS(UDPBUF->srcport)); //only the current packet's udp conn
			//.check_udp_conn("e0");
			return 0; // todo or return 1
		}
	}
	else {
		/* old
		 */
		//delete_udp_conn(at_type.u_lport, at_type.udp_rport);
		/* new
		 */
		delete_udp_conn(udp_bind_local_port(), at_type.udp_rport);

		if (u2eth_udp_connect_clean_task()) {
			/* listener 已經註冊上面的全域關閉（見上方 if 前的說明），提醒使用者
			 * 重送時要重下 UDPLPORT，否則只會看到 uip 的 no-matching 封包。 */
			if (at_type.role == ROLE_UDP_SERVER)
				atm_print("[NOTE] udp listener on port %u released; re-issue 'UDPLPORT %u' to listen again\r\n",
					at_type.u_lport, at_type.u_lport);
			return 1;
		}
		
		
		udp_print("still %u udp conn\n", get_udp_conn());
		return 0;
			
	//	if (get_udp_conn() == 0)
	//	//if (_check_udp_conn("the+++") == 0)
	//	{
	//		udp_connected = UPDATE_UDP_NULL; //NOT NO-WAY //.atm_print("[NO-WAY] 0 udp conn\n");
	//		/* listener 已經註冊上面的全域關閉（見上方 if 前的說明），提醒使用者
	//		 * 重送時要重下 UDPLPORT，否則只會看到 uip 的 no-matching 封包。 */
	//		if (at_type.role == ROLE_UDP_SERVER)
	//			atm_print("[NOTE] udp listener on port %u released; re-issue 'UDPLPORT %u' to listen again\r\n",
	//				at_type.u_lport, at_type.u_lport);
	////			atm_print("[NOTE] udp listener on port %u released; re-issue 'UDPLPORT %u' to listen again\r\n",
	////				at_type.u_lport, at_type.u_lport);
	//	} else {
	//		udp_print("still %u udp conn\n", get_udp_conn());
	//		//return; //goto..escap...
	//	}
	////	list_all_peers("the+++");
	}
}

/**
 * recv_cmd_auto_disconnect() : TCP/UDP receive +++ clear connection table.
 */
uint8_t recv_cmd_auto_disconnect(uint8_t state)
{
	void *tmp_buf;

	if(state == UIP_PROTO_TCP){
		tmp_buf = uip_appdata;
	}else if(state == ROLE_UDP_SCLIENT){
#ifdef ATCMD_UART_RX_DOUB_BUF
		if(Free_Buf_Now == BUF_NO0){
			tmp_buf = g_u8RecData1;
		}else if(Free_Buf_Now == BUF_NO1){
			tmp_buf = g_u8RecData;
		}
#else
		tmp_buf = g_u8RecData;
#endif //ATCMD_UART_RX_DOUB_BUF
	}
	
	//receive +++ clear tcp connection table
	if((!strcasecmp(tmp_buf, "+++")) || (!strcasecmp(tmp_buf, "+++\r\n"))/* || (!strcasecmp(tmp_buf, "disconn"))*/)
	{
		if (tcp_connected == TRUE) { //current tcp connection
			u2eth_tcp_set_close_pending(state);
			close_trans_quick_ok();
			if (at_type.role == ROLE_TCP_DCLIENT || at_type.role == ROLE_TCP_SCLIENT) {
				if (state == ROLE_UDP_SCLIENT) {
					//clear_trans_uart_pending(); can CLEAN later!
					clear_trans_uart_pending();
					//atm_print("role %u, usart g_u8RecData[] data clean 0.s\r\n", at_type.role);
				} else {
					atm_print("role %u, usart g_u8RecData[] CHECK clean condition\r\n", at_type.role);
				}
			} else if (at_type.role == ROLE_TCP_SERVER) {
				if (state == ROLE_UDP_SCLIENT) {
					//clear_trans_uart_pending(); MAY CLEAN later!
				} else {
					atm_print("role %u, usart g_u8RecData[] CHECK clean condition\r\n", at_type.role);
				}
			}
		} else if (udp_connected & UPDATE_UDP_SEND) { //current udp can send
			if (is_udp_conn_establish()) {
				u2eth_udp_delete_conn(state);
				close_trans_quick_ok();
				//check_udp_conn("Quit OK_udp");
				//if (get_udp_conn() == 0)
				if (check_udp_conn("+Quit OK") == 0)
				{
					if (at_type.role == ROLE_UDP_SERVER)
						welcome_page();
					else { //if (at_type.role == ROLE_UDP_DCLIENT || at_type.role == ROLE_UDP_SCLIENT)
						//#if 0
						//atcmd_tcpip_udpconn(at_type.role);
						//#else
						atcmd_resp_role_stop(at_type.role); //atcmd_resp_role_mode_close(at_type.role);
						atcmd_resp_cmd("Only AT-CMD ready"); //atcmd_resp_atcmd_ready();
						//#endif
					}
				}
			}
			else {
				//atm_print("[NOT-CNNT]\r\n");
				//if (u2eth_udp_connect_clean_task()) 
				if (u2eth_udp_delete_conn(state)) {
					non_trans_ok();
					if (at_type.role == ROLE_UDP_SERVER)
						welcome_page();
					else { //if (at_type.role == ROLE_UDP_DCLIENT || at_type.role == ROLE_UDP_SCLIENT)
						//atcmd_resp_role_stop(at_type.role); //atcmd_resp_role_mode_close(at_type.role);
						atcmd_resp_cmd("Only AT-CMD ready"); //atcmd_resp_atcmd_ready();
					}
				}
			}
			clear_trans_uart_pending();
		}
		
		return 1;
	}
	return 0;
}

/*
 * [SYN]
 * By: pick a uip_conns[c],
 * fill uip_conns[c].tcpstateflags = UIP_SYN_SENT;
 * and other fileds
 */
struct uip_conn *uip_tcp_connect(uip_ipaddr_t *ripaddr, u16_t rport)
{
	/* 三段式優雅連線：uip_connect()，參數包括 service ip address, remote port number */
	struct uip_conn *conn;
	conn = uip_connect(ripaddr, rport);
	rotate_random_and_show("uip_connect");
	return conn;
}

/* [RST ACK] both uip_abort() and also uip_conn->tcpstateflags = UIP_CLOSED
 * [FIN ACK] only uip_close()
 */
void uip_tcp_disconnect(uint8_t use_rst)
{
	if (use_rst) {
		uip_conn->tcpstateflags = UIP_CLOSED; //立即釋放 slot（無 TIME_WAIT）
		uip_abort();                          //送 RST 通知客戶端
	} else {
		/* 四段式優雅關閉：uip_close() 只設 uip_flags，回到 uip.c 的 appsend
		 * 才送出 FIN|ACK 並轉入 FIN_WAIT_1，後續 ACK/FIN/ACK 由 uIP 狀態機
		 * 自動完成，與 httpd 的 PSOCK_CLOSE 走同一條路。
		 *
		 * 絕不可在此先寫 tcpstateflags = UIP_CLOSED：那行在 RST 流程是刻意的
		 * （讓自己不被 count 計入），在 FIN 流程雖會被 appsend 覆寫成
		 * FIN_WAIT_1 而「剛好會動」，但語意錯誤，且會誤導後人以為 FIN 也能
		 * 即刻釋放 slot。 */
		uip_close();
	}
}

void u2eth_disconnect(void)
{
	/* 本 bridge 埠已無「其他」ESTABLISHED 連線（多客戶端則等最後一條）
	 * → 切回 AT 模式。
	 *
	 * 為何必須在「發起關閉」的當下切、而不能等 FIN 交握完成後由下面的
	 * uip_closed() 分支切：主動關閉方最後一次 APPCALL 發生在 TIME_WAIT，
	 * 此時自己尚未 CLOSED，get_tcp_conn() 必 != 0；之後 TIME_WAIT 逾時在
	 * uip.c 裡是「只設 UIP_CLOSED、完全不發 APPCALL」。對端半關（只回 ACK
	 * 不回 FIN）時更是 FIN_WAIT_1 -> FIN_WAIT_2 直接 goto drop，一次 APPCALL
	 * 都不會有。兩種情況都再也沒有機會切回 AT 模式 → 會永久卡在透傳模式。 */
	if (count_tcp_uart_tx_conn_except(uip_conn) == 0) {
		tcp_connected = FALSE; //to at-cmd mode
		//atm_print("[DBG-A1] clear_trans_uart_pending() => atcmd_flag will=FALSE dscnnt=%u\r\n", dscnnt_start);
		clear_trans_uart_pending();
		//atm_print("[SERVED] disconnect done, 0 bridge tcp conn, to AT command mode\r\n");
	}
	//atm_print("[DBG-A2] close_pending return: dscnnt=%u atcmd=%u\r\n", dscnnt_start, atcmd_flag);
}

void reset_tcp_connect(void)
{
	strcpy((char *)reconn_addr, reconn_msg_tmp);
	
	keepalive_init();

	//atm_print("(--- tcp-server usart+++ close all, eth+++ close the sender one client ---)\r\n");
	if (at_type.role != ROLE_TCP_SERVER) {
		atcmd_resp_cmd("Bridge connection closed...");
		atm_print("\r\n");
	}

	if (at_type.role == ROLE_TCP_SERVER) {
		//atm_print("$\r\n");
		tcp_init(1); //already 0 connection! //atcmd_show_role();
		atcmd_tcpip_role0_tcplport_welcome_page();
	} else if (at_type.role == ROLE_TCP_DCLIENT || at_type.role == ROLE_TCP_SCLIENT) {
//		atm_print("$\r\n");
//		tcp_role2_client_welcome_lines(uip_conn);
	}
	
#ifdef ATCMD_UART_RX_DOUB_BUF
	memset(g_u8RecData, 0, sizeof(g_u8RecData));
	_clear_second_buffer();
#else
	memset(g_u8RecData, 0, sizeof(g_u8RecData));
#endif //ATCMD_UART_RX_DOUB_BUF
	//atm_print("[DBG-B1] closed/aborted path: atcmd_flag FALSE <- dscnnt=%u\r\n", dscnnt_start);
	atcmd_flag = ATCMD_FLAG_NO_DATA; //for all clear
//	check_DM9051_link = 0;
	tcp_connected = FALSE;
	tcp_connecting = FALSE;
}

void tcp_bridge_appcall(void) 
{
	struct bridge_conn_state *ka = (struct bridge_conn_state *)&(uip_conn->appstate.bridge);
	/* [DBG-ENTRY] 每次進入 appcall 都會輸出狀態資訊 */
	null_print("[DBG-TCP] appcall ENTER conn=%p state=%s(0x%02x) uip_flags=0x%02x close_pend=%u\r\n",
		uip_conn,
		(uip_conn->tcpstateflags == UIP_CLOSED) ? "CLOSED" :
		(uip_conn->tcpstateflags == UIP_SYN_RCVD) ? "SYN_RCVD" :
		(uip_conn->tcpstateflags == UIP_SYN_SENT) ? "SYN_SENT" :
		(uip_conn->tcpstateflags == UIP_ESTABLISHED) ? "ESTABLISHED" :
		(uip_conn->tcpstateflags == UIP_FIN_WAIT_1) ? "FIN_WAIT_1" :
		(uip_conn->tcpstateflags == UIP_FIN_WAIT_2) ? "FIN_WAIT_2" :
		(uip_conn->tcpstateflags == UIP_CLOSING) ? "CLOSING" :
		(uip_conn->tcpstateflags == UIP_TIME_WAIT) ? "TIME_WAIT" :
		(uip_conn->tcpstateflags == UIP_LAST_ACK) ? "LAST_ACK" : "UNKNOWN",
		uip_conn->tcpstateflags, uip_flags, ka->close_pending);
	if(uip_connected()) {
		tcp_connected = TRUE;
		ka->close_pending = BRIDGE_CLOSE_NONE; //per-conn 初始化：新連線天生不帶斷線意圖 //= uip_conn->appstate.bridge.close_pending
		ka->newdata_cp = BRIDGE_CLOSE_NONE;

		atcmd_resp_establish(); //atcmd_resp_cmd("Bridge connection established...\r\n");
		uip_keepalive_conn_arm(uip_conn); //啟動本連線的 keepalive 週期（idle 計時從現在開始）

		//atcmd_show_establish();
		if (at_type.role == ROLE_TCP_SERVER)
			atm_print("[CNNT] clnt_lastport %u ...\r\n", HTONS(uip_conn->rport));
		else
			atm_print("[CNNT] lastport %u ...\r\n", HTONS(uip_conn->lport));
		//uip_keepalive_conn_arm_show();
		if (at_type.keepalive_mode) {
			atm_print("[KEEPALIVE] keepalive_no_data_period %u seconds ...\r\n",
			#ifdef KEEPALIVE_RESET_ACTIVITY_FAST_TEST
				KEEPALIVE_FAST_NO_DATA_PERIOD
			#else
				KEEPALIVE_WORK_NO_DATA_PERIOD
			#endif
			);
		}

		#if ROLE0_TCP_LOG
		check_tcp_conn("[connected]"); //atcmd_... show tcpip connections....
		#endif

		Buf_Ok = FALSE; //no data ready
		boot_start = FALSE;
//		check_DM9051_link = 1; //already connect don't check network line
		sprintf((char *)reconn_addr, "TCP Connect:%d.%d.%d.%d:%d",uip_ipaddr1(BUF->srcipaddr), uip_ipaddr2(BUF->srcipaddr),
			uip_ipaddr3(BUF->srcipaddr), uip_ipaddr4(BUF->srcipaddr), HTONS(BUF->srcport));
	}

#if 1
	/* per-conn +++ 斷線：只處理「本連線」被標記 close_pending 的情形。
	 *
	 * close_pending 由 recv_cmd_auto_disconnect() 針對 +++ 當下符合的 bridge
	 * 連線逐條設定（存在每個 uip_conn 的 appstate 內）。新連線於 uip_connected()
	 * 初始化為 0，天生不帶斷線意圖，因此絕不會被舊的斷線波及——徹底根除
	 * 「舊全域旗標殘留 → 新連線一 ESTABLISHED 就被立刻 RST」的死結。
	 *
	 * tcp_appcall 只對 bridge 埠的連線分派到本函式，故 close_pending 被設起
	 * 即代表這條就是要斷的 bridge 連線，無需再比對 role。 */
	if (ka->close_pending) { //= uip_conn->appstate.bridge.close_pending
		uint8_t use_rst;
		
	//atm_print("[DBG-A] close_pending=%u, dscnnt=%u atcmd=%u => will return early!\r\n",
	//	ka->close_pending, dscnnt_start, atcmd_flag);
	//atm_print("KeepAlive HAS (ka->close_pending).Debug.INFO!!\r\n");

		/* REXMIT 判斷：uip.c 的重送路徑是
		 *     uip_flags = UIP_REXMIT; UIP_APPCALL(); goto apprexmit;
		 * —— 直接跳過 appsend 的 UIP_CLOSE / UIP_ABORT 檢查，這一段 uip_close()
		 * 送不出 FIN。對端的 RST 流程因為是自己動手改 tcpstateflags 才不受影響。
		 * 如果在此情況下仍然保留 close_pending，便會出現「切回 AT 模式但一個 FIN 都沒送」
		 * 的狀態，連線停留在 ESTABLISHED 一路重傳到 UIP_MAXRTX 才 RST 收口。
		 * 因此保留 close_pending，等 outstanding 被 ACK 後的下一次 poll 再關。
		 * （對端已死掉時 outstanding 一直不被 ACK，uip.c 會在 UIP_MAXRTX 後自行
		 *   RST 收口，不會卡住。） */
		if (uip_rexmit())
			return;

		use_rst = (ka->close_pending == BRIDGE_CLOSE_RST); //= uip_conn->appstate.bridge.close_pending

//#if !BRIDGE_GRACEFUL_CLOSE_EN
//		use_rst = 1; /* 全域退回：不論任何狀態，一律還原成原本的 RST 行為 */
//#endif

		/* UIP_POLL change to
		 * UIP_ABORT/UIP_CLOSE.
		 */
		uip_tcp_disconnect(use_rst);
		/* Clean tcp_connected = FALSE, and
		 * usart comBytes clean.
		 */
		u2eth_disconnect();

		//null_print("so HERE appcall set uip %s\r\n", uip_aborted() ? "UIP_ABORT" : uip_closed() ? "UIP_CLOSE" : "UIP_XXXXX");
		//null_print("[*so HERE] appcall %s bridge conn, %d:%d:%d:%d rport %u lport %u /to be closed in such as uip_process()\r\n",
		//	use_rst ? "abort (RST)" : "close (FIN)",
		//	uip_ipaddr1(uip_conn->ripaddr), uip_ipaddr2(uip_conn->ripaddr),
		//	uip_ipaddr3(uip_conn->ripaddr), uip_ipaddr4(uip_conn->ripaddr),
		//	HTONS(uip_conn->rport), HTONS(uip_conn->lport));

		/* check wireshark to confirm the close at close-time */
		/* search for the 四段式優雅關閉 for its close at close-time */
		ka->close_pending = BRIDGE_CLOSE_NONE; //只清「自己」這條 //接下來uip_process才會改tcpstateflags並接續後續四段式優雅關閉的處理
		
		//mark_bridge_close_handled(); //bridge_clear_state();
		return;
	}
#endif

	/* [DBG-B] 進入 closed/aborted 檢查前 */
	//atm_print("[DBG-B] before closed/aborted: dscnnt=%u atcmd=%u\r\n", dscnnt_start, atcmd_flag);
	if(uip_closed() || uip_aborted()) {
		/* close or abort
		 */
#if UIP_CLOSE_DEBUG
		atm_print("[%s] conn->lport %u conn->rport %u\r\n", uip_flag_desc(), HTONS(uip_conn->lport), HTONS(uip_conn->rport));
		atm_print("[%s] appcall ENTER conn=%p state=%s(0x%02x) uip_flags=0x%02x close_pend=%u\r\n",
			uip_flag_desc(), uip_conn,
			(uip_conn->tcpstateflags == UIP_CLOSED) ? "CLOSED" :
			(uip_conn->tcpstateflags == UIP_SYN_RCVD) ? "SYN_RCVD" :
			(uip_conn->tcpstateflags == UIP_SYN_SENT) ? "SYN_SENT" :
			(uip_conn->tcpstateflags == UIP_ESTABLISHED) ? "ESTABLISHED" :
			(uip_conn->tcpstateflags == UIP_FIN_WAIT_1) ? "FIN_WAIT_1" :
			(uip_conn->tcpstateflags == UIP_FIN_WAIT_2) ? "FIN_WAIT_2" :
			(uip_conn->tcpstateflags == UIP_CLOSING) ? "CLOSING" :
			(uip_conn->tcpstateflags == UIP_TIME_WAIT) ? "TIME_WAIT" :
			(uip_conn->tcpstateflags == UIP_LAST_ACK) ? "LAST_ACK" : "UNKNOWN",
			uip_conn->tcpstateflags, uip_flags, ka->close_pending);
#endif
		if (uip_conn->tcpstateflags == UIP_ESTABLISHED) {
				if (at_type.role == ROLE_TCP_SERVER) {
					atm_print("\r\n");
					atm_print("-Bridge connection closing... of %u\r\n", HTONS(uip_conn->rport));
					//atm_print("--- Quit OK, tcp-server close the sender one client ---\r\n");
					//atm_print("\r\n");
					if (get_tcp_conn() == 1) {
						atm_print("------------------ role %u; all connections closed ---\r\n", at_type.role);
						//atcmd_tcpip_role0_tcplport_welcome_page();
					}
				} else {
					atm_print("\r\n");
					//atm_print("-Bridge connection closing... clnt-lastport %u\r\n", HTONS(uip_conn->lport));
					atm_print("--- Close by server (lastport %u) ---\r\n", HTONS(uip_conn->lport));
					if (get_tcp_conn() == 1) {
						atm_print("------------------ role %u; all connections closed ---\r\n", at_type.role);
						//atm_print("--- tcp-client close from sender which is the server..closed.s ---\r\n");
						reset_tcp_connect();
						atcmd_resp_atcmd_ready();
					}
				}
		}
		if (uip_conn->tcpstateflags == UIP_CLOSED) {
			if(tcp_connected == TRUE){
			  /* only 1 tcp connection (multi-enter tobe 0 tcp connection), to at-cmd mode */
			  //atm_print("--- tcp-client close from sender which is the server..closed.e ---\r\n");
			  if (get_tcp_conn() == 0) {
				#if UIP_CLOSE_DEBUG
				//atm_print("tcp 0 conn, all connections closed end\r\n");
				atm_print(" 9.closed tcp_send_ack.done.<NOT>.tcp_current_clear(conn) - tcp_conn()= %u\r\n", get_tcp_conn());
				#endif
				
				reset_tcp_connect();
			  }
			  else { //in the-way
				tcp_still_init(1);
			  }
			}
			/*else{
				_tcp_init();
				_EthernetInit_Done();
			}*/
			/* Add below for working with bridge_init(void) IN etherbridge_core.c,
			 * making the TCP client PROCESS re-connect operation!
			 */
			else {
				tcp_connecting = FALSE;
			}
		}
	}
	
	if(uip_timedout()){
//		atcmd_resp_cmd("Bridge connection timeout...\r\n");
		if((at_type.role == ROLE_TCP_DCLIENT) || (at_type.role == ROLE_TCP_SCLIENT)){
		 atcmd_resp_connect_timeout(&at_type.tcp_raddr, at_type.tcp_rport);
		 atcmd_resp_cmd("Device not reponse and not found...\r\n");
//		 sprintf(at_tmpstr, "Bridge connection %d.%d.%d.%d timeout...",
//			uip_ipaddr1(at_type.tcp_raddr),uip_ipaddr2(at_type.tcp_raddr),uip_ipaddr3(at_type.tcp_raddr),uip_ipaddr4(at_type.tcp_raddr));
//		  atcmd_resp_cmd(at_tmpstr);
		} else if ((at_type.role == ROLE_UDP_DCLIENT) || (at_type.role == ROLE_UDP_SCLIENT)) {
		 atcmd_resp_connect_timeout(&at_type.udp_raddr, at_type.udp_rport);
		 atcmd_resp_cmd("Device not reponse and not found...\r\n");
//		 sprintf(at_tmpstr, "Bridge connection %d.%d.%d.%d timeout...",
//			uip_ipaddr1(at_type.udp_raddr),uip_ipaddr2(at_type.udp_raddr),uip_ipaddr3(at_type.udp_raddr),uip_ipaddr4(at_type.udp_raddr));
//		  atcmd_resp_cmd(at_tmpstr);
		}
		
		if((at_type.role == ROLE_TCP_SERVER) || (at_type.role == ROLE_UDP_SERVER)) {
			sprintf(at_tmpstr, "Bridge tcp_bridge_appcall timeout...");
			atcmd_resp_cmd(at_tmpstr);
		}
		
		if (at_type.role == ROLE_TCP_SERVER) {
			atm_print("\r\n");
			atcmd_show_role();
			atcmd_tcpip_role0_tcplport_welcome_page();
		}

		//_tcp_init();
		//_EthernetInit_Done();
//		check_DM9051_link = 0;
	}
	
	/* [DBG-C] 進入 newdata 檢查前 */
	//atm_print("[DBG-C] before newdata: dscnnt=%u atcmd=%u\r\n", dscnnt_start, atcmd_flag);
	if(uip_newdata()) {		//Ethernet data income
		uint8_t quick_ok;

		if(uip_datalen() > TransData_Size)
			uip_len = TransData_Size;

#if 1
		//[Frank recommand! TCP data mode]
		quick_ok = recv_cmd_auto_disconnect(UIP_PROTO_TCP);
		//we think, when server respnse data to us, means connection is working.
		//Note: We send data to server is not right thing to trigger keepalive here!
		keepalive_init(); //ka_type._ka_no_data_tick= 0; //keepalive renew 
#endif
	
		u_txlen = uip_len;
		if(u_txlen > 0 && quick_ok == 0){
			uart_tx(UIP_PROTO_TCP);
			u_txlen = 0; // clear tx lenght
			
			//At-cmd, echo.baseline.
			//[will no need for custom's board, for only +++ sent.]
		}
	}
	
	//--- UART1 income data ---
	// [Disconnect send: higher priority, outside tcp_connected gate]
	/* [DBG-D] L561 最後判斷前，輸出兩種狀態的最後資訊 */
	//atm_print("[DBG-D] L561 check: dscnnt=%u atcmd=%u => will %s\r\n",
	//	dscnnt_start, atcmd_flag, (dscnnt_start && atcmd_flag) ? "ENTER" : "SKIP");
	if (dscnnt_start && atcmd_flag & ATCMD_FLAG_TRANS_DATA) {
		//atm_print("do send dscnnt_start!!\r\n");
		uip_send(g_u8RecData, gt_u32comRbytes);
//		gt_comeDataUsart2++;
		set_conn_private_flag(ka, 0);
		if (is_tcp_trans_all_clear()) { //.if (get_tcp_conn() == gt_comeDataUsart2)
			dscnnt_start = FALSE;
			clear_trans_uart_pending();
			atm_print("clear dscnnt_start flags!!\r\n");
		}
	} else
	if((atcmd_flag & (ATCMD_FLAG_ATCMD_DATA | ATCMD_FLAG_TRANS_DATA)) && tcp_connected) { //TCP

		if((at_type.trans_len != 0) && gt_u32comRbytes >= at_type.trans_len){
			//here ~clear_trans_uart_pending();
			uip_send(g_u8RecData, at_type.trans_len);	
			/* chunk is to do 
			 */
			atcmd_flag = ATCMD_FLAG_NO_DATA; //for on trans
			gt_u32comRbytes = 0;
		}else if(at_type.trans_len == 0){
			if (util_start || keyin_mode) {
				/* Trans from USART to TCP_SRV (which is listening or we listen who connect to us) ... */
				/* need add usart interrupt receive function, for the USART of each porting MCU for this to have u8RecData */
				uint8_t disconnect = 0;

				/* dbg */
				if (g_u8RecData[0] == '+') {
//					uint8_t quick_ok;
//					atm_resp_to_usart(g_u8RecData, gt_u32comRbytes);
//					quick_ok = 
					disconnect = recv_cmd_auto_disconnect(ROLE_UDP_SCLIENT); //Revised for USART "+++"!
				}
			
				if (!disconnect)
					uip_send(g_u8RecData, gt_u32comRbytes);
//				gt_comeDataUsart2++;
				
				//udp_print("tcp send %u/%u\n", gt_comeDataUsart2, get_tcp_conn());
				set_conn_private_flag(ka, 0); //zzz
				if (is_tcp_trans_all_clear()) { //(get_tcp_conn() == gt_comeDataUsart2)
					clear_trans_uart_pending();
				}
			}
		}
	}	
	
} //'appstate'

int dump_data1(uint8_t *packet_data, uint16_t packet_len)
{
  {
	uint16_t i, j, rowsize = 32;
	int splen;
	uint16_t rlen;
	char line[120];

	for (i = 0; i < packet_len; i += rlen) {
	  rlen = packet_len - i;
	  if (rlen >= rowsize) rlen = rowsize;

	  splen = 0;
	  splen += sprintf(line + splen, " %3u", i);
	  for (j = 0; j < rlen; j++) {
		if (!(j % 8))  splen += sprintf(line + splen, " ");
		if (!(j % 16)) splen += sprintf(line + splen, " ");
		splen += sprintf(line + splen, " %02x", packet_data[i + j]);
	  }
	  atm_print("%s\r\n", line);
	}
  }
//  link_log_reset_allow_num_dump_data++;
  return 1;
}

int dump_data2(uint8_t *packet_data, uint16_t packet_len)
{
  {
	uint16_t i, j, rowsize = 32;
	int splen;
	uint16_t rlen;
	char line[120];

	for (i = 0; i < packet_len; i += rlen) {
	  rlen = packet_len - i;
	  if (rlen >= rowsize) rlen = rowsize;

	  splen = 0;
	  splen += sprintf(line + splen, " %3u", i);
	  for (j = 0; j < rlen; j++) {
		if (!(j % 8))  splen += sprintf(line + splen, " ");
		if (!(j % 16)) splen += sprintf(line + splen, " ");
		splen += sprintf(line + splen, "  %c", packet_data[i + j]);
	  }
	  atm_print("%s\r\n", line);
	}
  }
//  link_log_reset_allow_num_dump_data++;
  return 1;
}

//#include "uip.h"
extern void uip_arp_update(uint16_t *ipaddr, struct uip_eth_addr *ethaddr);

void udp_bridge_appcall_role_4_5(void)
{
	uint8_t quick_ok;

	if(uip_newdata()) {	//Ethernet data income
	
		#if ROLE5_UDP_LOG
		list_udp_conn("[new_data]");
		//atm_print("udp newdata: \r\n");
		//dump_data1(uip_buf, 14+20+20);
		#endif

	#if 1
		/* UDP
		 * role4/role5 only interest local port or in rhost ip and rhost rport. jos.
		 */
		/* old
		 */
		//if (uip_ipaddr_cmp(IPBUF->srcipaddr, at_type.udp_raddr))
		/* new
		 */
		if (/*at_type.role == ROLE_UDP_SERVER || */
			(/*(at_type.role != ROLE_UDP_SERVER) &&*/ uip_ipaddr_cmp(IPBUF->srcipaddr, at_type.udp_raddr)))
	#endif
		{
			/* old
			 */
		   //if ( UDPBUF->destport == HTONS(at_type.u_lport) || UDPBUF->srcport == HTONS(at_type.udp_rport))
			/* new
			 */
		   //if ( UDPBUF->destport == HTONS(at_type.udp_rport + 1) && UDPBUF->srcport == HTONS(at_type.udp_rport))
			/* new
			 */
			/* (TCP LOCAL PORT is random as lastport)
			 * UDP LOCAL PORT is made identical to .udp_rport restored with 'DEF_UDP_REMOTE_PORT'
			 */
		   if ( UDPBUF->destport == HTONS(udp_bind_local_port()) && UDPBUF->srcport == HTONS(at_type.udp_rport))
		   {
				if(uip_datalen() > TransData_Size)
					uip_len = TransData_Size;

				//udp_print("0. udp_bridge_appcall %x \r\n", uip_len);
				//if((at_type.role == ROLE_UDP_SERVER) && (UDPSrvConnFlag == 1)){
				
					#if ROLE5_UDP_LOG
					//UDPSrvConnFlag = 0;
					//udp_print("destport = %d, srcport = %d, %d\r\n", UDPBUF->destport, UDPBUF->srcport, (u16)(uip_buf[34]<<8) | uip_buf[35]);

					if (!check_udp_conn("[udp_bridge]_udp"))
						udp_print("[udp_bridge_]: upd_conn[0] (First )\r\n"); //this no-way!!
					#endif

					/* uip_maintain the uip_udp_conns[c],
					 * we need only know if newdata can make '_udp_connected' true
					 */
					//for(c = 0; c < UIP_UDP_CONNS; ++c) {
//					do {
//						uint16_t pktsrcport = (((u16)(uip_buf[34] << 8) | uip_buf[35])); //HTONS()
//						uint16_t pktdestport = (((u16)(uip_buf[36] << 8) | uip_buf[37])); //HTONS()
//						
//						udp_print(".DBG: udp lport %u, pkt srcport %u, destport %u\r\n", at_type.u_lport, pktsrcport, pktdestport);
//						
//						if (at_type.u_lport == pktdestport) {
//						/* role 3 interest in the connect-in client, jos
//						 */
						uip_arp_update(IPBUF->srcipaddr, &IPBUF->ethhdr.src);
//						}
//					} while(0);
					//}
			
					sprintf((char *)reconn_addr, "New UDPConn:%d.%d.%d.%d : %d",
							uip_ipaddr1(UDPBUF->srcipaddr), uip_ipaddr2(UDPBUF->srcipaddr),
							uip_ipaddr3(UDPBUF->srcipaddr), uip_ipaddr4(UDPBUF->srcipaddr),  HTONS(UDPBUF->srcport));
				//}
				udp_print(".[This udp newdata play 'reconn_addr' as: %s]\r\n", reconn_addr);
				udp_print("\r\n");

	#if 1
				//[Frank recommand! UDP data mode, instead of UDP ok.]
				quick_ok = recv_cmd_auto_disconnect(UIP_PROTO_TCP); //JJ?TCP, ok instead of UDP in this x_disconnect() ok	
				if (quick_ok)
						return;
	#endif

//				atm_print("UDP-in [role%u]\r\n", at_type.role);
				u_txlen = uip_len;
				if(u_txlen > 0){
					uart_tx(UIP_PROTO_UDP);
					u_txlen = 0;
				}
				//atm_tx("\r\n"); //.atm_tx(" [;]\r\n");
				udp_conn_establish_log(); //udp_connected |= UPDATE_UDP_CONNECTED;
		   }
		 }
		 else
		   udp_print("[Err src ip %d.%d.%d.%d]\r\n", IPBUF->srcipaddr[0] & 0xff, IPBUF->srcipaddr[0] >> 8, 
								IPBUF->srcipaddr[1] & 0xff, IPBUF->srcipaddr[1] >> 8);
	}
}

/**
 * \brief      Initialize the bridge server
 *
 *             This function initializes the bridge server and should be
 *             called at system boot-up.
 */
static struct timer schd_next_conn_timer;

static void bridge_start_role_session(void)
{
	EthernetInitDoneFlag = 0;
	udp_print(UDP_HEAD "%s\r\n", role_desc_string(at_type.role));
	udp_print(UDP_HEAD "role %u\r\n", at_type.role);
//	atm_printf("[ATCMD LOG] %s\r\n", role_desc_string(at_type.role));
	atm_printf("[ATCMD LOG] role %u\r\n", at_type.role);

#if 1
#ifdef UIP_USE_BIGDATA_SIZE
	if ((at_type.role == ROLE_TCP_SERVER) ||
		(at_type.role == ROLE_TCP_DCLIENT) ||
		(at_type.role == ROLE_TCP_SCLIENT)) {
		AT_USART_DMA_RxToggle(2920); //UIP_CONF_BUFFER_SIZE 2974
	} else {
		AT_USART_DMA_RxToggle(1460); //UIP_CONF_BUFFER_SIZE 1536
	}
#endif //UIP_USE_BIGDATA_SIZE
#endif

	strcpy((char *)reconn_addr, reconn_msg_tmp);

	switch (at_type.role) {
	case ROLE_TCP_SERVER:
		atcmd_tcpip_tcplport();
		break;
	case ROLE_TCP_SCLIENT:
		atcmd_tcpip_tcpconn();
		tcp_connecting = TRUE;
		break;
	case ROLE_UDP_SERVER:
		udp_server_init();
		break;
	case ROLE_UDP_SCLIENT:
		atcmd_tcpip_udpconn(ROLE_UDP_SCLIENT);
		//atm_print("Role 5 OK: udp_connected = 0x%02x\r\n", udp_connected);
		break;
	default:
		break;
	}
}

uint8_t schedule_next_connecting = FALSE; //FALSE to start, TRUE to repeat
uint8_t schedule_once_time_flag = FALSE; //FALSE to stop, TRUE to trigger-start
static void bridge_retry_role_connect(void)
{
	if (boot_start == FALSE)
		return;

	/* When role == 2, keep retrying the TCP connect until it succeeds. */
	if (g_net_state != NET_STATE_READY)
		return;

	//if (tcp_connected)
	//	schd_sec = 3;
	clock_time_t schd_sec = 0;

	if (tcp_connected == FALSE && tcp_connecting == FALSE) {
		//static uint8_t schedule_next_connecting = FALSE;
		//static uint8_t schedule_once_time_flag = FALSE;

		switch (at_type.role) {
		case ROLE_TCP_DCLIENT:
			/* one time
			 */
			schd_sec = 3;
			if (!schedule_next_connecting) {
				timer_set(&schd_next_conn_timer, CLOCK_SECOND * schd_sec);
				schedule_next_connecting = TRUE;

				schedule_once_time_flag = TRUE;
			} else if (schedule_once_time_flag == TRUE) {
				if (timer_expired(&schd_next_conn_timer)) {
					//atm_print("(role %u sync send %d seconds expired!)\r\n", at_type.role, schd_sec);
					atcmd_resp_connect_timeout(&at_type.tcp_raddr, at_type.tcp_rport);
					atm_print("(role %u sync send %d seconds expired! Stop!)\r\n", at_type.role, schd_sec);
					tcp_connecting = TRUE;
					
					schedule_once_time_flag = FALSE;
				}
			}
			break;
		case ROLE_TCP_SCLIENT:
			/* repeat
			 */
			schd_sec = 3;
			if (!schedule_next_connecting) {
				//atm_print("(role 2 next_conn_timer %d seconds)\r\n", schd_sec);
				timer_set(&schd_next_conn_timer, CLOCK_SECOND * schd_sec);
				//schd_sec *= 2;
				//if (schd_sec > 50)
				//	schd_sec = 50;
				schedule_next_connecting = TRUE;
			} else if (timer_expired(&schd_next_conn_timer)) {
				atcmd_resp_connect_timeout(&at_type.tcp_raddr, at_type.tcp_rport);
				atm_print("(role %u sync send %d seconds expired! Retry!)\r\n", at_type.role, schd_sec);
				atcmd_tcpip_tcpconn();
				tcp_connecting = TRUE;
			}
			break;
		default:
			break;
		}
	}
}

uint8_t udp_connected_old = 0xff;
void bridge_init(void)
{
	if (EthernetInitDoneFlag == 1 && g_net_state == NET_STATE_READY) {
		bridge_start_role_session();
		return;
	}

	bridge_retry_role_connect();

	{
		if (at_type.role == ROLE_UDP_DCLIENT || at_type.role == ROLE_UDP_SCLIENT) {
			if (udp_connected_old != udp_connected) {
				udp_connected_old = udp_connected;
				
				#if ROLE5_UDP_LOG
				//=atm_print("bridge_init: check udp_connected (%x)\r\n", udp_connected_old);
				sprintf(at_tmpstr, "bridge_init: role %u, per udp_bind, udp conn count %d, udp_connected (%x) --",
					at_type.role, get_udp_conn(), udp_connected_old);
				atcmd_resp_cmd(at_tmpstr);
				//.atcmd_resp_tcpip_role(0);
				#endif
			}
		}
	}
}
/*---------------------------------------------------------------------------*/
