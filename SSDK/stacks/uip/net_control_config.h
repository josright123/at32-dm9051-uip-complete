#ifndef __NET_CONTROL_CONFIG_H__
#define __NET_CONTROL_CONFIG_H__

#include "uip.h"

#define LINK_DOWN_POLL_LIMIT	25000U
#define RX_READY_BOOT_STAGE_COUNT	(LINK_DOWN_POLL_LIMIT * 3U)

#define NET_DHCP_TIMEOUT_MS	5000U
#define NET_LINK_WAIT_MS	50U

//void _system_clock_config(void);
void conf_log(void);
void probe_log(uint16_t pid);
void mac_log(const uint8_t *mac);
void random_addr(uint8_t *randmac);
void ip_log(const uip_ipaddr_t ip);

#endif /* __NET_CONTROL_CONFIG_H__ */
