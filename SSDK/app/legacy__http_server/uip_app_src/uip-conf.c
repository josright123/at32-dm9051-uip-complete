#include <string.h>
#include <stdio.h>
#include "uip.h"

#if TCP_APP_EN
void tcp_conn_list(char *HeadStr, u8_t nConnShow)
{
#if 0
	u8_t c;
	const char *ztcp_state[1+UIP_LAST_ACK] = {
		"UIP_CLOSED",
		"UIP_SYN_RCVD",
		"UIP_SYN_SENT",
		"UIP_ESTABLISHED",
		"UIP_FIN_WAIT_1",
		"UIP_FIN_WAIT_2",
		"UIP_CLOSING",
		"UIP_TIME_WAIT",
		"UIP_LAST_ACK",
	};
	if (HeadStr)
		udp_print("[uip][MAX_CONNECTIONS %d] tcpstateflags list (%s)\r\n", UIP_CONNS, HeadStr);
	else
		udp_print("[uip][MAX_CONNECTIONS %d] tcpstateflags list\r\n", UIP_CONNS);
	for(c = 0; c < UIP_CONNS && c < nConnShow; ++c) {
		u8_t umask = uip_conns[c].tcpstateflags & UIP_TS_MASK;
		/*#define uip_stopped(conn)   ((conn)->tcpstateflags & UIP_STOPPED)*/
		if (uip_conns[c].tcpstateflags & UIP_STOPPED)
			udp_print("[uip] STOPPED ON: uip_conns[%d]->tcpstateflags= 0x%x", c, uip_conns[c].tcpstateflags);
		else
			udp_print("[uip] uip_conns[%d]->tcpstateflags= 0x%x", c, uip_conns[c].tcpstateflags);
		//if (uip_conns[c].tcpstateflags == UIP_CLOSED)
			//udp_print(" UIP_CLOSED");
		//else {
			//if (uip_conns[c].tcpstateflags == UIP_SYN_SENT) udp_print(" UIP_SYN_SENT");
			//else if (uip_conns[c].tcpstateflags == UIP_ESTABLISHED) udp_print(" UIP_ESTABLISHED");
			//else if (uip_conns[c].tcpstateflags) udp_print(" UIP_TCP_CHECKING");
			if (umask <= UIP_LAST_ACK)
				udp_print(" %s", ztcp_state[umask]);
			else 
				udp_print(" UIP_TCP_UNKNOW (check flags = 0x%x !)", uip_conns[c].tcpstateflags);
		//}
		udp_print("\r\n");
	}
#endif
}
#endif
