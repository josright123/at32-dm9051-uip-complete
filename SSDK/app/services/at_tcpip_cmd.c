/* Includes ------------------------------------------------------------------------------------------------*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "uip.h"
#include "uip_arp.h"
#include "uiplib.h"
//#include "tapdev.h"
//#include "uip_init.h"
#include "app_call.h"

#include "developer_conf.h"
#include "trans_level.h"
#include "trans_strings.h"
#include "trans_level2.h"
#include "trans_show.h"
//#include "System_Init.h"
//#include "mh2203_board.h"

#include "atcommand.h"
#include "net_port_uip_boundary.h"
#include "etherbridge.h"
#include "main_control.h"
//#include "dm9051_constants.h"
#include "hal_system.h"

//extern uint8_t eth_netif_linkup;

void tcpip_periodic_timer_watch_func(void);
/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
uint8_t tcpip_periodic_timer_watch = 0;
uint8_t UDPSrvConnFlag = 0;

static uint8_t atcmd_is_dec_token(const char *s)
{
	if (!s || !*s)
		return 0;

	while (*s) {
		if (!isdigit((unsigned char)*s))
			return 0;
		s++;
	}

	return 1;
}

static uint8_t atcmd_parse_u8_dec(const char *s, uint8_t *out)
{
	char *endp;
	unsigned long v;

	if (!out || !atcmd_is_dec_token(s))
		return 0;

	v = strtoul(s, &endp, 10);
	if ((endp == s) || (*endp != '\0') || (v > 255UL))
		return 0;

	*out = (uint8_t)v;
	return 1;
}

static uint8_t atcmd_parse_ipv4_tokens(char *first, uip_ipaddr_t out)
{
	char *t1;
	char *t2;
	char *t3;
	uint8_t ip0;
	uint8_t ip1;
	uint8_t ip2;
	uint8_t ip3;

	if (!first)
		return 0;

	t1 = strtok(NULL, ".");
	t2 = strtok(NULL, ".");
	t3 = strtok(NULL, " \r\n");

	if (!atcmd_parse_u8_dec(first, &ip0) ||
		!atcmd_parse_u8_dec(t1, &ip1) ||
		!atcmd_parse_u8_dec(t2, &ip2) ||
		!atcmd_parse_u8_dec(t3, &ip3))
		return 0;

	out[0] = (uint16_t)ip0 | ((uint16_t)ip1 << 8);
	out[1] = (uint16_t)ip2 | ((uint16_t)ip3 << 8);
	return 1;
}

static void atcmd_try_update_ipaddr(char *tmpstr, uip_ipaddr_t ipaddr)
{
	uip_ipaddr_t iptmp;

	if (!tmpstr)
		return;

	if (atcmd_parse_ipv4_tokens(tmpstr, iptmp))
		uip_ipaddr_copy(ipaddr, iptmp);
}

static void atcmd_append_role_desc(uint8_t full)
{
	if (!full)
		return;

	strncat(at_tmpstr, ", (", AT_TMPSTR_LEN - strlen(at_tmpstr) - 1);
	strncat(at_tmpstr, role_desc_string(at_type.role), AT_TMPSTR_LEN - strlen(at_tmpstr) - 1);
	strncat(at_tmpstr, ")", AT_TMPSTR_LEN - strlen(at_tmpstr) - 1);
}

//[Will created/Wll created]
uint8_t is_udp_conn_rdy(void)
{
	return udp_connected & UPDATE_UDP_RDY;
}

uint8_t is_udp_conn_establish(void)
{
	return udp_connected & UPDATE_UDP_CONNECTED;
}

boolean on_trans_mode(void)
{
	return (boolean)(tcp_connected || is_udp_conn_establish()); 
}

boolean on_trans_out_mode(void)
{
	return (boolean)(tcp_connected || (udp_connected & UPDATE_UDP_SEND));
}

boolean atcmd_on_resp_note(void)
{
	if(on_trans_out_mode())
		return FALSE;
	atcmd_resp_note(); //"[Note]"
	return TRUE;
}

static void udp_conn_establish(void)
{
	udp_connected |= UPDATE_UDP_CONNECTED;
}
void udp_conn_establish_log(struct uip_udp_conn *c, uint16_t uport)
{
	if (!is_udp_conn_establish()) {
		udp_conn_establish(); //udp_connected |= UPDATE_UDP_CONNECTED;
	}

	#if 1 || ROLE3_UDP_LOG || ROLE4_UDP_LOG || ROLE5_UDP_LOG
	atm_print("\r\n");
	atcmd_resp_cmd(TRANSLEVEL_STR[20]); //"UDP Connection establish...",
	#endif

	if (c->appstate.udpapp.bridge.to_show_udp_new) {
		c->appstate.udpapp.bridge.to_show_udp_new = 0;
		if (at_type.role == ROLE_UDP_SERVER)
			;
		else
			atm_print("[CREATE PEER] of client\r\n");
	}
	atcmd_role_status_and_conn_count("u", UDP_ENGINEER_LOG | ROLE3_UDP_LOG | ROLE4_UDP_LOG | ROLE5_UDP_LOG); //debug.receive.from.eth

	//[lastport]
	if (at_type.role == ROLE_UDP_SERVER)
		atm_print("[CNNT] clnt_localport %u ...\r\n", uport);
	else
		atm_print("[CNNT] localport %u ...\r\n", uport);
}

/**
 * atcmd_tcpip_keepalive_config() : Keepalive config function set timer/interval/probes.
 * AT command: kaconfig 10 5 5
 */
