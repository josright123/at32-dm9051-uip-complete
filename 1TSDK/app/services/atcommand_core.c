

/* Includes ------------------------------------------------------------------------------------------------*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef __CC_ARM
extern int strcasecmp(const char *s1, const char *s2);
#endif

#include "uip.h"
#include "uip-split.h"
#include "clock.h"

#include "developer_conf.h"
#include "trans_level.h" //#include "at_opts.h" #include "connopts.h""
#include "atcommand.h"
#include "etherbridge.h"
#include "uip_keepalive.h"
#include "dataflash.h"
#include "dataflashdrv.h"

static const uip_ipaddr_t all_zeroes_addr = {0x0000,0x0000};
//static const uip_ipaddr_t all_ones_addr = {0xffff,0xffff};

struct at_funcation at_type;
struct eeprom_funcation eeprom_type;
struct udpbc_state mudpcs;

char at_tmpstr[AT_TMPSTR_LEN];
uint8_t atcmd_flag = ATCMD_FLAG_NO_DATA;
char g_u8RecData[RecData_Size];
uint8_t tcp_connected = FALSE;
uint8_t udp_connected = UPDATE_UDP_NULL;
uint8_t tcp_connecting = FALSE;
uint8_t tcp_connected_closed = FALSE;
//uint8_t trans_connected = UPDATE_DMP_NULL;;
volatile unsigned int gt_u32comRbytes = 0;

#ifdef ATCMD_UART_RX_DOUB_BUF
char g_u8RecData1[RecData_Size];
volatile unsigned int g_u32comRbytes1 = 0;
#endif //ATCMD_UART_RX_DOUB_BUF

volatile uint8_t g_atcmd_pending_reset = FALSE;
static volatile clock_time_t g_atcmd_pending_start_tick = 0;

/**
 * atcmd_restore(): Setup default value to DataFlash
 * AT command: RESTORE
 */

void atcmd_restore(void)
{
	static const struct at_funcation _at_type = 
	{
		.dhcpc_mode = FALSE,
		.role = ROLE_TCP_SERVER, //DEF_CONNECT_ROLE, //ROLE_TCP_SERVER,
		.hostip = NET_IP_ADDR_DEF, //{((DEF_HOSTIP1) | ((DEF_HOSTIP2) << 8)), ((DEF_HOSTIP3) | ((DEF_HOSTIP4) << 8))},
		.hostmask = NET_MASK_ADDR_DEF, //{((DEF_HOSTNS1) | ((DEF_HOSTNS2) << 8)), ((DEF_HOSTNS3) | ((DEF_HOSTNS4) << 8))},
		.hostgw = NET_GW_ADDR_DEF, //{((DEF_HOSTGW1) | ((DEF_HOSTGW2) << 8)), ((DEF_HOSTGW3) | ((DEF_HOSTGW4) << 8))},
		.t_lport = DEF_TCP_LISTEN_PORT, //TCP_L_PORT, //DEF_PORTNUM,
		.tcp_raddr = DEF_TCP_RADDRMH1, //{((DEF_HOSTIP1) | ((DEF_HOSTIP2) << 8)), ((DEF_HOSTIP3) | ((DEF_HOSTIP4) << 8))},
		.tcp_rport = DEF_TCP_REMOTE_PORT, //DEF_PORTNUM,
		.u_lport = DEF_UDP_LISTEN_PORT, //UDP_L_PORT, //DEF_PORTNUM,
		.udp_raddr = DEF_UDP_RADDRMH1, //{((DEF_HOSTIP1) | ((DEF_HOSTIP2) << 8)), ((DEF_HOSTIP3) | ((DEF_HOSTIP4) << 8))},
		.udp_rport = DEF_UDP_REMOTE_PORT, //DEF_PORTNUM,
		.dns_mode = FALSE,
		.dns_saddr = {(0) | (0 << 8), (0) | (0 << 8)},
		.dns_srvname[0] = ' ', //(' ', 0,), //NULL,
		.dns_srvname[1] = 0, 
		.dns_srvpath[0] = ' ', //(' ', 0,), //NULL,
		.dns_srvpath[1] = 0, 
		.dns_srvport = 80, //67, //80, //67 recommed //80 good demo explain
		.keepalive_mode = FALSE,
			/* keepalive 預設參數（單位：秒）：idle 15s 起測、每 3s 補發、3 次無回應判死 */
			.keepalive_no_data_period = KEEPALIVE_WORK_NO_DATA_PERIOD, //或 15 //或 100秒
			.keepalive_send_period = 3,
			.keepalive_send_count = 3,
		.baudrate = DEF_BAUDRATE,
		.wordlen = DEF_WORDLEN,
		.parity = DEF_PARITY,
		.stop = DEF_STOP,
		.trans_len = 0,
		.rst_count = 0
	};

	static struct eeprom_funcation _eeprom_type = 
	{
		.macaddr = ATCMD_MAC_UNSET_BYTES,
			// NET_MAC_ADDR,
			// {emacETHADDR0, emacETHADDR1, emacETHADDR2, emacETHADDR3,emacETHADDR4, emacETHADDR5},
		.autoload = 0x1401,
		.vid = 0x0A46,
		.pid = 0x9051,
		.pincontrol = 0xFFFF,
		.wakeupcontrol2 = 0x0180,
		.control3 = 0,
		//.ee_lastport = 0,
	};

	at_type = _at_type;
	eeprom_type = _eeprom_type;

	atcmd_resp_cmd("\r\n");
	sprintf(at_tmpstr, "%s remote server= %d.%d.%d.%d:%d", "ATCMD_Restore",
						at_type.tcp_raddr[0] & 0xff, at_type.tcp_raddr[0] >> 8, 
						at_type.tcp_raddr[1] & 0xff, at_type.tcp_raddr[1] >> 8,
						at_type.tcp_rport);
	atcmd_resp_cmd(at_tmpstr);

	//=Write_AT_DataFlash();	//restore
		Copy_AT_Type_to_Show();
		event_write_active_data(); //Write_AT_Show_DataFlash

	/* 20240603 add */
	uip_sethostaddr(at_type.hostip);
	uip_setnetmask(at_type.hostmask);	
	uip_setdraddr(at_type.hostgw);
}

