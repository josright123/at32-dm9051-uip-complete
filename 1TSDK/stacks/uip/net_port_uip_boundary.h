#ifndef __NET_PORT_UIP_BOUNDARY_H__
#define __NET_PORT_UIP_BOUNDARY_H__

#include <stdint.h>
#include "uip.h"

/* Centralized DHCP bound states (keeps legacy semantics 0/1/2). */
typedef enum {
    DHCP_BOUND_NONE = 0,     /* not bound yet */
    DHCP_BOUND_DYNAMIC = 1,  /* bound by DHCP */
    DHCP_BOUND_FORCED = 2    /* forced/static fallback */
} dhcp_bound_state_t;

/*
 * netconf_uip.c ownership:
 * - board/AT config handoff to uIP addresses
 * - MAC source selection and low-level MAC init strategy
 * - link status probing and DHCP bound state glue
 */
void netif_set_at_type_addr_u(void);
//int uip_link_init(void);
void atm_link_state(void);
int link_down_poll(void);
int link_up_poll(void);

#if DHCPC_EN
int netdev_is_dhcp_bound(void);
void netdev_dhcp_reset(void);
void dhcpc_force_bound(void);
#endif

/*
 * net_port_uip_runtime.c ownership:
 * - runtime init of timers/uIP/ARP/keepalive
 * - RX/TX frame path and protocol dispatch
 * - periodic timers and app flush path
 * - IRQ-ready and IRQ-complete handling
 */
void tapdev_init(void);
void tapdev_send(void);
err_t ethernetif_output(void);
uint16_t netdev_process_rx(void);
void netdev_process_rx_poll_simu(void);
void netdev_process_rx_new(void);
void netdev_interrupt(int by_irq);
void netdev_process_timers(void);
void netdev_flush_tx_app(void);

void rx_log(int nRx);
void rx_log_acc(int by_irq, int nRx);
void rx_log_start(void);

#endif /* __NET_PORT_UIP_BOUNDARY_H__ */
