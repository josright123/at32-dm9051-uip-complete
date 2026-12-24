#ifndef __SSDK_UIP_KEEPALIVE_DATA_H__
#define __SSDK_UIP_KEEPALIVE_DATA_H__

//#include <stdint.h>
//#include "main_control.h"


//#if defined(CFG_TCP_APP_ENABLE) || defined(CFG_UDP_APP_ENABLE)
#if 1
#define BRIDGE_CLOSE_NONE	0
#define BRIDGE_CLOSE_FIN	1
#define BRIDGE_CLOSE_RST	2

struct bridge_conn_state {
	/* TCP track
	 */
	uint8_t close_pending; /* is _close_pending */
	uint8_t ka_probe_cnt;
	uint32_t ka_last_rx_ms;
	uint32_t ka_probe_ms;
	uint8_t newdata_cp; /* _cp is _close_pending */
	/* UDP track
	 */
	uint8_t to_show_udp_new; /* when uip_newdata(), created in handle_udp_bridge_role3_ra255_appcall,
	   shown in handle_udp_bridge_role45_appcall */
	/* Data track
	 */
	uint8_t trans_usart_in;
	uint8_t trans_ether_in;
};
#endif
//#endif

#endif /* __SSDK_UIP_KEEPALIVE_DATA_H__ */