void tcp_quit_ok_clear(int proc, struct uip_conn *conn)
{
	uint8_t c;
	for (c = 0; c < UIP_CONNS; c++) {
		if (conn == &uip_conns[c]) {
			if (conn->tcpstateflags != UIP_CLOSED ||
			    conn->lport != 0 || conn->rport != 0) {
#if 0
				atm_print("[TCP DISCONNECT lport=%u][APP-CLEAR] slot=%u state=0x%02x "
					"rport=%u/ip=%u.%u.%u.%u "
					"(rport/ip retained)\r\n",
					HTONS(conn->lport), c, conn->tcpstateflags,
					HTONS(conn->rport),
					uip_ipaddr1(conn->ripaddr),
					uip_ipaddr2(conn->ripaddr),
					uip_ipaddr3(conn->ripaddr),
					uip_ipaddr4(conn->ripaddr));
#endif
#if 1
sprintf(at_tmpstr, "[TCP DISCONNECT rport=%u] c=%u lport=%u state=0x%02x "
					"/ip=%u.%u.%u.%u",
					HTONS(conn->rport), c, HTONS(conn->lport), conn->tcpstateflags,
					uip_ipaddr1(conn->ripaddr),
					uip_ipaddr2(conn->ripaddr),
					uip_ipaddr3(conn->ripaddr),
					uip_ipaddr4(conn->ripaddr));
//.atcmd_resp_cmd(at_tmpstr);
udp_print("%s\r\n", at_tmpstr);
#endif
			}
			break;
		}
	}
	conn->lport = 0;
	conn->tcpstateflags = UIP_CLOSED;
	uip_debug_tcp_connections("APP-CLEAR");
	if (proc) { // NOT still has caller call with 'proc' TRUE
		atcmd_role_status_and_conn_count("q", UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG); //done here!
	}
}

