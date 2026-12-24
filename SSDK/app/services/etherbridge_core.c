/*******************************************
 * etherbridge.c
 * 
 *******************************************/
#include "uip_arp.h"
#include "developer_conf.h"
#include "stdio.h"
#include <string.h>
#include "atcommand.h"
#include "etherbridge.h"
#include "uip_keepalive.h"
#include "trans_level.h"
#include "udp_echo.h"
#include "udp_log.h"
#include "hal_system.h"

static const uip_ipaddr_t all_zeroes_addr = {0x0000,0x0000};
static const uip_ipaddr_t all_ones_addr = {0xffff,0xffff};
extern const EtherBridge_t udp_print_config;
extern const EtherBridge_t udp_command_chat;

void echo_init_and_udp_print_init(uint8_t show_ipconfig)
{
#if UDP_LOG_EN
	{
		udp_echo_init();
		log_udp_conn = udp_log_init(&udp_print_config); //udbg_
		if (log_udp_conn) {
			//.udp_print("[ATCMD LOG] READY %s\r\n", head);
			uip_udp_periodic_conn(log_udp_conn); //GO to udp_log_appcall(), has uip_send() insided
			
			if (uip_len > 0) {
				uip_arp_out();
				ethernetif_output();
			}
		}
		#if UDP_PRINT_LOG && 1
		//atm_print(" #NET-CTRL: (UDP_COMMAND=) %d.%d.%d.%d: localport %d\r\n",
		//	uip_ipaddr1(udp_command_chat.ip_addr), uip_ipaddr2(udp_command_chat.ip_addr), 
		//	uip_ipaddr3(udp_command_chat.ip_addr), uip_ipaddr4(udp_command_chat.ip_addr),udp_command_chat.lport);
		//atm_print(" #NET-CTRL: UDP_PRINT= %d.%d.%d.%d: remote_port %d\r\n",
		//	uip_ipaddr1(udp_print_config.ip_addr), uip_ipaddr2(udp_print_config.ip_addr), 
		//	uip_ipaddr3(udp_print_config.ip_addr), uip_ipaddr4(udp_print_config.ip_addr),udp_print_config.rport);
		if (show_ipconfig) {	
			net_ctrl_udp_connect(echo_conn);
			net_ctrl_udp_connect(log_udp_conn);
			//atm_print(" ##NET-CTRL: UDP_PRINT= remote_port %d local_port %d\r\n", HTONS(log_udp_conn->rport), HTONS(log_udp_conn->lport));
			/* Test
			 */
			net_stat_hostip();
			net_stat_role();
			//atm_print("\r\n");
		}
		#endif
	}
#endif
}

uint8_t is_tcp_trans_all_clear(void)
{
	uint8_t c;
	for(c = 0; c < UIP_CONNS; c++){
		if (uip_conns[c].appstate.bridge.trans_usart_in)
			return 0;
	}
	return 1;
}

uint8_t is_udp_trans_all_clear(void)
{
	uint8_t c;
	for(c = 0; c < UIP_UDP_CONNS; c++){
		if (uip_udp_conns[c].appstate.udpapp.bridge.trans_usart_in)
			return 0;
	}
	return 1;
}

/* either tcp or udp, share the same at this stage!
 */

//Same, below:
//appstate.bridge.trans_usart_in = 0;
//appstate.bridge.trans_usart_in = 1;
void set_conn_private_flag(struct bridge_conn_state *ka, uint8_t val)
{
	ka->trans_usart_in = val; //tcp
}

void set_udp_conn_private_flag(struct bridge_conn_state *udp_priv, uint8_t val)
{
	udp_priv->trans_usart_in = val; //udp
}

#if APPSTATE_LOG
void peek_udp_every_transfering_data_flags(char *head)
{
	uint8_t c;
	for(c = 0; c < UIP_UDP_CONNS; c++){
		#if 1
		atm_print("%s.peek udp conn [%u] trans_usart_in %u\r\n", head, c, uip_udp_conns[c].appstate.udpapp.bridge.trans_usart_in);
		#endif
	}
}
#endif

