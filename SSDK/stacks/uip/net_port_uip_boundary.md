# netconf_uip Interface Boundary

This note documents the split boundary for the active MH2203 uIP port.

## Goal

Keep behavior unchanged while making ownership explicit:
- netconf_uip.c: configuration and link-state glue
- net_port_uip_runtime.c: runtime packet and timer execution

## Ownership Map

### netconf_uip.c owns
- DHCP bound state bridge (g_dhcp_bound and related APIs)
- AT/config to uIP IP/mask/gateway handoff
- MAC initialization strategy and source selection
- Physical link probe API used by control-plane

Main functions:
- netif_set_at_type_addr_u
- netdev_low_level_init
- uip_link_init
- netdev_is_dhcp_bound / netdev_dhcp_reset / dhcpc_force_bound (when DHCPC_EN)

### net_port_uip_runtime.c owns
- uIP/ARP/keepalive runtime initialization (tapdev_init)
- RX packet pull, protocol dispatch, and TX response path
- periodic timer tasks (TCP/UDP periodic + ARP timer)
- IRQ-ready/complete path for DM9051 processing loop

Main functions:
- tapdev_init
- netdev_process_rx
- netdev_process_timers
- netdev_flush_tx_app
- netdev_rx_ready / netdev_rx_complete
- ethernetif_input / ethernetif_output / tapdev_send

## Call Direction

- main_control and split control modules call runtime APIs for processing loops.
- net_state_machine calls config/link APIs for DHCP/link transitions.
- netconf_uip.c does not execute periodic RX/TX loops after this split.

## Contract Header

Use net_port_uip_boundary.h as the single boundary declaration file for this split.
It complements legacy declarations in developer_conf.h and keeps ownership easy to audit.

## Build Note

Keil project file list must include both sources:
- stacks/uip/netconf_uip.c
- stacks/uip/net_port_uip_runtime.c
