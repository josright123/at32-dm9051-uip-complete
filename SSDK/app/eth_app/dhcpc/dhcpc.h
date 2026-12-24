#ifndef __SSDK_DHCPC_H__
#define __SSDK_DHCPC_H__

#include "timer.h"
#include "pt.h"

#define SEND_DISCOVER_ORIGINAL_SEC	1
#define SEND_DISCOVER_SLOWER_SEC		2
#define SEND_DISCOVER_SEC						SEND_DISCOVER_ORIGINAL_SEC

struct dhcpc_state {
  struct pt pt;
  char state;
  struct uip_udp_conn *conn;
  struct timer timer;
  u16_t ticks;
  const void *mac_addr;
  int mac_len;
  u8_t serverid[4];
  u16_t lease_time[2];
  u16_t ipaddr[2];
  u16_t netmask[2];
  u16_t dnsaddr[2];
  u16_t default_router[2];
};

void dhcpc_init(const void *mac_addr, int mac_len);
void dhcpc_request(void);
void dhcpc_appcall(void);
void dhcpc_configured(const struct dhcpc_state *s);
void dhcpc_force_bound(void);
void dhcpc_apptimer_set(clock_time_t interval);
int dhcpc_apptimer_expired(void);
clock_time_t dhcpc_apptimer_current_exhaust(void);
clock_time_t dhcpc_apptimer_current_interval(void);

#endif /* __SSDK_DHCPC_H__ */