void set_every_transfering_data_flags(void) {
	uint8_t c;
	/* tcp */
	for(c = 0; c < UIP_CONNS; c++){
		if (uip_conns[c].tcpstateflags != UIP_CLOSED)
			set_conn_private_flag((struct bridge_conn_state *)&(uip_conns[c].appstate.bridge), 1);
	}
	/* udp, also make it anyhow! both set in the origin moment, process by each follow flow path */
	for(c = 0; c < UIP_UDP_CONNS; c++){
		if (/*uip_udp_conns[c].lport && */
		 uip_udp_conns[c].lport == HTONS(at_type.u_lport) &&
		 //(uip_udp_conns[c].lport != HTONS(51000) && uip_udp_conns[c].lport != HTONS(7))) //both 51000, 7 are for added extra-tasks.
		 (uip_udp_conns[c].rport != HTONS(udp_print_config.rport) && uip_udp_conns[c].lport != HTONS(udp_command_chat.lport))) //both (r 1000 ;l 51000), 7 are for added extra-tasks.
			set_udp_conn_private_flag((struct bridge_conn_state *)&(uip_udp_conns[c].appstate.udpapp.bridge), 1);
	}

//#if APPSTATE_LOG
//	peek_udp_every_transfering_data_flags("A");
//#endif
}

extern uint16_t uart_tx_pending_offset;

void clear_trans_uart_pending(void)
{
	//atm_print("appcall HAS (clear_trans_uart_pending).Debug.INFO!!\r\n");
	memset(g_u8RecData, 0, RecData_Size);
	gt_u32comRbytes = 0;
//	gt_comeDataUsart2 = 0;
	atcmd_flag = ATCMD_FLAG_NO_DATA;

	uart_tx_pending_offset = 0;
}

/* 判斷 conn 是否為「已 ESTABLISHED 的 bridge 透傳連線」。
 * role 0     : TCP server，比對本地埠 t_lport
 * role 1 / 2 : TCP client，比對遠端 IP + 遠端埠 tcp_rport
 * tcpstateflags 需遮 UIP_TS_MASK：ESTABLISHED 可能同時帶 UIP_STOPPED。
 * Web server(port 80) 永遠不算 bridge，避免同一台電腦同時開 web 與
 * bridge 時，瀏覽器來源埠剛好撞到 tcp_rport 而被誤判進
 * keepalive / 計數 / poll 路徑。
 * 供 count_tcp_uart_tx_conn()、tcp_bridge_poll_pending_tx()、
 * uip_keepalive.c 的 keepalive 判定共用，避免比對規則各自維護而失同步。 */
uint8_t tcp_bridge_conn_match(const struct uip_conn *conn)
{
	if ((conn->tcpstateflags & UIP_TS_MASK) != UIP_ESTABLISHED)
		return 0;
#ifdef HTTP_SERVER_SUPPORT //#if WEB_EN ~ #endif
	if (conn->lport == HTONS(80))
		return 0;
#endif
	if (at_type.role == ROLE_TCP_SERVER)
		return conn->lport == HTONS(at_type.t_lport);
	if (at_type.role == ROLE_TCP_DCLIENT || at_type.role == ROLE_TCP_SCLIENT)
		return conn->rport == HTONS(at_type.tcp_rport) &&
			   uip_ipaddr_cmp(conn->ripaddr, at_type.tcp_raddr);
	return 0;
}

uint8_t is_udp_trans_conn(struct uip_udp_conn *conn) {
	/* Table content value */
//	if (uip_ipaddr_cmp(conn->ripaddr, all_zeroes_addr) &&
//		conn->lport == HTONS(udp_command_chat.lport)) //'7'
//		return 0;
	/* Connected content value */
	if (conn->lport == HTONS(udp_command_chat.lport)) //'7'
		return 0;

	if (uip_ipaddr_cmp(conn->ripaddr, udp_print_config.ip_addr) && //(255,255,255,0)
		conn->rport == HTONS(udp_print_config.rport)) //'1000'
		return 0;

	/* After previous handler, No way */ 
	if (conn->lport == 0) //the table real entry check, may be NO-way
		return 0;

	return 1;
}