void udp_quit_current_clear(struct uip_udp_conn *udp_conn)
{
	memcpy(udp_conn->ripaddr, all_zeroes_addr, sizeof(uip_ipaddr_t));
	udp_conn->lport = 0;
	udp_conn->appstate.udp_conn_name = udp_udpconn_name[9]; //"-empty.";
	udp_conn->appstate.udpapp.bridge.to_show_udp_new = 0;
}

void tcp_init(uint8_t show)
{
	int c;
//	if (show)
//		atm_print(" #---------------- role %u; tcp_init() conn->lport = 0; * %d ---\r\n", at_type.role, UIP_CONNS);
	for(c = 0; c < UIP_CONNS; ++c) {
		tcp_quit_ok_clear(0, &uip_conns[c]);
	}
}

void udp_init(uint8_t show)
{
	int c;
	if (show)
		atm_print(" #---------------- role %u; udp_init() udp_conn->lport = 0; * %d ---\r\n", at_type.role, UIP_UDP_CONNS);
	for(c = 0; c < UIP_UDP_CONNS; ++c) {
		udp_quit_current_clear(&uip_udp_conns[c]);
	}
}

void tcp_still_init(uint8_t show)
{
	int c;
	if (show) {
		for(c = 0; c < UIP_CONNS; ++c) {
			if (at_type.role == ROLE_TCP_SERVER) {
				if (uip_conns[c].tcpstateflags != UIP_CLOSED) { //(uip_conns[c].lport)
					#if ROLE0_TCP_LOG
					/* [CNNT][DBG-ENTRY] 每次進入 appcall 都會輸出狀態資訊 */
					struct bridge_conn_state *ka = (struct bridge_conn_state *)&(uip_conns[c].appstate.bridge);
					atm_print("[CNNT][DBG-TCP] appcall ENTER conn=%p state=%s(0x%02x) uip_flags=0x%02x close_pend=%u\r\n",
						&uip_conns[c],
						Name_of_TCP_state(&uip_conns[c]),
//						(uip_conns[c].tcpstateflags == UIP_CLOSED) ? "CLOSED" :
//						(uip_conns[c].tcpstateflags == UIP_SYN_RCVD) ? "SYN_RCVD" :
//						(uip_conns[c].tcpstateflags == UIP_SYN_SENT) ? "SYN_SENT" :
//						(uip_conns[c].tcpstateflags == UIP_ESTABLISHED) ? "ESTABLISHED" :
//						(uip_conns[c].tcpstateflags == UIP_FIN_WAIT_1) ? "FIN_WAIT_1" :
//						(uip_conns[c].tcpstateflags == UIP_FIN_WAIT_2) ? "FIN_WAIT_2" :
//						(uip_conns[c].tcpstateflags == UIP_CLOSING) ? "CLOSING" :
//						(uip_conns[c].tcpstateflags == UIP_TIME_WAIT) ? "TIME_WAIT" :
//						(uip_conns[c].tcpstateflags == UIP_LAST_ACK) ? "LAST_ACK" : "UNKNOWN",
						uip_conns[c].tcpstateflags, uip_flags, ka->close_pending);

					atm_print(" #---------------- role %u; tcp_connected() conn[%d]->rport = %u; alive ---\r\n",
						at_type.role, c, HTONS(uip_conns[c].rport));
					#endif
				}
			} else {
				if (uip_conns[c].tcpstateflags != UIP_CLOSED) //(uip_conns[c].lport)
					atm_print(" #---------------- role %u; tcp_connected() conn[%d]->lport = %u; alive ---\r\n",
						at_type.role, c, HTONS(uip_conns[c].lport));
			}
		} //for
	} //show
}

static const char *live_buf[2] = {
	"alive",
	"empty",
};
static uint8_t tcp_live_id(uint8_t flag)
{
	return flag != UIP_CLOSED ? 0 : 1;
}

