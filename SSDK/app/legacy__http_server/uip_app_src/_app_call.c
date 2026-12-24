//#include "includes.h"
#include <stdio.h>
#include "uip.h"
#include "atcommand.h"
#include "etherbridge.h"

#if 0
	//#include "app_call.h"
	#include "tcp_app.h"
	#include "udp_app.h"
#endif

#include "developer_conf.h"
#if UDP_LOG_EN
#include "udp_log.h"
#endif

void tcp_appcall(void)
{
	/* Local Port */
	switch(uip_conn->lport)
	{
		#if WEB_EN
		case HTONS(80):
			httpd_appcall();
			break;
		#endif
		case HTONS(5100):
			debug_appcall("[Listen 5100]");
#if 0
			tcp_client_server_appcall();
#endif
			break;
		case HTONS(5001):
			debug_appcall("[Listen 5001]");
			break;
		default:
			break;
	}
	/* Remote Port */
	switch(uip_conn->rport)
	{
		case HTONS(5002):
			debug_appcall("[TCP.Client rport 5002]");
#if 0
			tcp_client_server_appcall();
#endif
			debug_appcall_after("[TCP.to rport 5002]");
			break;
		default:
			break;
	}
}

#if UIP_UDP
void udp_appcall(void)
{
	if((uip_udp_conn->lport == HTONS(at_type.u_lport)) || (uip_udp_conn->rport == HTONS(at_type.udp_rport))){
		udp_bridge_appcall();
	}

	/* UDP Remote Port (67/68 = DHCP) */
	switch (uip_udp_conn->rport) {
	#if DHCPC_EN
		case HTONS(67):
			dhcpc_appcall();
			break;
	#endif

	case HTONS(53):
		resolv_appcall();
		break;

	default:
		break;
	}
	/* UDP Local Port */
	switch (uip_udp_conn->lport) {
		case HTONS(1600):
			printf("udp_recv listenport %d\r\n", 1600);
#if 0
			udp_recv_appcall();
#endif
			break;
		case HTONS(1800):
			break;
		case HTONS(51000):
#if UDP_LOG_EN
			udp_log_appcall();
#endif
			break;
		default:
			break;
	}
}
#endif