uint8_t is_udp_count_trans_conn(struct uip_udp_conn *uip_udp_conn) {
	if (uip_ipaddr_cmp(uip_udp_conn->ripaddr, all_ones_addr) &&
		uip_udp_conn->lport == HTONS(at_type.u_lport))
		return 0;
		
	return is_udp_trans_conn(uip_udp_conn);
}

#if 1
uint8_t get_udp_conn(void)
{
	uint8_t c, n = 0;
	for(c = 0; c < UIP_UDP_CONNS; c++) {
		 if (is_udp_count_trans_conn(&uip_udp_conns[c]))
			n++;
	}
	return n;
}

uint8_t get_udp_conn_table_count(void)
{
	uint8_t c, n = 0;
	for(c = 0; c < UIP_UDP_CONNS; c++) {
		if (/*uip_udp_conns[c].rport == 0 &&*/ uip_udp_conns[c].lport == 0)
			continue;
		n++;
	}
	return n;
}

//uint8_t list_created_udp_conn_entry(uint8_t c)
//{
//		if (is_udp_trans_conn(&uip_udp_conns[c])) {
//			return 1;
//		}
//		return 0;
//}
// ...
//		if (!list_created_udp_conn_entry(c)) {
//			list_empty_udp_conn_entry(c);
//		}

static void list_created_udp_conn_entry(char *head, uint8_t c)
{
		if ((uip_ipaddr1(uip_udp_conns[c].ripaddr) == 255 &&
			uip_ipaddr2(uip_udp_conns[c].ripaddr) == 255 &&
			uip_ipaddr3(uip_udp_conns[c].ripaddr) == 255 &&
			uip_ipaddr4(uip_udp_conns[c].ripaddr) == 255
			) || (uip_ipaddr1(uip_udp_conns[c].ripaddr) == 0 &&
			uip_ipaddr2(uip_udp_conns[c].ripaddr) == 0 &&
			uip_ipaddr3(uip_udp_conns[c].ripaddr) == 0 &&
			uip_ipaddr4(uip_udp_conns[c].ripaddr) == 0
			)) {
			if (at_type.role == ROLE_UDP_DCLIENT || at_type.role == ROLE_UDP_SCLIENT)
				atm_print("%s- #---------------- role %u; [%u] (%d/%d) (%d.%d.%d.%d rport %u lport %u) - %s\r\n",
					head, at_type.role, c, c, UIP_UDP_CONNS,
					uip_ipaddr1(uip_udp_conns[c].ripaddr), uip_ipaddr2(uip_udp_conns[c].ripaddr),
					uip_ipaddr3(uip_udp_conns[c].ripaddr), uip_ipaddr4(uip_udp_conns[c].ripaddr),
					HTONS(uip_udp_conns[c].rport), HTONS(uip_udp_conns[c].lport),
					uip_udp_conns[c].appstate.udp_conn_name);
			else
				atm_print("%s-[%u] (%d/%d) (%d.%d.%d.%d rport %u lport %u) - %s\r\n",
					head, c, c, UIP_UDP_CONNS,
					uip_ipaddr1(uip_udp_conns[c].ripaddr), uip_ipaddr2(uip_udp_conns[c].ripaddr),
					uip_ipaddr3(uip_udp_conns[c].ripaddr), uip_ipaddr4(uip_udp_conns[c].ripaddr),
					HTONS(uip_udp_conns[c].rport), HTONS(uip_udp_conns[c].lport),
					uip_udp_conns[c].appstate.udp_conn_name);
		} else {
			if (at_type.role == ROLE_UDP_DCLIENT || at_type.role == ROLE_UDP_SCLIENT)
				atm_print("%s- #---------------- role %u; [%u] (%d/%d) [%d.%d.%d.%d rport %u] lport %u - %s\r\n",
					head, at_type.role, c, c, UIP_UDP_CONNS,
					uip_ipaddr1(uip_udp_conns[c].ripaddr), uip_ipaddr2(uip_udp_conns[c].ripaddr),
					uip_ipaddr3(uip_udp_conns[c].ripaddr), uip_ipaddr4(uip_udp_conns[c].ripaddr),
					HTONS(uip_udp_conns[c].rport), HTONS(uip_udp_conns[c].lport),
					uip_udp_conns[c].appstate.udp_conn_name);
			else
				atm_print("%s-[%u] (%d/%d) [%d.%d.%d.%d rport %u] lport %u - %s\r\n",
					head, c, c, UIP_UDP_CONNS,
					uip_ipaddr1(uip_udp_conns[c].ripaddr), uip_ipaddr2(uip_udp_conns[c].ripaddr),
					uip_ipaddr3(uip_udp_conns[c].ripaddr), uip_ipaddr4(uip_udp_conns[c].ripaddr),
					HTONS(uip_udp_conns[c].rport), HTONS(uip_udp_conns[c].lport),
					uip_udp_conns[c].appstate.udp_conn_name);
		}
}