#if 1
void atcmd_tcpip_keepalive_config(void)
{
		snprintf(at_tmpstr, AT_TMPSTR_LEN, "Keepalive config= %d %d %d", at_type.keepalive_no_data_period, 
			at_type.keepalive_send_period, at_type.keepalive_send_count);
		atcmd_resp_cmd(at_tmpstr);
}
#endif

/**
 * atcmd_tcpip_keepalive() : Keepalive function Enable/Disable.
 * AT command: keepaliv ON/OFF
 */
void atcmd_tcpip_keepalive(uint8_t sw)
{
		ATTYPE_USR_MODE(keepalive_mode) = sw; //at_type.keepalive_mode = sw;
		display_keepalive(sw);
		//snprintf(at_tmpstr, AT_TMPSTR_LEN, "Keepalive Mode= %d", sw);
		//atcmd_resp_cmd(at_tmpstr);
}

/**
 * atcmd_dns_srvpath() : DNS server path.
 * AT command: srvpath /~
 */
//void atcmd_dns_srvpath(void)
//{
//	sprintf(at_tmpstr, "DNS Server Path = %s", at_type.dns_srvpath);
//	atcmd_resp_cmd(at_tmpstr);
//}

/**
 * atcmd_dns_srvname() : DNS server name.
 * AT command: srvname google.com
 */
//void atcmd_dns_srvname(void)
//{
//	atcmd_resp_srvname(at_type.dns_srvname);
//}

/**
 * atcmd_tcpip_dns_serip() : Set DNS Server IP.
 * AT command: srvip 8.8.8.8
 */
void atcmd_dns_srvip(void)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "DNS Server IP= %d.%d.%d.%d",uip_ipaddr1(at_type.dns_saddr), uip_ipaddr2(at_type.dns_saddr), 
																				uip_ipaddr3(at_type.dns_saddr), uip_ipaddr4(at_type.dns_saddr));
	atcmd_resp_cmd(at_tmpstr);
}

/**
 * atcmd_dnsc_mode() : DNS Client function Enable/Disable.
 * AT command: DNSC ON/OFF
 */
void atcmd_dnsc_mode(uint8_t sw)
{
		snprintf(at_tmpstr, AT_TMPSTR_LEN, "DNS Client mode= %d", sw);
		atcmd_resp_cmd(at_tmpstr);
}
//void dnsc_mode(uint8_t sw)
//{
//		at_type.dns_mode = sw;
//		atcmd_dnsc_mode(sw);
//}

/**
 * atcmd_tcpip_role_err() : Role setup error.
 * Total command:
 */
void atcmd_resp_tcpip_role(uint8_t full)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "Role= %u", at_type.role); //role_desc_string(at_type.role)

	//sprintf(at_tmpstr, "Role = %u, %s", at_type.role, make_role_msg()); //role_desc_string(at_type.role)
	atcmd_append_role_desc(full);
	atcmd_resp_cmd(at_tmpstr);
	
	/* 1 more line */
	atcmd_show_role_introduction();
}

/* tcp_raddr, is p_ipaddr
 */
