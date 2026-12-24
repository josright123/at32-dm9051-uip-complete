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
extern int strcasecmp(const char *s1, const char *s2);
	/*** AT command *****************/
uint16_t u_txlen = 0;
//BUF_NO Free_Buf_Now;
//BUF_NO Full_Buf_Now;
boolean Buf_Ok; 
char reconn_addr[64] = { 0 }; //char reconn_addr[64]; //remote connect address
char reconn_msg_tmp[] = {"Config Mode~~~!!!"};
/*
* uart_tx(): Move ethernet data to UART1 buffer
*/
void uart_tx(uint8_t flag) 
{	
	const uint8_t *src;

	if (flag == UIP_PROTO_TCP) {
		src = BUFD;
	} else if (flag == UIP_PROTO_UDP) {
		src = UDPBUFD;
	} else {
		return; /* 未知來源，不送舊資料 */
	}

	hal_uart_at_trans_write(src, u_txlen);
	u_txlen = 0;
}

/* 取得目前 uip_buf 內 TCP 封包的 remote port（來源 port） */
uint16_t get_input_buf_tcp_rport(void)
{
	/* BUF->srcport 已是 network order，轉回 host order */
	//return HTONS(BUF->srcport);
	return BUF->srcport;
}

void close_trans_quick_ok(void)
{
	keepalive_init();
	atcmd_resp_cmd("Bridge connection closed...");
//.	atcmd_resp_atcmd_ready();
	atcmd_resp_cmd("Quit OK");
//.	atcmd_role_status_and_conn_count(UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG); //too too early
	atm_print("\r\n");
	strcpy((char *)reconn_addr, reconn_msg_tmp);
}