void list_tcp_still_init(char *head)
{
	uint8_t c;
	uip_debug_tcp_connections("AT-list-tcp");
	if (at_type.role == ROLE_TCP_SERVER) {
		for(c = 0; c < UIP_CONNS; c++) {
			/* [CNNT][DBG-ENTRY] 每次進入 appcall 都會輸出狀態資訊 */
//			struct bridge_conn_state *ka = (struct bridge_conn_state *)&(uip_conns[c].appstate.bridge);
//			atm_print("%s-[CNNT][DBG-TCP] appcall ENTER conn=%p state=%s(0x%02x) uip_flags=0x%02x close_pend=%u\r\n",
//				head, &uip_conns[c],
//				Name_of_TCP_state(&uip_conns[c]),
//				uip_conns[c].tcpstateflags, uip_flags, ka->close_pending);

			atm_print("%s- #---------------- role %u; conn[%d] (%u/%u) rport = %u; state=%s(0x%02x); %s ---\r\n",
				head, at_type.role, c, c, UIP_CONNS, HTONS(uip_conns[c].rport), Name_of_TCP_state(&uip_conns[c]),
				uip_conns[c].tcpstateflags, live_buf[tcp_live_id(uip_conns[c].tcpstateflags)]);
			#if 1
			udp_print("%s- #---------------- role %u; conn[%d] (%u/%u) rport = %u; state=%s(0x%02x); %s ---\r\n",
				head, at_type.role, c, c, UIP_CONNS, HTONS(uip_conns[c].rport), Name_of_TCP_state(&uip_conns[c]),
					uip_conns[c].tcpstateflags, live_buf[tcp_live_id(uip_conns[c].tcpstateflags)]);
			#endif
//				(uip_conns[c].tcpstateflags == UIP_CLOSED) ? "CLOSED" :
//				(uip_conns[c].tcpstateflags == UIP_SYN_RCVD) ? "SYN_RCVD" :
//				(uip_conns[c].tcpstateflags == UIP_SYN_SENT) ? "SYN_SENT" :
//				(uip_conns[c].tcpstateflags == UIP_ESTABLISHED) ? "ESTABLISHED" :
//				(uip_conns[c].tcpstateflags == UIP_FIN_WAIT_1) ? "FIN_WAIT_1" :
//				(uip_conns[c].tcpstateflags == UIP_FIN_WAIT_2) ? "FIN_WAIT_2" :
//				(uip_conns[c].tcpstateflags == UIP_CLOSING) ? "CLOSING" :
//				(uip_conns[c].tcpstateflags == UIP_TIME_WAIT) ? "TIME_WAIT" :
//				(uip_conns[c].tcpstateflags == UIP_LAST_ACK) ? "LAST_ACK" : "UNKNOWN",
		} //for
	} else if (at_type.role == ROLE_TCP_DCLIENT || at_type.role == ROLE_TCP_SCLIENT) {
		c = 0;
		atm_print("%s- #---------------- role %u; conn[%d] (%u/%u) rport = %u; state=%s(0x%02x); %s ---\r\n",
				head, at_type.role, c, c, UIP_CONNS, HTONS(uip_conns[c].rport), Name_of_TCP_state(&uip_conns[c]),
				uip_conns[c].tcpstateflags, live_buf[tcp_live_id(uip_conns[c].tcpstateflags)]);
	} else {
		//If role of udp way
		c = 0;
		atm_print("%s- # conn[%d] (%u/%u) lport = %u; state=%s(0x%02x); %s ---\r\n",
				head, c, c, UIP_CONNS, HTONS(uip_conns[c].lport), Name_of_TCP_state(&uip_conns[c]),
				uip_conns[c].tcpstateflags, live_buf[tcp_live_id(uip_conns[c].tcpstateflags)]);
	}
}

void atcmd_request_reset(void)
{
	/* Deferred reset: avoid resetting in the parser context while RX/network paths are active. */
	g_atcmd_pending_start_tick = clock_time();
	g_atcmd_pending_reset = TRUE;
	atcmd_resp_rst(); //display the log with "system restart" message
	atcmd_resp_cmd(" "); //atcmd_resp_cmd("RST");
}

static clock_time_t atcmd_reset_calculated_ticks(void)
{
	clock_time_t ticks;

	ticks = (clock_time_t)(((uint32_t)CLOCK_SECOND * ATCMD_RESET_DELAY_MS + 999U) / 1000U);
	if (ticks < 1)
	{
		ticks = 1;
	}
	return ticks;
}