void tcp_raddr_setup(uip_ipaddr_t *p_ipaddr)
{
	#if 1 //[use dnsc's. srvname's]
	if (at_type.dns_mode && at_type.dns_srvname_found) {
		memcpy(at_type.tcp_raddr, at_type.srvname_saddr, sizeof(uip_ipaddr_t ) );
		at_type.tcp_rport = at_type.dns_srvport;
	}
	#endif
			
	uip_ipaddr(p_ipaddr,
		at_type.tcp_raddr[0], (at_type.tcp_raddr[0] >> 8), 
		at_type.tcp_raddr[1], (at_type.tcp_raddr[1] >> 8));
}

struct uip_conn *tcp_client_init_with_connect(uip_ipaddr_t *p_ipaddr)
{
	active_tcp_tcpconn = 
		uip_tcp_connect(p_ipaddr, HTONS(at_type.tcp_rport)); //uip_connect(&ipaddr, HTONS(at_type.tcp_rport));
	return active_tcp_tcpconn;
}

//struct uip_udp_conn *udp_client_init_with_bind(uint8_t on_role)
//{
////	//struct uip_udp_conn *conn;

////	active_udp_tcpconn = uip_udp_new(p_ipaddr, HTONS(at_type.udp_rport));
////	if (active_udp_tcpconn == NULL)
////		return NULL; //no mes offer

////	/* No _uip_udp_bind is essential
////	 * We link random port number got in _uip_udp_new()
////	 */
////	//Already: uip_udp_bind(active_udp_tcpconn, htons(_lastport)); with _uip_udp_new(), But:
////	uip_udp_bind(active_udp_tcpconn, 
////		on_role == 3 ? HTONS(at_type.u_lport) : HTONS(udp_bind_local_port()));

////	active_udp_tcpconn->appstate.udp_conn_name = udp_udpconn_name[4]; //"udp_client_connect_establish";
////	rotate_random_and_show(udp_udpconn_name[4]);
////	return active_udp_tcpconn; //yes, it is OK to UDP to connect to (listen)~
//}

/**
 * atcmd_tcpip_udpconn(): UDP client setup remote server IP:Port.
 * AT command: UDPCONN 192.168.31.22:9000
 */
void atcmd_tcpip_udpconn(uint8_t on_role)
{
	/* start an UDP client */
//	if (!udp_client_init_with_bind(on_role))
//		return; //no mes offer
	//return active_udp_tcpconn;

	active_udp_tcpconn =
		on_role == ROLE_UDP_SERVER ?
		udp_server_listen():
		udp_client_discover();

	/* in case */
	atcmd_show_dns_srvname(&at_type);
	//+UDP Mode UDPSCONN :Remote ip= 192.168.6.50  :port= 8080
	//+UDP Mode UDPSCONN :Local ip=  192.168.6.100 :port= 8080
	//+UDP Mode UDPSCONN :mask=      255.255.255.0
	//+UDP Mode UDPSCONN :gw=        192.168.1.1

#ifdef UPDATE_UDP
	udp_connected |= UPDATE_UDP_RDY;
	udp_role5_client_welcome_page(on_role);

	tcpip_periodic_timer_watch = 1;
	if (g_net_state == NET_STATE_READY) /*eth_netif_linkup*/
		tcpip_periodic_timer_watch_func();
	//else
		//give it tcpip_periodic_timer_watch keep as 1, wait link-up happen.
	//_atcmd_flag = //FALSE; //TRUE //because it's dynamic running state
#endif
}

/* UDP client setup remote server IP:Port, only.
 */
void tcpip_periodic_timer_watch_func(void) {
	if (tcpip_periodic_timer_watch) {
		tcpip_periodic_timer_watch = 0;

		if (/*eth_netif_linkup*/ g_net_state == NET_STATE_READY) {
			uint8_t essential = 1;
			atcmd_resp_trans_ready1();
			atcmd_role_status_and_conn_count("y", essential | UDP_ENGINEER_LOG | ROLE3_UDP_LOG | ROLE4_UDP_LOG | ROLE5_UDP_LOG);
			command_ok(); //atm_print("\r\n");
		} 
//		else {
//			udp_print("Link down state\r\n");
//			atcmd_resp_cmd("Link down state");
//		}
	}
}

///**
// * atcmd_tcpip_udplport(): UDP server setup listen Port.
// * AT command: UDPLPORT 8000
// */
//void atcmd_tcpip_udplport(void)
//{		
////		struct uip_udp_conn *conn;

