/*
 * uip_buf_access.h — 共用 uIP buffer 存取巨集
 *
 * 統一 BUF / BUFD / UDPBUFD / UDPBUF / IPBUF 的定義，
 * 取代先前散落在 app_call.c、etherbridge_u2eth.c、
 * etherbridge_core.c 各自重複定義的版本。
 */
#ifndef __UIP_BUF_ACCESS_H__
#define __UIP_BUF_ACCESS_H__

#include "uip.h"
#include "uip_arp.h"

struct ethip_hdr {
	struct uip_eth_hdr ethhdr;
	/* IP header. */
	uint8_t vhl, tos, len[2], ipid[2], ipoffset[2], ttl, proto;
	uint16_t ipchksum;
	uint16_t srcipaddr[2], destipaddr[2];
};

#define BUF			((struct uip_tcpip_hdr *)&uip_buf[UIP_LLH_LEN])
#define BUFD		((u8_t *)&uip_buf[UIP_LLH_LEN + UIP_TCPIP_HLEN])
#define UDPBUFD	((u8_t *)&uip_buf[UIP_LLH_LEN + UIP_IPUDPH_LEN])
#define UDPBUF	((struct uip_udpip_hdr *)&uip_buf[UIP_LLH_LEN])
#define IPBUF		((struct ethip_hdr *)&uip_buf[0])

#endif	/* __UIP_BUF_ACCESS_H__ */
