/**
  **************************************************************************
  * @file     netconf_uip.c
  * @file     netdev_uip.c (This is also good for naming the this source implement file)
  * @version  v1.0
  * @date     2026-06-08
  * @brief    uIP network port layer configuration
  **************************************************************************
  */

/* =========================================================================
 * Section 1: Includes & Macros
 * ========================================================================= */
#include "board_def.h"
#include "developer_conf.h" //#include "eth.h"
#include "atcommand.h"
#include "net_port_uip_boundary.h"
#include "string.h"
#include "uip.h"
#include "uip_arp.h"
// todo ... app_call.h (check any where send discover~)

#include "dm9051.h"

#define DM_PLAT_TYPE    IF_PLAT_UIP
#include "plat.h"

//
// DEF_AUTO_LAYER_MAC = 1 in .uvprojx
//

#ifndef DEF_EFUSE_MAC
#define DEF_EFUSE_MAC	1
#endif //DEF_EFUSE_MAC

/* =========================================================================
 * Section 2: Global Variables
 * ========================================================================= */
/*
 * Time-state ownership intentionally stays in the board/system clock layer.
 * netconf_uip.c is the target-specific uIP adapter, not the owner of the
 * runtime timer globals used by the MCU board and clock-arch module.
 */
struct ethernetif {
  struct eth_addr *ethaddr;
  int unused;
};

//int validate_macaddr(const uint8_t *adr);


uip_ipaddr_t HOST_IP;
uip_ipaddr_t GW_IP;
uip_ipaddr_t MASK_IP;

/* Static IP definitions (migrated from netconf_main.c) */


/* =========================================================================
 * Section 3: MAC & Network Configuration
 * ========================================================================= */



int dm9051_read_eeprom_mac(void)
{
    return 0;
}

int cpu_read_flash_mac(void)
{
    return 0;
}

/*
 * Target-specific adapter boundary:
 *  - the shared uIP stack stays in SDK/src/... and is not the owner of board
 *    binding state; the MH2203 port owns only the hardware-specific glue.
 *  - main_control.c drives the lifecycle of DHCP, timer, and link transitions.
 */
#if DHCPC_EN
static dhcp_bound_state_t g_dhcp_bound = DHCP_BOUND_NONE;

void dhcpc_preset_ifconfig(const uip_ipaddr_t ip,
			   const uip_ipaddr_t mask,
			   const uip_ipaddr_t gateway)
{
    uip_ipaddr_copy((at_type.hostip), ip);
    uip_ipaddr_copy((at_type.hostmask), mask);
    uip_ipaddr_copy((at_type.hostgw), gateway);
}

void dhcpc_configured(const struct dhcpc_state *s)
{

    // Store assigned IPs for display
//    uip_ipaddr_copy(at_type.hostip, s->ipaddr); //uip_ipaddr_copy(HOST_IP, s->ipaddr);
//    uip_ipaddr_copy(at_type.hostmask, s->netmask); //uip_ipaddr_copy(MASK_IP, s->netmask);
//    uip_ipaddr_copy(at_type.hostgw, s->default_router); //uip_ipaddr_copy(GW_IP, s->default_router);
		dhcpc_preset_ifconfig(s->ipaddr,
			s->netmask,
			s->default_router);
    //(at_type.hostip)(at_type.hostgw)(at_type.hostmask) are changed ready 
    
    g_dhcp_bound = DHCP_BOUND_DYNAMIC;
	netif_set_at_type_addr_u(); //quick set to uip, immediatly
}

void dhcpc_force_bound(void)
{
    g_dhcp_bound = DHCP_BOUND_FORCED;
	netif_set_at_type_addr_u(); //quick set to uip, immediatly
}
#endif

#if DHCPC_EN
//dhcp_bound_state_t netdev_get_dhcp_bound_state(void)
//{
//    return g_dhcp_bound;
//}

int netdev_is_dhcp_bound(void)
{
    return (int)g_dhcp_bound;
}

void netdev_dhcp_reset(void)
{
    uip_ipaddr_t addr;

    g_dhcp_bound = DHCP_BOUND_NONE;
    uip_ipaddr(addr, 0, 0, 0, 0);
    uip_sethostaddr(addr);
    dhcpc_init(&uip_ethaddr, 6); // Re-initialize DHCP on link up
}
#endif

//static void netif_ip_addr_u(void)
//{
//    //uip_ipaddr_copy(HOST_IP, config->ip_addr);
//    //uip_ipaddr_copy(GW_IP, config->gateway);
//    //uip_ipaddr_copy(MASK_IP, config->net_mask);
//}

void netif_set_at_type_addr_u(void)
{
    /*
     * This is the target-specific handoff from AT/config state into the uIP
     * runtime addresses. The shared stack does not own the app-level config
     * object; this port layer owns the translation from board config to uIP.
     */
    uip_ipaddr_copy(HOST_IP, (at_type.hostip));
    uip_ipaddr_copy(GW_IP, (at_type.hostgw));
    uip_ipaddr_copy(MASK_IP, (at_type.hostmask));

    uip_sethostaddr(HOST_IP);
    uip_setdraddr(GW_IP);
    uip_setnetmask(MASK_IP);
}

/* =========================================================================
 * Section 4: Stack Initialization
 * ========================================================================= */
//uint8_t eth_netif_linkup = 0;

//int uip_link_init(void)
//{
//    uint16_t nsr = net_link_update();
//    int link_up = (nsr & NSR_LINKST) ? 1 : 0;
//    //eth_netif_linkup = link_up;
////    dm9051_set_link_flags(link_up, nsr);
//    return link_up;
//}

/* Runtime I/O and periodic loops were split to net_port_uip_runtime.c. */