////		//uip_gethostaddr(ipaddr); //uip_ipaddr(ipaddr, at_type.hostip[0], at_type.hostip[1], at_type.hostip[2], at_type.hostip[3] ...);
////		uip_ipaddr(ipaddr, 255, 255, 255, 255); //if UDP port number same, then can enter!
////		//uip_ipaddr(&ipaddr,
////		//	at_type.tcp_raddr[0], (at_type.tcp_raddr[0] >> 8), 
////		//	at_type.tcp_raddr[1], (at_type.tcp_raddr[1] >> 8));

////		conn = uip_udp_new(&ipaddr, 0); //what if at_type.udp_rport
////		if (conn == NULL)
////			return; //no mes offer, keep clean

////		uip_udp_bind(conn, HTONS(at_type.u_lport));
////		conn->appstate.udp_conn_name = udp_udpconn_name[5]; //"udp_udplport_establish";

//		welcome_page(); //atcmd_tcpip_role3_udplport_welcome_page();
//}

/**
 * atcmd_tcpip_tcpconn(): Dynamic TCP client setup remote server IP:Port.
 * AT command: TCPDCONN 192.168.31.22:9000
 */
extern uint8_t schedule_next_connecting;

void atcmd_tcpip_tcpconn(void)
{
		uip_ipaddr_t ipaddr;
		
		schedule_next_connecting = FALSE;
	
		tcp_init(1);
		
		tcp_raddr_setup(&ipaddr);

//atm_print("xx.s\r\n");
		//active_tcp_tcpconn = uip_tcp_connect(&ipaddr, HTONS(at_type.tcp_rport));
		//if(active_tcp_tcpconn) {
		//}
		
		//role 1 or 2
		/* if (!cmp(&ipaddr, hostip)) */
		if (uip_ipaddr_cmp(&ipaddr, uip_hostaddr)) { //...= identified_tcpip_ip()
			do {
				char condmsg[72];
				sprintf(condmsg, "warn: ip %d.%d.%d.%d, remote_ip %d.%d.%d.%d",
					(uip_hostaddr[0] & 0xff), ((uip_hostaddr[0] >> 8)),
					(uip_hostaddr[1] & 0xff), ((uip_hostaddr[1] >> 8)),
					ipaddr[0] & 0xff, ipaddr[0] >> 8, 
					ipaddr[1] & 0xff, ipaddr[1] >> 8);
				print_license(condmsg);
			} while(0);
			print_license("can't remote ip equ hostip, parameters wrong!!");
			return;
		}
		
#if 1
		if (!tcp_client_init_with_connect(&ipaddr)) //uip_connect(&ipaddr, HTONS(at_type.tcp_rport));
			return; //no mes offer
#if 1
		if (at_type.role == ROLE_TCP_SCLIENT) {
			set_timer_tcp_reconnect("boot-reconn"); /* Role 2, Make it re-try if NOT established! */
		}
#endif
#endif		
		/* in case */
		atcmd_show_dns_srvname(&at_type);
		
//		check_DM9051_link = 1;
#if 0
		_tcp_role_1_2_client_welcome_lines(); //(active_tcp_tcpconn);
#endif
#if 0
		atm_print("Test stop peek !\r\n");
		while(1) ;
#endif
}

/**
 * atcmd_tcpip_tcplport(): TCP server setup listen Port.
 * AT command: TCPLPORT 8000
 */
void atcmd_tcpip_role0_tcplport_welcome_page(void)
{
		atcmd_show_role_introduction();
		status_page(0);
		//atcmd_resp_atcmd_ready();
		//atcmd_resp_trans_wait(13);
}