void non_trans_ok(void)
{
	keepalive_init();
	strcpy((char *)reconn_addr, reconn_msg_tmp);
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
						#if ROLE0_TCP_LOG
						atm_print("[DISC] +++ set_close_pending tcp_conn[%u] rport %u\r\n",
								c, HTONS(uip_conns[c].rport));
						#endif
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
						atm_print("[DISC] uart request fin_ack tcp_conn[%u] rport %u\r\n",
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
//atm_print("udp_delete_conn, rol3, ...\r\n");
			delete_udp_conn(0, 0); //disconnect all, when udp-server
//			{
//				uint8_t c, n = 0;
//				for(c = 0; c < UIP_UDP_CONNS; c++) {
//					//if (uip_udp_conns[c].lport && 
//					// (uip_udp_conns[c].lport != HTONS(51000) && uip_udp_conns[c].lport != HTONS(7))) 
//					if (is_udp_count_trans_conn(&uip_udp_conns[c])) {
//						n++;
//						atm_print(" %u", n);
//					}
//				}
//				atm_print(" {is_udp_count_trans_conn}\r\n");
//				//return n;
//			}
//			{
//				uint8_t c, n = 0;
//				for(c = 0; c < UIP_UDP_CONNS; c++) {
//					if (is_udp_trans_conn(&uip_udp_conns[c])) {
//						n++;
//						atm_print(" %u", n);
//					}
//				}
//				atm_print(" (is_udp_trans_conn)\r\n");
//			}
//			atm_print("[NOTE] delete_udp_conn(0, 0) get_udp_conn() %u\r\n",
//				get_udp_conn());
			if (get_udp_conn() == 0)
				udp_connected = UPDATE_UDP_NULL; //need-this for USART "+++"
			return 1;
		} else {
atm_print("udp_delete_conn, rol4/5, ...\r\n");
			//.check_udp_conn("s0");
			delete_udp_conn(HTONS(UDPBUF->destport), HTONS(UDPBUF->srcport)); //only the current packet's udp conn
			//.check_udp_conn("e0");
			if (get_udp_conn() == 0) //of if (u2eth_udp_connect_clean_task())
			{
				udp_connected = UPDATE_UDP_NULL;
				/* listener 已經註冊上面的全域關閉（見上方 if 前的說明），提醒使用者
				* 重送時要重下 UDPLPORT，否則只會看到 uip 的 no-matching 封包。 */
				return 1;
			}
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
		if (get_udp_conn() == 0) //of if (u2eth_udp_connect_clean_task())
		{
			udp_connected = UPDATE_UDP_NULL;
			/* listener 已經註冊上面的全域關閉（見上方 if 前的說明），提醒使用者
			* 重送時要重下 UDPLPORT，否則只會看到 uip 的 no-matching 封包。 */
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
				} 
				#if ROLE0_TCP_LOG
				else {
					atm_print("role %u, usart g_u8RecData[] CHECK clean condition\r\n", at_type.role);
				}
				#endif
			} else if (at_type.role == ROLE_TCP_SERVER) {
				if (state == ROLE_UDP_SCLIENT) {
					//clear_trans_uart_pending(); MAY CLEAN later!
				}
				#if ROLE0_TCP_LOG
				else {
					atm_print("role %u, usart g_u8RecData[] CHECK clean condition\r\n", at_type.role);
				}
				#endif
			}
		} else if (udp_connected & UPDATE_UDP_SEND) { //current udp can send
			if (is_udp_conn_establish()) {
				uint8_t udp_quit_ok;
				udp_quit_ok = u2eth_udp_delete_conn(state);
				close_trans_quick_ok();
				//.command_ok();
				if (udp_quit_ok) {
					quit_page(); //udp "+++"
				}	
			}
			else {
				//atm_print("[NOT-CNNT]\r\n");
				//if (u2eth_udp_connect_clean_task()) 
				if (u2eth_udp_delete_conn(state)) {
					non_trans_ok();
					
					if (at_type.role == ROLE_UDP_SERVER)
						quit_page(); //_welcome_page();
					else { //if (at_type.role == ROLE_UDP_DCLIENT || at_type.role == ROLE_UDP_SCLIENT)
						quit_page();
						//atcmd_resp_role_stop(at_type.role);
						//atcmd_resp_cmd("Only AT-CMD ready"); //atcmd_resp_atcmd_ready();
						//command_ok();
						//command_ok();
						//command_ok();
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
	if (at_type.role == ROLE_TCP_SERVER) {
		//atm_print("$\r\n");
		tcp_init(1); //already 0 connection! //atcmd_show_role();
		atcmd_tcpip_role0_tcplport_welcome_page();
	} else if (at_type.role == ROLE_TCP_DCLIENT || at_type.role == ROLE_TCP_SCLIENT) {
		atcmd_resp_atcmd_ready();
		atcmd_resp_cmd("Bridge connection closed...");
		command_ok();
		//atm_print("\r\n");
//		atm_print("$\r\n");
//		tcp_role_1_2_client_welcome_lines(uip_conn);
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

//static void tcp_bridge_log_entry(struct bridge_conn_state *ka)
//{
//	null_print("[DBG-TCP] appcall ENTER conn=%p state=%s(0x%02x) uip_flags=0x%02x close_pend=%u\r\n",
//		uip_conn, Name_of_TCP_state(),
//		uip_conn->tcpstateflags, uip_flags, ka->close_pending);
//}

static void tcp_bridge_on_connected(struct bridge_conn_state *ka)
{
	tcp_connected = TRUE;
	ka->close_pending = BRIDGE_CLOSE_NONE;
	ka->newdata_cp = BRIDGE_CLOSE_NONE;
	
atm_print("\r\n");
atm_print(".s\r\n");
	atcmd_show_tcp_srv_status(); //_atcmd_resp_establish();
	uip_keepalive_conn_arm(uip_conn);

	if (at_type.role == ROLE_TCP_SERVER)
		atm_print("[CNNT] clnt_lastport %u ...\r\n", HTONS(uip_conn->rport));
	else
		atm_print("[CNNT] lastport %u ...\r\n", HTONS(uip_conn->lport));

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
	check_tcp_conn("[connected]");
	#endif
	atcmd_role_status_and_conn_count("c", UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG);
atm_print(".e\r\n");
command_ok();

	Buf_Ok = FALSE;
	boot_start = FALSE;
	sprintf((char *)reconn_addr, "TCP Connect:%d.%d.%d.%d:%d",
		uip_ipaddr1(BUF->srcipaddr), uip_ipaddr2(BUF->srcipaddr),
		uip_ipaddr3(BUF->srcipaddr), uip_ipaddr4(BUF->srcipaddr), HTONS(BUF->srcport));
}

static int tcp_bridge_handle_close_pending(struct bridge_conn_state *ka)
{
	uint8_t use_rst;

	if (!ka->close_pending)
		return 0;

	if (uip_rexmit())
		return 1;

	use_rst = (ka->close_pending == BRIDGE_CLOSE_RST);
	uip_tcp_disconnect(use_rst);
	u2eth_disconnect();
	ka->close_pending = BRIDGE_CLOSE_NONE;
//.	atcmd_role_status_and_conn_count(UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG); //too early
	return 1;
}

static void tcp_bridge_handle_closed_or_aborted(struct bridge_conn_state *ka)
{
	if(!(uip_closed() || uip_aborted()))
		return;

	#if UIP_CLOSE_DEBUG
	atm_print("[%s] conn->lport %u conn->rport %u\r\n", uip_flag_desc(), HTONS(uip_conn->lport), HTONS(uip_conn->rport));
	atm_print("[%s] appcall ENTER conn=%p state=%s(0x%02x) uip_flags=0x%02x close_pend=%u\r\n",
		uip_flag_desc(), uip_conn, tcp_state_name(uip_conn->tcpstateflags),
		uip_conn->tcpstateflags, uip_flags, ka->close_pending);
	#endif

	if (uip_conn->tcpstateflags == UIP_ESTABLISHED) {
		if (at_type.role == ROLE_TCP_SERVER) {
			atm_print("\r\n");
			atm_print(" #---------------- role %u; close lastport %u\r\n", at_type.role, HTONS(uip_conn->rport));
			if ((get_tcp_conn() - 1) == 0) {
				//atm_print("\r\n");
				atm_print(" #---------------- role %u; all connections closed ---\r\n", at_type.role);
			} else {
				atm_print(" #---------------- role %u; still (cnn %u)\r\n", get_tcp_conn() - 1);
			}
		} else {
			atm_print("\r\n");
			//atm_print("--- Close by server (lastport %u) ---\r\n", HTONS(uip_conn->lport));
			if (get_tcp_conn() == 1) {
				atm_print(" #---------------- role %u; all connections closed ---\r\n", at_type.role);
				reset_tcp_connect(); //when uip_established state
				set_timer_tcp_reconnect("close-reconn"); //because server do (uip_closed() || uip_aborted()) by NetAsustant button - "Close"
			}
		}
	}

	if (uip_conn->tcpstateflags == UIP_CLOSED) {
		if(tcp_connected == TRUE){
			if (get_tcp_conn() == 0) {
				#if UIP_CLOSE_DEBUG
				atm_print(" 9.closed tcp_send_ack.done.<NOT>.tcp_current_clear(conn) - tcp_conn()= %u\r\n", get_tcp_conn());
				#endif
				reset_tcp_connect(); //when uip_close state
			}
			else {
				tcp_still_init(1);
			}
//.			atcmd_role_status_and_conn_count(UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG); //not this effect
		}
		else {
			tcp_connecting = FALSE;
		}
	}
}

static void tcp_bridge_handle_timedout(void)
{
	if(!uip_timedout())
		return;
//atm_print("TEST ROLE %u (tcp_bridge_handle_timedout)\r\n", at_type.role);
	if((at_type.role == ROLE_TCP_DCLIENT) || (at_type.role == ROLE_TCP_SCLIENT)){
		atcmd_resp_connect_timeout(&at_type.tcp_raddr, at_type.tcp_rport);
		atcmd_resp_cmd("Device not reponse and not found...");
		atcmd_resp_atcmd_ready();
		command_ok();
		
	} else if ((at_type.role == ROLE_UDP_DCLIENT) || (at_type.role == ROLE_UDP_SCLIENT)) {
		atcmd_resp_connect_timeout(&at_type.udp_raddr, at_type.udp_rport);
		atcmd_resp_cmd("Device not reponse and not found...");
		atcmd_resp_atcmd_ready();
		command_ok();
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
}

static void tcp_bridge_handle_newdata(void)
{
	uint8_t quick_ok = 0;

	if(!uip_newdata())
		return;

	if(uip_datalen() > TransData_Size)
		uip_len = TransData_Size;

	quick_ok = recv_cmd_auto_disconnect(UIP_PROTO_TCP);
	keepalive_init();

	u_txlen = uip_len;
	if(u_txlen > 0 && quick_ok == 0){
		uart_tx(UIP_PROTO_TCP);
		u_txlen = 0;
	}
}

void tcp_bridge_appcall(void) 
{
	struct bridge_conn_state *ka = (struct bridge_conn_state *)&(uip_conn->appstate.bridge);
	
	null_print("[DBG-TCP] appcall ENTER conn=%p state=%s(0x%02x) uip_flags=0x%02x close_pend=%u\r\n",
		uip_conn, Name_of_TCP_state(uip_conn),
		uip_conn->tcpstateflags, uip_flags, ka->close_pending);

	if(uip_connected()) {
		tcp_bridge_on_connected(ka);
	}

	if (tcp_bridge_handle_close_pending(ka))
		return;

	tcp_bridge_handle_closed_or_aborted(ka);
	tcp_bridge_handle_timedout();
	tcp_bridge_handle_newdata();
	tcp_uart_function_layer();
} //'appstate'

#if 0
int dump_data1(const uint8_t *packet_data, uint16_t packet_len)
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
#endif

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

				//(eth.in)
				/* udp-client (eth.in)
				 */
				u_txlen = uip_len;
				if(u_txlen > 0){
					uart_tx(UIP_PROTO_UDP);
					u_txlen = 0;
				}
				//hook_u_writeuart2('\r'); //.atm_tx(" [;]\r\n");
				//hook_u_writeuart2('\n');
//				.udp_conn_establish_log(uip_udp_conn, HTONS(uip_udp_conn->lport)); //udp_connected |= UPDATE_UDP_CONNECTED;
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
	udp_print(UDP_HEAD "%s, role %u\r\n", role_desc_string(at_type.role), at_type.role);
#if 0
//	atm_printf("[ATCMD LOG] %s\r\n", role_desc_string(at_type.role));
//	atm_printf("[ATCMD LOG] role %u\r\n", at_type.role);
	atm_printf("\r\n");
#endif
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
	case ROLE_TCP_DCLIENT: //for if re-connect (by _set_timer_tcp_reconnect())
	case ROLE_TCP_SCLIENT:
		//[This is special, Do it by re-try, But]
		//[NOT BY] set_timer_tcp_reconnect("session-reconn"); Here by below line:
		atcmd_tcpip_tcpconn();
		tcp_connecting = TRUE;
		break;
	case ROLE_UDP_SERVER:
		udp_server_init();
		break;
	case ROLE_UDP_DCLIENT: //only for as 'tcp dynamic client' for its re-connect above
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
//atm_print("TEST ROLE %u (bridge_retry_role_connect)\r\n", at_type.role);
	clock_time_t schd_sec = 0;
	if (tcp_connecting == TRUE && tcp_connected == FALSE && tcp_connecting == FALSE) {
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
//	atm_print("TEST ROLE %u (bridge_retry_role_connect)\r\n", at_type.role);
				if (timer_expired(&schd_next_conn_timer)) {
					//atm_print("(role %u sync send %d seconds expired!)\r\n", at_type.role, schd_sec);
					atcmd_resp_connect_timeout(&at_type.tcp_raddr, at_type.tcp_rport);
					atm_print("(role %u sync send %d seconds expired! Stop!)\r\n", at_type.role, schd_sec);
					command_ok();
					//tcp_connecting = TRUE;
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
				//tcp_connecting = TRUE;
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