void atcmd_handle_deferred_reset(void)
{
	clock_time_t now;
	clock_time_t elapsed;

	if (g_atcmd_pending_reset)
	{
		now = clock_time();
		elapsed = (clock_time_t)(now - g_atcmd_pending_start_tick);
		if (elapsed < atcmd_reset_calculated_ticks())
		{
			return;
		}
		g_atcmd_pending_reset = FALSE;
		hal_atcmd_rst();
	}
}

void at_cmdProcess(void)
{
	if (on_trans_out_mode() && (g_net_state == NET_STATE_READY) /*eth_netif_linkup*/ )
	{
		/*** UART trans data input ***/
		//atm_print(".trans_out_mode\r\n");
	} else {
		/* Setting AT Command */
		if (atcmd_flag & ATCMD_FLAG_ATCMD_DATA) {

			#if ATCMD_DBG_LOG
			display_str_state(1, g_u8RecData, U2ETH_BANNER); //APP_BANNER
			#endif

			at_process_command_string(g_u8RecData); //(tmpstr);

			#if ATCMD_DBG_LOG
			display_str_end(U2ETH_BANNER); //APP_BANNER, if print as display_str_state(), so before 'clear_trans_uart_pending()'
			#endif

			if (atcmd_flag & ATCMD_FLAG_ATCMD_DATA) {
				clear_trans_uart_pending();
			}
		}
	}
}

#ifdef HTTP_SERVER_SUPPORT
uint8_t eth_rcv_strtok_process(char *buf, char *tmp[])
{
	uint8_t n = 0; //uint8_t i;
	/* 無 query string（例如 /ipconfigen.shtml 的 Cancel 直接重新載入頁面）時，
	   呼叫端的 strtok(NULL,"?") 會回傳 NULL。此處先擋掉，避免對 NULL 做
	   strlen()/strtok() 造成 NULL 解參考（在 MH2203 上剛好不 fault，但仍是 UB，
	   且會在 debug log 印出亂碼）。 */
	if (buf == NULL) {
		return 0;
	}
#ifdef TL_PAGE_NOT_PARSE_DBG
	uint8_t slen = strlen(buf);
	udp_print("toklen %u", slen);
	for (i= 0; buf[i] && (i < slen); i++) {
		if (!(i%80))
			udp_print("\r\n");
		udp_print("%c", buf[i]);
	}
	udp_print("\r\n");
#endif
	for(tmp[n] = strtok(buf, "&"); tmp[n] != NULL; tmp[n] = strtok(NULL, "&")) {
		n++;
	}
#ifdef TL_PAGE_NOT_PARSE_DBG
	if (n) {
		//udp_print("Parsing: end as (%s)\r\n", tmp[n-1]);
		for (i= 0; i < n; i++)
			udp_print("- tmp[%d]= %s\r\n", i, tmp[i]);
		udp_print("Hit: (%s)\r\n", tmp[n-1]);
	}
#endif
	return n;
}

//void eth_rcv_strtok_report(uint8_t n)
//{
//	if (n) {
//		udp_print("0 rcv_atcmd_process() %u param value\r\n", n); //xxx.shtml
//	}
//}

/* 
 * In below:
 *  parse to at_show/_eeprom_show is better,
 *  keep at_type no-touch on write(/except restore)..
 */

static boolean param32_strtok_atoi(char *buf, char *param_name, uint32_t *pu32data)
{
	if(!strcasecmp(buf, param_name)) {
		buf = strtok(NULL, "=");
		*pu32data= atoi(buf);
		return TRUE;
	}
	return FALSE;
}

static char *elimite_head(char *buf)
{
#ifdef TL_PAGE_NOT_PARSE_DBG
	udp_print("elm.s %s\r\n", buf);
#endif
	while (*buf== '+')
		buf++;
#ifdef TL_PAGE_NOT_PARSE_DBG
	udp_print("elm.e %s\r\n", buf);
#endif
	return buf;
}

uint8_t srvname_valid_ok(char *buf) {
	int n = strlen(buf);
	do {
		if (!srvname_char(*buf++))
			return 0;
	} while (*buf && --n);
	return 1;
}