void atcmd_tcpip_role3_udplport_welcome_page(void)
{
		uint8_t on_role = at_type.role;
	#if 1
//		atcmd_resp_tcpip_operation(); //+UDP operation
//		role3_resp_listen();
		atm_print("\r\n");
		atcmd_show_ip4_line("ip", at_show.hostip); // Display HOST IP Address		
		atcmd_resp_listen("udp", at_type.u_lport); // Display UDP Listen Port
//.		atcmd_role_status_and_conn_count(UDP_ENGINEER_LOG | ROLE3_UDP_LOG | ROLE4_UDP_LOG | ROLE5_UDP_LOG); //DEBUG.ROLE3.WELCOME
//		#if 1
//		atcmd_comp_partner_port("UDP", at_type.udp_raddr, at_type.udp_rport);
//		atcmd_resp_cmd(at_tmpstr);
//		atcmd_resp_baud_operation(); //atm_printf("[ATCMD LOG] Baud Rate= %d %d %d %s\r\n", ...);
//		#endif
		status_page(0);

		//atcmd_resp_atcmd_ready();
		//atcmd_resp_wait_client_ready1(); //atcmd_resp_trans_ready(9);
		//command_ok(); //atm_print("\r\n");
#if 1
		log_remote("UDP", on_role, at_type.udp_raddr, at_type.udp_rport, udp_bind_local_port());
		log_configured("UDP", on_role, at_type.u_lport);
		log_role_start(on_role);
#endif
		UDPSrvConnFlag = 1;
//		check_DM9051_link = 1;
	#endif
}

void tcp_role_1_2_client_welcome_lines(void) //(struct uip_conn *conn)
{
		//show tcpip connections....
		status_page(0);
}

void udp_role5_client_welcome_page(uint8_t on_role)
{
		atcmd_resp_remote("UDP", NULL, on_role, at_type.udp_raddr, at_type.udp_rport, udp_bind_local_port()); //...
		//atcmd_resp_configured("UDP", on_role, at_type.u_lport);
//		atcmd_resp_pc_parameters("UDP");
		status_page(0);

		//atcmd_role_status_and_conn_count(UDP_ENGINEER_LOG | ROLE3_UDP_LOG | ROLE4_UDP_LOG | ROLE5_UDP_LOG); //DEBUG.ROLE5.WELCOME
		//atcmd_resp_role_start(on_role);

		log_remote("UDP", on_role, at_type.udp_raddr, at_type.udp_rport, udp_bind_local_port());
		log_configured("UDP", on_role, at_type.u_lport);
		log_role_start(on_role);
}

void welcome_page(void)
{
	switch (at_type.role) {
		case ROLE_TCP_SERVER:
//atm_print("welcom[0]\r\n");
			atcmd_tcpip_role0_tcplport_welcome_page();
			break;
		case ROLE_TCP_DCLIENT:
		case ROLE_TCP_SCLIENT:
//atm_print("welcom[1/2]\r\n");
			tcp_role_1_2_client_welcome_lines(); //(active_tcp_tcpconn);
			break;
		case ROLE_UDP_SERVER:
//atm_print("welcom[3]\r\n");
			atcmd_tcpip_role3_udplport_welcome_page();
			break;
		case ROLE_UDP_DCLIENT:
		case ROLE_UDP_SCLIENT:
//atm_print("welcom[4/5]\r\n");
			udp_role5_client_welcome_page(at_type.role);
			break;
	}
}

void quit_page(void)
{
	switch (at_type.role) {
		case ROLE_TCP_SERVER:
			//empty (TCP SERVER continue to listen by init which call _welcome_page())
			break;
		case ROLE_TCP_DCLIENT:
		case ROLE_TCP_SCLIENT:
			//quit page (TCP Client stop, for the user can use AT-CMD and manual re-connect.)
			atcmd_resp_cmd("Console for command...");
			atcmd_resp_cmd("Only AT-CMD ready"); //atcmd_resp_atcmd_ready();
			atcmd_resp_role_stop(at_type.role); //_atcmd_resp_role_mode_close(at_type.role);
			atcmd_role_status_and_conn_count("z", UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG);
			command_ok();
			break;
		case ROLE_UDP_SERVER:
			//ad well (TCP Server continue to listen only call _welcome_page() to show)
			welcome_page();
			break;
		case ROLE_UDP_DCLIENT:
		case ROLE_UDP_SCLIENT:
			//quit page (UDP Client stop, for the user can use AT-CMD and manual re-connect.)
			atcmd_resp_cmd("Console for command...");
			atcmd_resp_cmd("Only AT-CMD ready"); //atcmd_resp_atcmd_ready();
			atcmd_resp_role_stop(at_type.role); //_atcmd_resp_role_mode_close(at_type.role);
			command_ok();
			break;
	}
}

extern uint8_t tcp_connect_reconnect;
extern struct timer client_tm;