static void list_empty_udp_conn_entry(char *head, uint8_t c)
{
		atm_print("%s- #---------------- role %u; [%u] (%d/%d) - %s (%d.%d.%d.%d rport %u lport %u)\r\n",
			head, at_type.role, c, c, UIP_UDP_CONNS,
			uip_udp_conns[c].appstate.udp_conn_name,
			uip_ipaddr1(uip_udp_conns[c].ripaddr), uip_ipaddr2(uip_udp_conns[c].ripaddr),
			uip_ipaddr3(uip_udp_conns[c].ripaddr), uip_ipaddr4(uip_udp_conns[c].ripaddr),
			HTONS(uip_udp_conns[c].rport), HTONS(uip_udp_conns[c].lport)
			);
}

void list_udp_conn(char *head)
{
	uint8_t can_once = 1;
	uint8_t c;
	
	for(c = 0; c < UIP_UDP_CONNS; c++) {
		if (/*uip_udp_conns[c].rport == 0 &&*/ uip_udp_conns[c].lport == 0) {
			if (can_once) {
				can_once = 0;
				list_created_udp_conn_entry(head, c); //idle standby uip_udp_connect
			}
			continue; //break;
		}
		if (is_udp_trans_conn(&uip_udp_conns[c]))
			list_created_udp_conn_entry(head, c); //connected active uip_udp_connect
		else
			list_empty_udp_conn_entry(head, c);
	}
}

uint8_t check_udp_conn(char *head)
{
	uint8_t c;
	for(c = 0; c < UIP_UDP_CONNS; c++) {
		if (is_udp_trans_conn(&uip_udp_conns[c]))
			list_created_udp_conn_entry(head, c);
	}
	return get_udp_conn();
}

void prompt_info_uart_to_udp_conn(void)
{
	//role_desc_string
	atm_print("[uart-dev-%s] to %s %d.%d.%d.%d rport %u (udp_connected 0x%02x)\r\n",
		role_desc_string(at_type.role),
		role_config_string(at_type.role),
		uip_ipaddr1(uip_udp_conn->ripaddr), uip_ipaddr2(uip_udp_conn->ripaddr), 
		uip_ipaddr3(uip_udp_conn->ripaddr), uip_ipaddr4(uip_udp_conn->ripaddr), 
		HTONS(uip_udp_conn->rport), udp_connected);
	atm_print("\r\n");
}

void show_role_connections(char *head)
{
	switch (at_type.role) {
		case ROLE_TCP_SERVER:
			atm_print("%s role %u will connected by multiple tcp client(s)\r\n",
				head, at_type.role);
			break;
		case ROLE_TCP_DCLIENT:
		case ROLE_TCP_SCLIENT:
			atm_print("%s role %u will connect to only 1 tcp server\r\n",
				head, at_type.role);
			break;
		case ROLE_UDP_SERVER:
			atm_print("%s role %u is listening, will connected by multiple udp client(s)\r\n",
				head, at_type.role);
			break;
		case ROLE_UDP_DCLIENT:
		case ROLE_UDP_SCLIENT:
			atm_print("%s role %u trans mode ready, will connect to only 1 udp server\r\n",
				head, at_type.role);
			break;
	}
}

