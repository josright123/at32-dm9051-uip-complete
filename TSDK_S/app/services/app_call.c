//#include "includes.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

//#include "uip.h"
//#include "uip_buf_access.h"

//#include "developer_conf.h"
//#include "main_control.h" //"developer_conf.h"
//#include "atcommand.h"

//#include "etherbridge.h"
//#include "trans_level.h"

//#include "httpd.h"
//#include "udp_echo.h"
//#include "udp_log.h"

//#include "dm9051.h"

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

//	if ((at_type.role == ROLE_TCP_SERVER && uip_conn->lport == HTONS(at_type.t_lport)) ||
//	    ((at_type.role == ROLE_TCP_DCLIENT || at_type.role == ROLE_TCP_SCLIENT) &&
//             (uip_conn->rport == HTONS(at_type.tcp_rport)) &&
//              uip_ipaddr_cmp(uip_conn->ripaddr, at_type.tcp_raddr))) {
//		tcp_bridge_appcall();
//	}
}

//void udp_appcall(void)
//{
//}

/* =========================================================================
 * DNS / init lifecycle helpers
 * ========================================================================= */
//void dns_client_init(void)
//{
//	resolv_init();
//	resolv_conf();
//	resolv_query(at_type.dns_srvname);
//}

//static void resolv_found_handle_not_found(char *name)
//{
//}

//static void resolv_found_handle_found(char *name, uint16_t *ipaddr)
//{
//}

//void
//resolv_found(char *name, uint16_t *ipaddr)
//{
//}

//#ifdef WEB_CLIENT
//void
//smtp_done(unsigned char code)
//{
//  udp_print("SMTP done with code %d\n", code);
//}
//void
//webclient_closed(void)
//{
//  udp_print("Webclient: connection closed\n");
//}
//void
//webclient_aborted(void)
//{
//  udp_print("Webclient: connection aborted\n");
//}
//void
//webclient_timedout(void)
//{
//  udp_print("Webclient: connection timed out\n");
//}
//void
//webclient_connected(void)
//{
//  udp_print("Webclient: connected, waiting for data...\n");
//}
//void
//webclient_datahandler(char *data, uint16_t len)
//{
//  udp_print("Webclient: got %d bytes of data.\n", len);
//}
//#endif //WEB_CLIENT