void status_page(uint8_t essential)
{
	uint8_t role;

	atcmd_resp_ip(); // at least for ROLE_TCP_DCLIENT/ROLE_TCP_SCLIENT

#if 0
	//[Avoid 'AT_SHOW']
	//[at_type.role, at_show.role]
	at_type.role = at_show.role; // It is to clarify. Eventually, if NOT "savep",
		//at_type.role will NOT be written into FlashData.
#endif
	role = at_type.role;

	if (role == ROLE_TCP_SERVER) {
			//_atcmd_tcpip_role0_tcplport_welcome_page();
	}
	if (role == ROLE_UDP_SERVER) {
			//_atcmd_tcpip_role3_udplport_welcome_page();
	}

	if (role == ROLE_TCP_DCLIENT ||
	    role == ROLE_TCP_SCLIENT) {
			//_tcp_role_1_2_client_welcome_lines(active_tcp_tcpconn);
			#ifdef UPDATE_TCP
			atcmd_resp_remote("TCP", active_tcp_tcpconn, role, at_type.tcp_raddr, at_type.tcp_rport, at_type.t_lport);
			#endif
	}

	if (role == ROLE_UDP_DCLIENT ||
	    role == ROLE_UDP_SCLIENT) {
			//_udp_role5_client_welcome_page(role);
	}

//	switch (role) {
//		case ROLE_TCP_SERVER:
//		case ROLE_TCP_DCLIENT:
//		case ROLE_TCP_SCLIENT:
//			atcmd_role_status_and_conn_count(essential | UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG);
//			break;
//		case ROLE_UDP_SERVER:
//		case ROLE_UDP_DCLIENT:
//		case ROLE_UDP_SCLIENT:
//			atcmd_role_status_and_conn_count(essential | UDP_ENGINEER_LOG | ROLE3_UDP_LOG | ROLE4_UDP_LOG | ROLE5_UDP_LOG); //DEBUG.ROLE5.WELCOME
//			break;
//	}

	//if (.)
	//	atcmd_resp_atcmd_ready();

	switch (role) {
		case ROLE_TCP_SERVER:
			//.atcmd_resp_atcmd_ready();
			atcmd_show_role();
			atcmd_show_tcp_srv_status();
			atcmd_show_role_introduction(); //added
			atcmd_role_status_and_conn_count("status", essential | UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG);
			command_ok();
			break;
		case ROLE_TCP_DCLIENT:
		case ROLE_TCP_SCLIENT:
			//if (...)
			if (tcp_connect_reconnect) {
				if (has_bound_ready_flg) {
					has_bound_ready_flg = FALSE;
					atcmd_show_role();
					atcmd_resp_atcmd_ready();
				}
				atcmd_resp_role_start(role);
			} else {
				atcmd_show_role();
				atcmd_resp_cmd("Only AT-CMD ready"); //atcmd_resp_atcmd_ready();
				atcmd_resp_role_stop(role); //_atcmd_resp_role_mode_close(at_type.role);
			}
			atcmd_show_role_introduction(); //added
			atcmd_role_status_and_conn_count("status", essential | UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG);
		#if 0
			//atcmd_role_status_and_conn_count("m", essential | UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG);
			command_stamp();
		#endif
			command_head();
			if (tcp_connect_reconnect) { //.tcp_connect_reconnect
				atm_print("\r\n");
				atm_print(" #TCP on reconnect schedule, %lu/%lu\r\n",
					timer_get_current_exhaust(&client_tm),
					client_tm.interval);
				command_head();
			}
			break;
		case ROLE_UDP_SERVER:
			atcmd_show_role();
			//.atcmd_resp_atcmd_ready();
			atcmd_resp_atcmd_ready();
			atcmd_resp_wait_client_ready1(); //atcmd_resp_trans_ready(9);
			atcmd_show_role_introduction(); //added
			atcmd_role_status_and_conn_count("status", essential | UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG);
			command_ok(); //atm_print("\r\n");
			break;
		case ROLE_UDP_DCLIENT:
		case ROLE_UDP_SCLIENT:
			atcmd_show_role();
			//.atcmd_resp_atcmd_ready();
			if (on_trans_out_mode())
				atcmd_resp_cmd("Console on trans..."); //atcmd_resp_atcmd_ready();
			atcmd_resp_role_start(role); //(on_role);
			atcmd_show_role_introduction(); //added
			atcmd_role_status_and_conn_count("status", essential | UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG);
//			command_stamp();
			break;
	}
	
	//...
	atm_print("\r\n");
	//.atcmd_resp_cmd("MSG:");
	//.atm_translen_explore(at_show.trans_len);
	//.atm_rst_count_explore(at_show.rst_count);
	atm_boot_count_explore(eeprom_show.ee_lastport);
	//.atm_link_state(); //if (zz >= NET_STATE_LINK_UP) ...
}