/*
 * udp_uart_appcall(): process UDP packet for UART.
 */

/* 同 count_tcp_uart_tx_conn()，但排除 self 這一條。
 * 專供 tcp_bridge_appcall() 的斷線分支判斷「是否還有其他透傳連線」。
 *
 * 為何必須排除自己：FIN 流程的 uip_close() 只設 uip_flags，本連線在這個
 * appcall 內仍是 UIP_ESTABLISHED（要回到 uip.c 的 appsend 才轉 FIN_WAIT_1），
 * 用 count_tcp_uart_tx_conn() 會把自己算進去而永遠 != 0，切不回 AT 模式。
 * RST 流程下自己已被寫成 UIP_CLOSED，跳過自己是 no-op —— 故兩條路徑共用。 */
uint8_t count_tcp_uart_tx_conn_except(const struct uip_conn *self)
{
	uint8_t c, n = 0;
	for(c = 0; c < UIP_CONNS; c++){
		if (&uip_conns[c] == self)
			continue;
		if (tcp_bridge_conn_match(&uip_conns[c]))
			n++;
	}
	return n;
}

uint8_t get_tcp_close_pending_conn(void)
{
	uint8_t c;
	int cnt = 0;

	for (c = 0; c < UIP_CONNS; c++) {
		struct uip_conn *conn = &uip_conns[c];
		struct bridge_conn_state *ka = &conn->appstate.bridge;
		if (ka->newdata_cp) {
			cnt++;
		}
	}
	return cnt;
}

uint8_t get_tcp_conn_established(void)
{
	uint8_t c, n = 0;
	for(c = 0; c < UIP_CONNS; c++){
		if (uip_conns[c].tcpstateflags == UIP_ESTABLISHED)
			n++;
	}
	return n;
}
uint8_t get_tcp_conn(void)
{
	return get_tcp_conn_established();
#if 0
	uint8_t c, n = 0;
	for(c = 0; c < UIP_CONNS; c++){
		if (uip_conns[c].tcpstateflags != UIP_CLOSED) //if (uip_conns[c].lport)
			n++;
	}
	return n;
#endif
}
uint8_t check_tcp_conn(char *head)
{
	uint8_t c;
	for(c = 0; c < UIP_CONNS; c++){
		if (uip_conns[c].tcpstateflags != UIP_CLOSED) { //if (uip_conns[c].lport)
			atm_print("%s:check.tcp_conn[%u] %d:%d:%d:%d rport %u lport %u (%d/%d)\r\n", head, c, 
				uip_ipaddr1(uip_conns[c].ripaddr), uip_ipaddr2(uip_conns[c].ripaddr),
				uip_ipaddr3(uip_conns[c].ripaddr), uip_ipaddr4(uip_conns[c].ripaddr), 
				HTONS(uip_conns[c].rport), HTONS(uip_conns[c].lport),
				c, UIP_CONNS);
			#if 1
			udp_print("%s:check.tcp_conn[%u] %d:%d:%d:%d rport %u lport %u (%d/%d)\r\n", head, c, 
				uip_ipaddr1(uip_conns[c].ripaddr), uip_ipaddr2(uip_conns[c].ripaddr),
				uip_ipaddr3(uip_conns[c].ripaddr), uip_ipaddr4(uip_conns[c].ripaddr), 
				HTONS(uip_conns[c].rport), HTONS(uip_conns[c].lport),
				c, UIP_CONNS);
			#endif
		}
	}
	return get_tcp_conn();
}

void delete_udp_r_conn(uint16_t rport)
{
	uint8_t c;
	udp_print("udp.del rport %u all\r\n", rport);
	for(c = 0; c < UIP_UDP_CONNS; c++){
		if ((HTONS(uip_udp_conns[c].rport) == rport)){
			uip_udp_conns[c].lport = 0;
			uip_udp_conns[c].rport = 0;
		}
	}
}