void eth_rcv_atcmd_to_at_show_process(uint8_t n, char *tmp[])
{
		uint8_t j;
		char *buf = "void";
		/* 
		 * In below:
		 *  parse to at_show/_eeprom_show is better,
		 *  keep at_type no-touch on write(/except restore)..
		 */
		for(j = 0; j < n; j++)
		{
			uint32_t u32data;
			buf = strtok(tmp[j], "=");
			if (param32_strtok_atoi(buf, "tnmode", &u32data)) {
				at_show.role = u32data; //[.webpage, only 0/2/3/5]
			}
			else if(param32_strtok_atoi(buf, "staticip", &u32data)){ //oppsite value!
				at_show.dhcpc_mode = (u32data == 1) ? 1 : 0;
			}else if(param32_strtok_atoi(buf, "sip1", &u32data)){
				at_show.hostip[0] = u32data;
			}else if(param32_strtok_atoi(buf, "sip2", &u32data)){
				at_show.hostip[0] |= (u32data << 8);
			}else if(param32_strtok_atoi(buf, "sip3", &u32data)){
				at_show.hostip[1] = u32data;
			}else if(param32_strtok_atoi(buf, "sip4", &u32data)){
				at_show.hostip[1] |= (u32data << 8);
			}
			else if(param32_strtok_atoi(buf, "mip1", &u32data)){
				at_show.hostmask[0] = u32data;
			}else if(param32_strtok_atoi(buf, "mip2", &u32data)){
				at_show.hostmask[0] |= (u32data << 8);
			}else if(param32_strtok_atoi(buf, "mip3", &u32data)){
				at_show.hostmask[1] = u32data;
			}else if(param32_strtok_atoi(buf, "mip4", &u32data)){
				at_show.hostmask[1] |= (u32data << 8);
			}
			else if(param32_strtok_atoi(buf, "gip1", &u32data)){
				at_show.hostgw[0] = u32data;
			}else if(param32_strtok_atoi(buf, "gip2", &u32data)){
				at_show.hostgw[0] |= (u32data << 8);
			}else if(param32_strtok_atoi(buf, "gip3", &u32data)){
				at_show.hostgw[1] = u32data;
			}else if(param32_strtok_atoi(buf, "gip4", &u32data)){
				at_show.hostgw[1] |= (u32data << 8);
			}else if(param32_strtok_atoi(buf, "tlp", &u32data)){
				if (u32data) {
					if(at_show.role == 0)
						at_show.t_lport = u32data;
					else if(at_show.role == 3)
						at_show.u_lport = u32data;
				}
			}
			else if(param32_strtok_atoi(buf, "trip1", &u32data)){
				if((at_show.role == 1) || (at_show.role == 2))
					at_show.tcp_raddr[0] = u32data;
				else if((at_show.role == 4) || (at_show.role == 5))
					at_show.udp_raddr[0] = u32data;
			}else if(param32_strtok_atoi(buf, "trip2", &u32data)){
				if((at_show.role == 1) || (at_show.role == 2))
					at_show.tcp_raddr[0] |= (u32data << 8);
				else if((at_show.role == 4) || (at_show.role == 5))
					at_show.udp_raddr[0] |= (u32data << 8);
			}else if(param32_strtok_atoi(buf, "trip3", &u32data)){
				if((at_show.role == 1) || (at_show.role == 2))
					at_show.tcp_raddr[1] = u32data;
				else if((at_show.role == 4) || (at_show.role == 5))
					at_show.udp_raddr[1] = u32data;
			}else if(param32_strtok_atoi(buf, "trip4", &u32data)){
				if((at_show.role == 1) || (at_show.role == 2))
					at_show.tcp_raddr[1] |= (u32data << 8);
				else if((at_show.role == 4) || (at_show.role == 5))
					at_show.udp_raddr[1] |= (u32data << 8);
			}
			else if(param32_strtok_atoi(buf, "trp", &u32data)){
				if((at_show.role == 1) || (at_show.role == 2))
					at_show.tcp_rport = u32data;
				else if((at_show.role == 4) || (at_show.role == 5))
					at_show.udp_rport = u32data;
			}else if(param32_strtok_atoi(buf, "ka", &u32data)){
				at_show.keepalive_mode = u32data; //[0/1]
			}else if(param32_strtok_atoi(buf, "bd", &u32data)){
				at_show.baudrate = u32data;
			}else if(param32_strtok_atoi(buf, "wln", &u32data)){ //wordlen
				at_show.wordlen = u32data;
			}else if(param32_strtok_atoi(buf, "pty", &u32data)){
				at_show.parity = u32data; //[1/2/3]
			}else if(param32_strtok_atoi(buf, "stop", &u32data)){
				at_show.stop = u32data; //[1/2/3]
			}
			else if(param32_strtok_atoi(buf, "dnsmode", &u32data)){
				at_show.dns_mode = u32data;
			} else if(param32_strtok_atoi(buf, "dip1", &u32data)){
				at_show.dns_saddr[0] = u32data;
			}else if(param32_strtok_atoi(buf, "dip2", &u32data)){
				at_show.dns_saddr[0] |= (u32data << 8);
			}else if(param32_strtok_atoi(buf, "dip3", &u32data)){
				at_show.dns_saddr[1] = u32data;
			}else if(param32_strtok_atoi(buf, "dip4", &u32data)){
				at_show.dns_saddr[1] |= (u32data << 8);
			}
			else if(!strcasecmp(buf, "srvname")){
				buf = strtok(NULL, "=");
				if (srvname_valid_ok(buf)) {
					sprintf(at_show.dns_srvname, "%s", elimite_head(buf));
#ifdef TL_PAGE_NOT_PARSE_DBG
display_data(PF_MODE_CHAR, at_show.dns_srvname, 32);
display_data(PF_MODE_HEX, at_show.dns_srvname, 32);
#endif
				} else {
					//at_show.dns_srvname = NULL;
					at_show.dns_srvname[0] = ' ';
					at_show.dns_srvname[1] = 0;
				}
			}

			//[save rom size]
			else if(!strcasecmp(buf, "restore")){
					atcmd_restore();
					if (atcmd_on_resp_note())
						atcmd_resp_ip();
			}else if(!strcasecmp(buf, "rst")){
					atcmd_request_reset();
			}else if(!strcasecmp(buf, "Disconnect")){
					if(on_trans_mode()){ //or --on_trans_out_mode
						sprintf(uip_appdata, "+++");
						recv_cmd_auto_disconnect(UIP_PROTO_TCP);
					}
			}else if(!strcasecmp(buf, "Save")){
					if(on_trans_mode()){ //or --on_trans_out_mode
						sprintf(uip_appdata, "+++");
						recv_cmd_auto_disconnect(UIP_PROTO_TCP);
					}
					
#if 1
					//udp_print("[--- TO START, Write_AT_Show_DataFlash() direct to operate 'STATE_OUTPUT' ---]\r\n");
					event_write_active_data(); //instead, Write_AT_Show_DataFlash(); //web button
					//udp_print("[--- DONE, Write_AT_Show_DataFlash() direct to operate 'STATE_OUTPUT' ---]\r\n");
#else
					udp_print("[- - - HALF SKIP-TEST - - -]\r\n");
					udp_print("[--- SKIP, Write_AT_Show_DataFlash() and direct go to operate 'STATE_OUTPUT' ---]\r\n");
#endif				
					
					#if 0
					//web button only as 'savep'
					//EthernetInit_Done();
					#endif
			}
		}
#ifdef TL_PAGE_NOT_PARSE_DBG
		udp_print("Parse x%u Items, last is %s\r\n", j, buf);
		udp_print("........... at_show.baudrate %u\r\n", at_show.baudrate);
		udp_print("........... at_show.wordlen %u\r\n", at_show.wordlen);
		udp_print("........... at_show.parity %u\r\n", at_show.parity);
		udp_print("........... at_show.stop %u\r\n", at_show.stop);
		udp_print("\r\n");
#endif
}

#endif /* HTTP_SERVER_SUPPORT */