void show_connects_page(void)
{
	//list
	//atcmd_resp_cmd("--------------------");
	atcmd_show_role();
	//net_stat_hostip(); //better than atcmd_resp_ip(); //"HOST"
	atcmd_show_role_introduction();
	atcmd_role_status_and_conn_count("connects", UDP_ENGINEER_LOG | ROLE0_TCP_LOG | ROLE1_TCP_LOG | ROLE2_TCP_LOG);
	uip_debug_tcp_connections("AT-connects-page");
	atm_print("[TCP_conn_count]: %u\r\n", get_tcp_conn()); //atm_print("[Total tcp connects]- (%u/%u)\r\n", get_tcp_conn(), UIP_CONNS);
	//.
	check_tcp_conn("[show_tcp_check_tcp_page]"); //#define UIP_CONF_MAX_CONNECTIONS 10
	list_tcp_still_init("[show_tcp_list_tcp_page]");
	atm_print("[UDP_conn_count]: %u\r\n", get_udp_conn_table_count());
	list_udp_conn("[show_udp_connects_page]"); //#define UIP_UDP_CONNS 5
	atm_print("[UDP_peers_count]: %u\r\n", get_udp_peers_conn());
	list_all_peers("[show_udp_connects_peer]"); //#define MAX_CLIENTS 10
	command_ok();
}

//void show_dumps_page(void)
//{
//	get_dumps_dataflash(1);
//}

void atcmd_tcpip_tcplport(void)
{
		tcp_init(1);
		uip_listen(HTONS(at_type.t_lport));
		atcmd_tcpip_role0_tcplport_welcome_page();
}

/**
 * atcmd_tcpip_mask() : Setup fixed network mask.
 * AT command: MASK 255.255.255.0
 */
void atcmd_tcpip_mask(char *tmpstr)
{
	atcmd_try_update_ipaddr(tmpstr, at_type.hostmask);
	
	uip_setnetmask(at_type.hostmask);
	atcmd_resp_mask();
}

/**
 * atcmd_tcpip_gw() : Setup fixed gateway address.
 * AT command: GW 192.168.31.1
 */
void atcmd_tcpip_gw(char *tmpstr)
{
	atcmd_try_update_ipaddr(tmpstr, at_type.hostgw);
	
	uip_setdraddr(at_type.hostgw);
	atcmd_resp_gw();
}

/**
 * atcmd_tcpip_ip() : Setup fixed IP address.
 * AT command: IP 192.168.31.101
 */
void atcmd_tcpip_ip(char *tmpstr)
{
	atcmd_try_update_ipaddr(tmpstr, at_type.hostip);
	
	uip_sethostaddr(at_type.hostip);
	atcmd_resp_ip();
}

/**
 * atcmd_tcpip_role() : Print out role mode.
 * AT command: ROLE 0/1/2/3/4/5
 */
boolean atcmd_tcpip_role(uint8_t role)
{
	if (/*role >= 0 &&*/ role <= 5) {
		return TRUE;
	}
	return FALSE;
//		switch(at_type.role) {
//			// TCP Server & Client Mode
//			case ROLE_TCP_SERVER:
//				atcmd_resp_cmd("Role = 0, TCP_Server"); 
//				break;
//			case ROLE_TCP_DCLIENT:
//				atcmd_resp_cmd("Role = 1, TCP_Dynamic_Client");
//				break;
//			case ROLE_TCP_SCLIENT:
//				atcmd_resp_cmd("Role = 2, TCP_Sataic_Client");
//			break;
//			
//			// UDP Server & Client Mode
//			case ROLE_UDP_SERVER:
//				atcmd_resp_cmd("Role = 3, UDP_Server");
//				break;
//			case ROLE_UDP_DCLIENT:
//				atcmd_resp_cmd("Role = 4, UDP_Dynamic_Client");
//			break;
//			case ROLE_UDP_SCLIENT:
//				atcmd_resp_cmd("Role = 5, UDP_Static_Client");
//			break;
//			default:
//			break;
//		}
}
