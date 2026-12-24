#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "uip.h"
#include "udp_echo.h"
#include <stddef.h>
#include "developer_conf.h"
#include "trans_level.h"
#include "atcommand.h"
#include "appcommand.h"
#include "uip_buf_access.h"
//#include "main_control.h"

#define ECHO_ADDR	IP_ADDR_MAP(0, 0, 0, 0)
	
const EtherBridge_t udp_command_chat = {
	ECHO_ADDR,
	7,
	0
};

struct uip_udp_conn *echo_conn = NULL;

extern void uip_arp_update(uint16_t *ipaddr, struct uip_eth_addr *ethaddr);

void udp_echo_init(void)
{
    //struct uip_udp_conn *echo_conn;
	if (echo_conn)
		return;
	echo_conn = udp_client_type(&udp_command_chat);
	if (echo_conn) {
		echo_conn->appstate.udp_conn_name = udp_udpconn_name[1]; //"udp_echo_establish";
		echo_conn->appstate.udpapp.bridge.to_show_udp_new = 0; //keep 0
		rotate_random_and_show(udp_udpconn_name[1]);
	}
	//return xx;
//    struct uip_udp_conn *echo_conn = _uip_udp_new((uip_ipaddr_t *)&_udp_command_chat.ip_addr, _udp_command_chat.rport); 
//    if(echo_conn != NULL) {
//		uip_udp_bind(echo_conn, HTONS(_udp_command_chat.lport)); //7
//		echo_conn->appstate.udp_conn_name = udp_udpconn_name[1]; //"udp_echo_establish";
//		rotate_random_and_show(udp_udpconn_name[1]);
//    }
}

void net_show_udp_echo(void)
{
	net_ctrl_udp_connect(echo_conn);
}

/* udp server, listen local-port = HTON(7),
 * When receive payload, send echo with local-port (packet's IN)
 * and remote-port HTON(7)
 */
void at_command_handler(char *tmpstr);
extern char *g_atcmd_ptr;
extern char g_atcmd_report_buf[SEND_UDP_RESP_COMMAND_SIZE]; //[256];

extern char *g_atcmd_udp_reply_ptr;
extern int g_atcmd_udp_reply_len;
extern int g_atcmd_udp_reply_len_want;

static const char *echo_rest_ptr;
static int echo_rest_len;

static void udp_echo_send_chunk(const char *p, int len)
{
	int n = (len > UDP_REPLY_MAX_PAYLOAD) ? UDP_REPLY_MAX_PAYLOAD : len;

	uip_send((char *)p, n);
	echo_rest_ptr = p + n;
	echo_rest_len = len - n;
}

void udp_echo_appcall(void)
{
	if (uip_poll()) {
		if (echo_rest_len > 0) {
			udp_echo_send_chunk(echo_rest_ptr, echo_rest_len);
		}
		return;
	}

	if (uip_newdata()) {
		echo_rest_len = 0;
		#if 1
		#ifdef UPDATE_UDP
		/* Update in the half way !!
		 */
		//uip_udp_conn->ripaddr
		//uip_udp_conn->lport
		//uip_udp_conn->rport
		 uip_udp_conn->rport = UDPBUF->srcport;
		//uip_udp_conn->lport : kept
		 uip_ipaddr_copy(&uip_udp_conn->ripaddr, IPBUF->srcipaddr);
		uip_udp_conn->appstate.udp_conn_name = udp_udpconn_name[11]; //"udp_udpconn_name";
//		uip_udp_conn->appstate.udpapp.bridge.to_show_udp_new = 1;
		uip_arp_update(IPBUF->srcipaddr, &IPBUF->ethhdr.src);
		#endif
		#endif

		/* Ensure null termination for string parsing */
		if (uip_datalen() < UIP_APPDATA_SIZE) {
			((char *)uip_appdata)[uip_datalen()] = '\0';
		} else {
			((char *)uip_appdata)[UIP_APPDATA_SIZE - 1] = '\0';
		}
		g_atcmd_ptr = strtok((char *)uip_appdata, " \r\n");
		//int len = strlen(g_atcmd_ptr);
		//dump_data1((uint8_t *) g_atcmd_ptr, len+1);
		#if 1
		//Change to-use: _g_atcmd_udp_reply_ptr, g_atcmd_udp_reply_len, ...
		g_atcmd_udp_reply_ptr = g_atcmd_report_buf; //(char *)uip_appdata;
		g_atcmd_udp_reply_len = 0;
		#endif
		if (g_atcmd_ptr != NULL) {
			at_command_handler(g_atcmd_ptr);
		}
		#if 1
		if (g_atcmd_udp_reply_len > 0) {
			udp_echo_send_chunk(g_atcmd_udp_reply_ptr, g_atcmd_udp_reply_len);
		}
		g_atcmd_udp_reply_ptr = NULL;

		/* final check */
		atm_print("(echo print want %d, send %d)\r\n", g_atcmd_udp_reply_len_want, g_atcmd_udp_reply_len);
		g_atcmd_udp_reply_len_want = 0;
		#endif
	}
}
