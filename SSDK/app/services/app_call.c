//#include "includes.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "uip.h"
#include "uip_buf_access.h"

#include "developer_conf.h"
#include "main_control.h" //"developer_conf.h"
#include "atcommand.h"

#include "etherbridge.h"
#include "trans_level.h"

#include "httpd.h"
#include "udp_echo.h"
#include "udp_log.h"

#include "dm9051.h"
#include "hal_system.h"

static const uip_ipaddr_t all_ones_addr = {0xffff,0xffff};
extern const EtherBridge_t udp_print_config;

/* =========================================================================
 * UDP appcall naming table
 * ========================================================================= */
const char *udp_udpconn_name[] = {
	"udp_print_clnt", //0, _establish
	"udp_command_listen", //1, _establish
	"udp_resolv_establish", //2
	"udp_dhcpc_establish", //3
	"clnt_udp_new", //4, _client_connect_establish
	"udp_udplport_establish", //5
	"udp_connect_in_establish_lport_nz", //6
	"udp_connect_in_establish_lport_z", //7
	"udp_connect_in_establish_lport_new", //8
	"-empty.", //9
	"udp_peer_connect_establish", //10
	"udp_update_as_peer", //11
	//conn->appstate.udp_conn_name = udp_udpconn_name[9];
};

uint8_t EthernetInitDoneFlag = 0;
char dhs_staus_msg[64];

extern void uip_arp_update(uint16_t *ipaddr, struct uip_eth_addr *ethaddr);

uint16_t udp_bind_local_port(void)
{
	return at_type.udp_rport;
}

/* =========================================================================
 * TCP/UDP appcall dispatch routines
 * ========================================================================= */

extern uint16_t u_txlen;
//extern uint8_t uartTXbuf1[TransData_Size];

void tcp_appcall(void)
{
#ifdef HTTP_SERVER_SUPPORT
	/* uIP 的 appstate 是 Web/bridge 共用 union，同一條 conn 不可同時進
	* httpd_app(Web) port 80 先接走並結束。 */
	if (uip_conn->lport == HTONS(80)) {
		httpd_appcall();
		return;
	}
#endif //HTTP_SERVER_SUPPORT

	if ((at_type.role == ROLE_TCP_SERVER && uip_conn->lport == HTONS(at_type.t_lport)) ||
	    ((at_type.role == ROLE_TCP_DCLIENT || at_type.role == ROLE_TCP_SCLIENT) &&
             (uip_conn->rport == HTONS(at_type.tcp_rport)) &&
              uip_ipaddr_cmp(uip_conn->ripaddr, at_type.tcp_raddr))) {
		tcp_bridge_appcall();
	}
}

static int handle_udp_log_appcall(void)
{
#if UDP_LOG_EN
	/* udp_printf 專用 conn 優先分派並結束：
	* 其 rport 會在 client 連入後被設成 client 來源埠，
	* 若剛好等於 at_type.udp_rport 會誤落入 bridge 過濾而誤報 [Err src ip] */
	if (uip_udp_conn->lport == HTONS(udp_print_config.lport)) { //= 'udp_printf_get_conn()' //~HTONS(51000)
    if (uip_udp_conn == log_udp_conn) {
		udp_log_appcall(); //udp_printf_appcall();
		return 1;
    }
	}
#endif

	return 0;
}

static int handle_udp_echo_appcall(void)
{
	if (uip_udp_conn->lport == HTONS(7)) { /* Echo Port */
		udp_echo_appcall(); /* uip_newdata() insided */
		return 1;
	}

	return 0;
}