void delete_udp_conn(uint16_t lport, uint16_t rport)
{
	uint8_t c;
	for(c = 0; c < UIP_UDP_CONNS; c++){
		if(((lport == 0) && (rport== 0)) ||
		   ((HTONS(uip_udp_conns[c].lport) == lport) && (HTONS(uip_udp_conns[c].rport) == rport))){
		   
			if (uip_ipaddr_cmp(uip_udp_conns[c].ripaddr, udp_command_chat.ip_addr) &&
				uip_udp_conns[c].lport == HTONS(udp_command_chat.lport) &&
				uip_udp_conns[c].rport == HTONS(udp_command_chat.rport))
				continue;
			if (uip_ipaddr_cmp(uip_udp_conns[c].ripaddr, udp_print_config.ip_addr) &&
				uip_udp_conns[c].lport == HTONS(udp_print_config.lport) &&
				uip_udp_conns[c].rport == HTONS(udp_print_config.rport))
				continue;
			if (uip_ipaddr_cmp(uip_udp_conns[c].ripaddr, all_ones_addr) &&
				/*uip_udp_conns[c].rport == 0 && */ /* NOT: uip_udp_conn[c] */
				uip_udp_conns[c].lport == HTONS(at_type.u_lport))
				continue;
			
			if (uip_udp_conns[c].lport == 0 && uip_udp_conns[c].rport == 0)
				continue;
		   
			udp_print("del.upd_conn[%u] rport %u lport %u\r\n", c, HTONS(uip_udp_conns[c].rport), HTONS(uip_udp_conns[c].lport));
			
			/* clear the peerx[] table, first.
			 */
			/* clear the uip_udp_conns[] table, first.
			 */
//#if ROLE3_UDP_LOG || ROLE4_UDP_LOG || ROLE5_UDP_LOG || 1
#if 1
if (at_type.role == 5) 
	; /* role 5,
	 * already tested and no need anymore!
	 */
else {
	atm_print("delete _uip_udp_conns[%u](%d/%d)param(%u,%u) (%d.%d.%d.%d rport %u lport %u)\r\n",
		c, c, UIP_UDP_CONNS, lport, rport,
		uip_ipaddr1(uip_udp_conns[c].ripaddr), uip_ipaddr2(uip_udp_conns[c].ripaddr),
		uip_ipaddr3(uip_udp_conns[c].ripaddr), uip_ipaddr4(uip_udp_conns[c].ripaddr),
		HTONS(uip_udp_conns[c].rport), HTONS(uip_udp_conns[c].lport));
//	atm_print("      - %s\r\n",
//		uip_udp_conns[c].appstate.udp_conn_name);
}
#endif
//#endif
			udp_server_current_peer_clear(&uip_udp_conns[c]);
			udp_quit_current_clear(&uip_udp_conns[c]); //more further, instead above //xx
			uip_udp_conns[c].lport = 0; //already in above
			uip_udp_conns[c].rport = 0;
			
			if ((lport == 0) && (rport== 0)) {
				//udp_print("udp del all %u of %u\r\n", ++d, n);
				continue;
			} else {
				//udp_print("udp del %u of %u\r\n", ++d, n);
				break;
			}
		}
	}
}
#endif

//void _bridge_init(void)
//{
//		switch(at_type.role)
//		{
//			case 0:
//				_atcmd_tcpip_tcplport();
//			break;
//			case 2:
//				_atcmd_tcpip_tcpconn();
//			break;
//			case 3:
//				_atcmd_tcpip_udplport();
//			break;
//			case 5:
//				_atcmd_tcpip_udpconn(ROLE_UDP_SCLIENT); //5
//			break;			
//			default:
//			break;
//		}
//}
/*---------------------------------------------------------------------------*/

#include "uip_buf_access.h"

//#define UDP_SERVER_PORT  6000 //= at_type.u_lport
#define MAX_CLIENTS      10 //6

/* ----------------------------------------------------------------------
 * 每個 client 的狀態
 * 這是應用層自己管理的 peer 表，不是 uIP 內部機制
 * ---------------------------------------------------------------------- */
struct udp_peer {
	u8_t used;
	uip_ipaddr_t ip;
	u16_t port;
	struct uip_udp_conn *conn;
};

static struct uip_udp_conn *udp_server_conn;   /* listen connection */
static struct udp_peer peers[MAX_CLIENTS];      /* 多個 client 的資訊表 */

extern uint16_t u_txlen;

/* Init clears
 */
void udp_server_init_peer(void)
{
	int i;
	for(i = 0; i < MAX_CLIENTS; ++i) {
		peers[i].used = 0;
		peers[i].conn = NULL;
	}
}

/* Running clear
 */
void udp_server_current_peer_clear(struct uip_udp_conn *udp_conn)
{
	int i;
	for(i = 0; i < MAX_CLIENTS; ++i) {
		if (uip_ipaddr_cmp(udp_conn->ripaddr, peers[i].conn->ripaddr)  &&
			udp_conn->rport == peers[i].conn->rport &&
			udp_conn->lport == peers[i].conn->lport) {
			peers[i].used = 0;
			peers[i].conn = NULL;
			/* extra */
			memcpy(peers[i].ip, all_zeroes_addr, sizeof(uip_ipaddr_t));
			peers[i].port = 0;
		}
	}
}

void list_peers(char *head)
{
	uint8_t c, unused_c = 0;;
	for(c = 0; c < MAX_CLIENTS; c++) {
		if (peers[c].conn) {
			atm_print("%s-peers[%u](used %d, lport %u)\r\n", head, c, peers[c].used, HTONS(peers[c].conn->lport));
			atm_print("%s-peers[%u] used %d, %d.%d.%d.%d peer port %u (%u/%u) - %s\r\n", head, c, peers[c].used,
					uip_ipaddr1(peers[c].ip), uip_ipaddr2(peers[c].ip),
					uip_ipaddr3(peers[c].ip), uip_ipaddr4(peers[c].ip),
					HTONS(peers[c].port),
					c, MAX_CLIENTS, peers[c].conn->appstate.udp_conn_name);
		} else {
			if (unused_c == 0) {
				unused_c++;
				atm_print("%s-peers[%u] used %d, %d.%d.%d.%d peer port %u (%u/%u) - conn= NULL\r\n", head, c, peers[c].used,
					uip_ipaddr1(peers[c].ip), uip_ipaddr2(peers[c].ip),
					uip_ipaddr3(peers[c].ip), uip_ipaddr4(peers[c].ip),
					HTONS(peers[c].port),
					c, MAX_CLIENTS
					//.
					);
			}
		}
	}
}


void list_all_peers(char *head)
{
	uint8_t c;
	for(c = 0; c < MAX_CLIENTS; c++) {
		if (at_type.role == ROLE_UDP_SERVER)
			atm_print("%s- #---------------- role %u; peers[%u] used %d (%u/%u) - %s\r\n",
				head, at_type.role, c, peers[c].used,
				c, MAX_CLIENTS, 
				peers[c].conn ? peers[c].conn->appstate.udp_conn_name : "NULL");
		else
			atm_print("%s-peers[%u] used %d (%u/%u) - %s\r\n",
				head, c, peers[c].used,
				c, MAX_CLIENTS, 
				peers[c].conn ? peers[c].conn->appstate.udp_conn_name : "NULL");
	}
}

uint8_t get_udp_peers_conn(void)
{
	uint8_t c, n = 0;
	for(c = 0; c < MAX_CLIENTS; c++) {
		 if (peers[c].used)
			n++;
	}
	return n;
}

/* ----------------------------------------------------------------------
 * UDP server 初始化
 *
 * 重點：
 *   1) udp_server_listening() = _uip_udp_new({255, 255, 255, 255)}, 0)
 *      -> 接受任何遠端 IP / 遠端 port
 *      -> 這是 listen 型態
 *
 *   2) uip_udp_bind(udp_server_conn, HTONS(UDP_SERVER_PORT))
 *      -> 把本地 port 設成 6000
 *
 * 這就是 uIP 在收到 UDP 封包時會拿來 match 的 lport。
 * ---------------------------------------------------------------------- */