static int handle_udp_bridge_role3_ra255_appcall(void)
{
//	if (!uip_ipaddr_cmp(uip_udp_conn->ripaddr, all_ones_addr))
//		return 0;

	if (uip_newdata()) {
	#if ROLE3_UDP_LOG
		atm_print("apcall: udp_conns[rport %u lport %u] from: sport %u dport %u: %s\r\n",
			HTONS(uip_udp_conn->rport),
			HTONS(uip_udp_conn->lport),
			HTONS(UDPBUF->srcport),
			HTONS(UDPBUF->destport),
			uip_newdata() ? "uip_newdata()" : " ");
	#endif
		if (recv_cmd_auto_disconnect(UIP_PROTO_TCP)) {
			return 1;
		}

		/* new added, applied */
		uip_arp_update(IPBUF->srcipaddr, &IPBUF->ethhdr.src);
		udp_server_ripaddr_255_appcall(); //(at_type.role == ROLE_UDP_SERVER)

		#if HAPPEN_PEEK_ARP
		atm_print("newdata()-end..........................\r\n");
		display_arp("newdata()-");
		#endif

		return 1; // below udp_uart_function_layer does not belong to this path
	}

	if (uip_udp_conn->appstate.udpapp.bridge.trans_usart_in) {
		/* new added, applied */
		set_udp_conn_private_flag(&(uip_udp_conn->appstate.udpapp.bridge), 0);
		return 1;
	}

	return 1;
}

//static int handle_udp_bridge_role45_appcall(void)
//{
////	if (at_type.role == ROLE_UDP_SERVER) {
////		//if (uip_ipaddr_cmp(uip_udp_conn->ripaddr, all_ones_addr))
////		// .return handle_udp_bridge_role3_ra255_appcall(); //udp_server_appcall(); //just pass; as a server
////	} else {
////		udp_bridge_appcall_role_4_5(); //as a client, only one time pass to usart, too.
////		if(atcmd_flag && (udp_connected & UPDATE_UDP_SEND)) {
////		   udp_uart_function_layer();
////		   return 1;
////		}
////	}

////	/* The UDP connection had established and role 3 */
////	if(atcmd_flag && (udp_connected & UPDATE_UDP_CONNECTED)) { //.is_udp_conn_establish()
////		udp_uart_function_layer();
////	}

//	return 1;
//}

static int handle_udp_bridge_appcall(void)
{
	uint8_t udp_srv_usart = 0, udp_cliet_usart = 0; 
	if ((uip_udp_conn->lport != HTONS(at_type.u_lport)) &&
	    (uip_udp_conn->rport != HTONS(at_type.udp_rport))) {
		return 0;
	}

	/* role 3 */
	if (uip_ipaddr_cmp(uip_udp_conn->ripaddr, all_ones_addr)) {
		if (handle_udp_bridge_role3_ra255_appcall()) {
			return 1;
		}
	}

	//return handle_udp_bridge_role45_appcall();
	/* role 3 */
	if (at_type.role == ROLE_UDP_SERVER) {	
		/* The UDP connection had established and role 3 */
		if(atcmd_flag && (udp_connected & UPDATE_UDP_CONNECTED)) { //.is_udp_conn_establish()
			udp_srv_usart = 1;
			//.udp_uart_function_layer();
		}
	} 
	/* role 4,5 */
	else 
	if (at_type.role == ROLE_UDP_DCLIENT || at_type.role == ROLE_UDP_SCLIENT)
	{
		udp_bridge_appcall_role_4_5(); //as a client, only one time pass to usart, too.
		if(atcmd_flag && (udp_connected & UPDATE_UDP_SEND)) {
		   udp_cliet_usart = 1;
		   //.udp_uart_function_layer();
		}
	}
	
	if (udp_srv_usart || udp_cliet_usart)
		udp_uart_function_layer();
	return 1;
}

void udp_appcall(void)
{
	if (handle_udp_log_appcall())
		return;

	if (handle_udp_echo_appcall())
		return;

#if DHCPC_EN
	if ((uip_udp_conn->rport == HTONS(67)) ||
	    (uip_udp_conn->lport == HTONS(67)) ||
	    (uip_udp_conn->lport == HTONS(68))) {
		dhcpc_appcall(); //.....
		return;
	}
#endif

	if (uip_udp_conn->rport == HTONS(53)) {
		resolv_appcall();
		return;
	}

	if (handle_udp_bridge_appcall())
		return;
}

void
null_log(char *m)
{
}

/* =========================================================================
 * uIP log adapters
 * ========================================================================= */
void
uip_log_lf(void)
{
  atm_print("\r\n");
}

void
uip_log(char *m)
{
  atm_print(" %s (uIP log)\r\n", m);
}