void udp_server_init(void)
{
	/* disconnect all, when udp-server, this can instead the very begin's _udp_init()
	 * which called by EthernetInit_Start() and init all include udp_echo lport '7', udp_print rport '1000'
	 */
#if 1
	delete_udp_conn(0, 0);
#endif
	/* prepare the peerx[] */
	udp_server_init_peer();

	udp_server_conn = udp_server_listening(HTONS(at_type.u_lport));
	if (udp_server_conn)
		welcome_page(); //atcmd_tcpip_role3_udplport_welcome_page();
}

/* ----------------------------------------------------------------------
 * 根據 client 的 IP + port 取得/新增專用 peer connection
 *
 * 這裡的設計是：
 *   - listener 接收所有傳入
 *   - 一但判斷出來源 client，就建立一個專用 peer conn
 *   - 之後就用這個 conn 回覆該 client
 *
 * 這是 "一個 UDP server 接多個 client" 的常見手法。
 * ---------------------------------------------------------------------- */
struct uip_udp_conn *
udp_get_or_create_peer(uip_ipaddr_t *peer_ip, u16_t peer_port)
{
	int i;

	/* 先找是否已有同一個 client */
	for (i = 0; i < MAX_CLIENTS; ++i) {
		if (peers[i].used &&
			uip_ipaddr_cmp(&peers[i].ip, peer_ip) &&
			peers[i].port == peer_port) {
			//.atm_print("uip udp new: get_or_create_peer() exist found\r\n");
			return peers[i].conn;
		}
	}

	/* 沒有就新建一個 peer connection */
	for(i = 0; i < MAX_CLIENTS; ++i) {
		if(!peers[i].used) {
			struct uip_udp_conn *c;

			c = udp_server_listen_peer(peer_ip, peer_port);
			if(c != NULL) {
				peers[i].used = 1;
				uip_ipaddr_copy(&peers[i].ip, peer_ip);
				peers[i].port = peer_port;
				peers[i].conn = c;
				return c;
			}
		}
	}
	return NULL;
}

void
udp_server_ripaddr_255_appcall(void)
{
	//if ((at_type.role == 3) || (at_type.role != 3)) //as comment
	//if(uip_newdata()) { //already

		#if 1
		//[newdata means a eth packet come-in, we prepare the peers[] for tx eth(s) later.]
		//(Ethier previous-here(uip.c) or) later here(app_call.c)...
		if (udp_get_or_create_peer((uip_ipaddr_t *) UDPBUF->srcipaddr, UDPBUF->srcport)) {
			#if ROLE3_UDP_LOG
			list_peers("later");
			//.atm_print("later check udp_connected (%x)\r\n", udp_connected);
			//.prompt_info_uart_to_udp_conn();
			#endif
		}
		#endif
		
		//(eth.in)
		/* udp-server (eth.in)
		 */
		u_txlen = uip_len;
		if(u_txlen > 0){
			uart_tx(UIP_PROTO_UDP);
			u_txlen = 0;
		}
		hook_u_writeuart2('\r'); //.atm_tx(" [;]\r\n");
		hook_u_writeuart2('\n');

		//return;
	//}
}

/* ----------------------------------------------------------------------
 * UDP callback
 *
 * 一旦 uIP 在 [uip/uip.c](uip/uip.c#L1128-L1137) 中匹配到某個 conn，
 * 就會呼叫這個函數。
 *
 * 這裡會處理：
 *   - 新資料是否到達
 *   - 哪個 client 送來 packet
 *   - 是否建立/重用 peer conn
 *   - 回覆該 client
 * ---------------------------------------------------------------------- */
//void
//udp_server_appcall(void)
//{
//  if(!uip_newdata()) {
//	return;
//  }

//list_peers("create_peer.e");
//list_udp_conn("create_peer.e");

//	list_udp_conn("[udp srv newdata]");

//	//[Frank recommand! UDP data mode, instead of UDP ok.]
//	recv_cmd_auto_disconnect(UIP_PROTO_TCP); //JJ?TCP, ok instead of UDP in this x_disconnect() ok
//	//if (quict_ok) return;

//	u_txlen = uip_len;
//	if(u_txlen > 0){
//		uart_tx(UIP_PROTO_UDP);
//		u_txlen = 0;
//	}
//}