/* =========================================================================
 * DNS / init lifecycle helpers
 * ========================================================================= */
void dns_client_init(void)
{
	resolv_init();
	resolv_conf();
	resolv_query(at_type.dns_srvname);
}

void EthernetInit_Start(uint8_t show, uint8_t show_ipconfig)
{
	/* As trace the working flow
	 * if while 'show' == 0, it is possible NO need~
	 */
	tcp_init(show);
	udp_init(show);
	handle_ip_ready(show_ipconfig); //set ip to uip's 'uip_hostaddr' and show uip's 'uip_hostaddr'
	echo_init_and_udp_print_init(show_ipconfig); //uip_init(show) clean everything, then init setup 'echo_command', and 'udp_print'
}

void EthernetInit_Done(void)
{
	if((at_type.dns_mode == 1) && ((at_type.role == ROLE_TCP_DCLIENT) || 
			(at_type.role == ROLE_TCP_SCLIENT) ||
			(at_type.role == ROLE_UDP_DCLIENT) || 
			(at_type.role == ROLE_UDP_SCLIENT))){
		atcmd_resp_dnsc();
		print_resp_dnsc();
		dns_client_init();
	}else{
		EthernetInitDoneFlag = 1;
	}
}

static void resolv_found_handle_not_found(char *name)
{
	sprintf(dhs_staus_msg,"Host '%s' not found.", name); //"\r\n"
	_printf("%s\r\n", dhs_staus_msg);
	resp_print(dhs_staus_msg); //atcmd_resp_cmd

	#if 1
	/* This is very important, giveup to start a bridge_init(), Joseph */
	EthernetInitDoneFlag = 1;
	#endif
}

static void resolv_found_handle_found(char *name, uint16_t *ipaddr)
{
	#if 0 //Jos, Don't auto change to 'at_type.tcp_raddr','at_type.tcp_rport'. Avoid certain un-need case.
	//We recommanded manual change by user.
	// udp_raddr[]/or tcp_raddr[].
	at_type.tcp_raddr[0] = ((htons(ipaddr[0]) & 0xff) << 8) + (htons(ipaddr[0]) >> 8);
	at_type.tcp_raddr[1] = ((htons(ipaddr[1]) & 0xff) << 8) + (htons(ipaddr[1]) >> 8);
	at_type.tcp_rport = at_type._dns_srvport;
	#endif

	sprintf(dhs_staus_msg,"'%s' = %d.%d.%d.%d", name, //" : %d\r\n"
		htons(ipaddr[0]) >> 8,
		htons(ipaddr[0]) & 0xff,
		htons(ipaddr[1]) >> 8,
		htons(ipaddr[1]) & 0xff); //(at_type._dns_srvport);

	at_type.dns_srvname_found = 1;
	at_type.srvname_saddr[0] = ipaddr[0];
	at_type.srvname_saddr[1] = ipaddr[1];

	udp_print("Found name %s\r\n", dhs_staus_msg);
	EthernetInitDoneFlag = 1;
	/* webclient_get("www.sics.se", 80, "/~adam/uip"); */
}

void
resolv_found(char *name, uint16_t *ipaddr)
{
  if(ipaddr == NULL) {
		resolv_found_handle_not_found(name);
  } else {
		resolv_found_handle_found(name, ipaddr);
  }

  check_udp_conn("dns.end_udp");
  delete_udp_r_conn(53);
  udp_print("dns.finish, now %d udp.conn\r\n", check_udp_conn("dns.x_udp"));
  udp_print("\r\n");
}

#ifdef WEB_CLIENT
void
smtp_done(unsigned char code)
{
  udp_print("SMTP done with code %d\n", code);
}
void
webclient_closed(void)
{
  udp_print("Webclient: connection closed\n");
}
void
webclient_aborted(void)
{
  udp_print("Webclient: connection aborted\n");
}
void
webclient_timedout(void)
{
  udp_print("Webclient: connection timed out\n");
}
void
webclient_connected(void)
{
  udp_print("Webclient: connected, waiting for data...\n");
}
void
webclient_datahandler(char *data, uint16_t len)
{
  udp_print("Webclient: got %d bytes of data.\n", len);
}
#endif //WEB_CLIENT
