/**
  **************************************************************************
  * @file     net_state_machine.c
  * @version  v1.0
  * @date     2026-09-10
  * @brief    Network state-machine control flow split from main_control.c
  **************************************************************************
  */
#include "developer_conf.h"
#include "atcommand.h"
#include "net_port_uip_boundary.h"
#include "etherbridge.h"
#include "net_control_config.h"
#include "stdio.h"
#include "uip.h"
#include "dm9051.h"
#include "dm9051_diag_n.h"

//#define DMPLUG_SOFT_MDIX

/* Main network state machine. The flow is intentionally explicit so the
 * READY phase only starts after link, IP, and DHCP setup have completed.
 */
NetState g_net_state = NET_STATE_INIT;
static uint32_t g_link_down_poll_cnt = 0;

void atm_link_state(void)
{
	if (g_net_state >= NET_STATE_LINK_UP) {
		udp_print("[STATE] Ready State\r\n"); //"Link is UP"
		atcmd_resp_cmd("Ready State"); //"Link is UP" //_atm_print("[NET] Link is UP\r\n")
	} else {
		atm_print("\r\n");
		atcmd_resp_cmd("[STATE] Link is DOWN!"); //_atm_print("[NET] Link is DOWN\r\n")
	}
	dm9006_asked_current_duration(); //stage latch
}

static void reset_link_down_poll_counter(void)
{
	g_link_down_poll_cnt = 0;
}

#ifndef DMPLUG_SOFT_MDIX
static void link_up_poll_toggle_init(int state) { atm_print("[SOFT MDIX DISABLE]\r\n"); }
static void link_up_poll_toggle(int state) {}
#else
#define TIMER_RATIO	1 //30
#define MDIX_TOGGLE_BAS	350 //250 to 350
#define MDIX_TOGGLE_MS	(MDIX_TOGGLE_BAS * TIMER_RATIO)
#define MDIX_LOG_MS	(3600 * TIMER_RATIO)
#define MDIX_PHY_REG	20U
#define MDIX_CFG_A	0x810U
#define MDIX_CFG_B	0x830U

static struct timer toggle_timer;
static uint16_t soft_mdix_cfg = MDIX_CFG_A;
static clock_time_t mdix_toggle_log_interval = 0;
static int mdix_toggle_log_counter = 0;
//void dm9051_cspi_phy_write(uint16_t reg, uint16_t value); // in dm9051.c, directly.

static void link_up_poll_toggle_init(int state)
{
	if (state == 0) {
		mdix_toggle_log_counter = 0;
		mdix_toggle_log_interval = 0;
		timer_set(&toggle_timer, MDIX_TOGGLE_MS);
		return;
	}
}

static void link_up_poll_toggle(int state)
{
	#define MDIX_INC ((MDIX_LOG_MS / MDIX_TOGGLE_MS) | 1)

	/* (state == 1), software auto-mdix */
	if (state == 1 && timer_expired(&toggle_timer))
	{
		timer_reset(&toggle_timer);
		dm9051_phy_write(MDIX_PHY_REG, soft_mdix_cfg);
		soft_mdix_cfg = (soft_mdix_cfg & 0x20U) ? MDIX_CFG_A : MDIX_CFG_B; //toggle preparation value!
		mdix_toggle_log_counter ++;
		mdix_toggle_log_interval += MDIX_TOGGLE_MS;
		if ((mdix_toggle_log_counter % MDIX_INC) == 0) {
			atm_print("(software auto-mdix: %d times: log per: %d ms) %x / %d ms\r\n",
				mdix_toggle_log_counter, mdix_toggle_log_interval, soft_mdix_cfg, MDIX_TOGGLE_MS);
			mdix_toggle_log_interval = 0;
		}
	}
}
#endif

static int check_link_down(void)
{
	if (!BSP_NET_GET_LINK_STATUS()) {
		//reset_link_down_poll_counter();
		g_net_state = NET_STATE_LINK_DOWN;
//.		atm_link_state(); //atm_print("[NET] Link is DOWN\r\n");
		udp_connected_old = 0xff; //so debug, show the 'udp_connected'!
		link_up_poll_toggle_init(0);
		return 1;
	}
	return 0;
}

static void check_link_up(void)
{
	if (BSP_NET_GET_LINK_STATUS()) {
		reset_link_down_poll_counter();
		g_net_state = NET_STATE_LINK_UP;
		dm9006_tell_current_duration();
//.		atm_link_state(); //atm_printf("[ATCMD LOG] Link is UP\r\n");
	}
}

int link_down_poll(void)
{
	if (++g_link_down_poll_cnt > LINK_DOWN_POLL_LIMIT) {
		reset_link_down_poll_counter();
		if (check_link_down()) {
			return 1; //break; // Skip packet processing until link is back
		}
	}
	return 0;
}

int link_up_poll(void)
{
	check_link_up();
	if (g_net_state == NET_STATE_LINK_UP) {
		return 1;
	}

	link_up_poll_toggle(1);
	return 0;
}

#if !DHCPC_EN
static struct timer link_wait_timer;
#endif

static void handle_dhcp_timeout(void)
{
#if DHCPC_EN
	if (at_type.dhcpc_mode && dhcpc_apptimer_expired()) {
		udp_printf("[NET] DHCPC Timeout!\r\n");
		atm_print("[ATCMD LOG] DHCPC timeout ------ %lu ms\r\n",
			dhcpc_apptimer_current_interval());
		dhcpc_force_bound();
	}
#endif
}

static char *check_dhcp_bound(void)
{
	char *head = NULL;
#if DHCPC_EN
	if (netdev_is_dhcp_bound()) {
		atm_print("       "
			"------ DHCPC %s ------\r\n",
				netdev_is_dhcp_bound() == DHCP_BOUND_DYNAMIC ? 
				"Succeed" : 
				"Timeout"); 
			//"       ------ DHCPC total %lu ms ------\r\n", dhcpc_apptimer_current_exhaust()
		atm_print("\r\n");
//		dm9006_capture_state_info(); //test.
		head = "DHCPC dhcpc_mode on";
	}
	return head;
#else
	if (timer_expired(&link_wait_timer)) {
		head = "DHCPC NOT defined (static IP)"; //NOT release version should be this way.
	}
	return head;
#endif
}

//=EthernetInit_Done_ready_prompt(head);	
static void ip_ready_info(void)
{
//	extern struct uip_eth_addr uip_ethaddr;	
//	atm_printf("[NET-READY] mac=%02x:%02x:%02x:%02x:%02x:%02x\r\n",
//		uip_ethaddr.addr[0], uip_ethaddr.addr[1], uip_ethaddr.addr[2],
//		uip_ethaddr.addr[3], uip_ethaddr.addr[4], uip_ethaddr.addr[5]);
//		atm_print("[NET-READY] ip= ...
	{
		uip_ipaddr_t ipaddr;
		uip_gethostaddr(ipaddr);
		atm_print("[#IFCONFIG] ip=%d.%d.%d.%d",
			uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr),
			uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr));
		uip_getnetmask(ipaddr);
		atm_print(" mask=%d.%d.%d.%d",
			uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr),
			uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr));
		uip_getdraddr(ipaddr);
		atm_print(" gw=%d.%d.%d.%d\r\n",
			uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr),
			uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr));
	}
}

//static 
void handle_ip_ready(uint8_t show_ipconfig)
{
	netif_set_at_type_addr_u(); //uip_sethostaddr(at_type.hostip);
	if (show_ipconfig)
		ip_ready_info();
}

uint8_t has_bound_ready_flg = FALSE;

static char *has_bound_ready(char *head)
{
	has_bound_ready_flg = TRUE;
	EthernetInit_Start(0, DISPLAY_IPCONFIG);
	//.handle_ip_ready(); already inside EthernetInit_Start_ above
//	.if (at_type.role == ROLE_TCP_SCLIENT) {
//	.	set_timer_tcp_reconnect("boot-reconn"); /* Role 2, Make it re-try if NOT established! */
//	.}

	EthernetInit_Done(); //Added, 20260630 JJ (START-UP INIT)
	tcp_connected_closed = FALSE; //AS WELL as ROLE_TCP_SERVER
	return head;
}

#if DHCPC_EN
void dhcpc_start(void)
{
	//udp_log_putc_result(); //DEBUG
	netdev_dhcp_reset();
	dhcpc_apptimer_set(CLOCK_SECOND * NET_DHCP_TIMEOUT_MS / 1000);
}

void dhcp_init(void)
{
	if (at_type.dhcpc_mode) {
		hal_print("       ------ Starting DHCPC ... ------\r\n");
		dhcpc_start();
	} else {
		dhcpc_force_bound();
	}
}

int dhcpc_wait_bound(void)
{
	if (at_type.dhcpc_mode) {
		char *head;
//		if (link_down_poll())
//			break;
		//.netdev_process_input(); //AS ONLY Polling...
		//.netdev_process_timers();
		handle_dhcp_timeout();
		head = check_dhcp_bound();
		if (head) {
		 //if (head && has_bound_ready(head)) {
			//hal_print("       ------ NETDEV is to dhcpc NET_STATE_READY ... ------\r\n");
			//g_net_state = NET_STATE_READY; //= mark_network_ready
		 //}
			return 1;
		}
	} else {
		if (has_bound_ready("DHCPC dhcpc_mode off")) {
			//hal_print("       ------ NETDEV is to static-ip NET_STATE_READY ... ------\r\n");
			//g_net_state = NET_STATE_READY;
			return 2;
		}
	}
	return 0;
}
#endif

/* NET_STATE_* flow:
 * INIT -> LINK_DOWN -> LINK_UP -> WAIT_IP -> READY
 * All state transitions are consolidated here; each case owns its action
 * and directly assigns g_net_state for the next iteration.
 */
void dhcp_net_loop(void) ////slience dhcp, only
{
	switch (g_net_state) {
	case NET_STATE_INIT:
		link_up_poll_toggle_init(0);
//hal_print("       ------ NETDEV is to NET_STATE_LINK_DOWN ... ------\r\n");
	hal_print("       ------ NETDEV is to check NET_LINK_UPDATION ... ------\r\n");
		g_net_state = NET_STATE_LINK_DOWN;
		break;
	case NET_STATE_LINK_DOWN:
		link_up_poll();
		break;
	case NET_STATE_LINK_UP:
#if DHCPC_EN
hal_print("       ------ NETDEV is to NET_STATE_WAIT_IP ... ------\r\n");
		if (at_type.dhcpc_mode) {
			hal_print("       ------ Starting DHCPC ... ------\r\n");
			//udp_log_putc_result(); //DEBUG
			netdev_dhcp_reset();
			dhcpc_apptimer_set(CLOCK_SECOND * NET_DHCP_TIMEOUT_MS / 1000);
		} else {
			dhcpc_force_bound();
		}
#else
		atm_print("[NET] Waiting for switch port %lu ms to forward...\r\n", NET_LINK_WAIT_MS);
		timer_set(&link_wait_timer, CLOCK_SECOND * NET_LINK_WAIT_MS / 1000);
#endif
		g_net_state = NET_STATE_WAIT_IP;
		break;
		
	case NET_STATE_WAIT_IP:
		if (at_type.dhcpc_mode) {
			char *head;
			if (link_down_poll())
				break;
			netdev_process_input(); //AS ONLY Polling...
			netdev_process_timers();
			handle_dhcp_timeout();
			head = check_dhcp_bound();
			if (head) {
			 //if (head && has_bound_ready(head)) {
hal_print("       ------ NETDEV is to dhcpc NET_STATE_READY ... ------\r\n");
				g_net_state = NET_STATE_READY; //= mark_network_ready
			 //}
			}
		} else {
			if (has_bound_ready("DHCPC dhcpc_mode off")) {
hal_print("       ------ NETDEV is to static-ip NET_STATE_READY ... ------\r\n");
				g_net_state = NET_STATE_READY;
			}
		}
		/* Start the 10s RX logging window */
		if (g_net_state == NET_STATE_READY) {
			rx_log_start(); /* DON'T ELIMINATE THIS LINE, FOR PLAY 10s CAPTURE LOG */
		}
		break;
	case NET_STATE_READY:
		break;
	}
}

void project_net_loop(void)
{
	char *head;

	switch (g_net_state) {
	case NET_STATE_INIT:
		reset_link_down_poll_counter();
		#if 1
		is_license_avail(1); //= show_license()
		#endif
		link_up_poll_toggle_init(0);
		g_net_state = NET_STATE_LINK_DOWN;
		break;

	case NET_STATE_LINK_DOWN:
		link_up_poll();
		break;

	case NET_STATE_LINK_UP:
#if DHCPC_EN
		if (at_type.dhcpc_mode) {
			atm_printf("       ------ Starting DHCPC ... ------\r\n");
			udp_print("[ATCMD LOG] DHCPC dhcpc_init...\r\n");
			//udp_log_putc_result(); //DEBUG
			netdev_dhcp_reset();
			dhcpc_apptimer_set(CLOCK_SECOND * NET_DHCP_TIMEOUT_MS / 1000);
		} else {
			dhcpc_force_bound();
		}
#else
		udp_print("[NET] Waiting for switch port %lu ms to forward...\r\n", NET_LINK_WAIT_MS);
		timer_set(&link_wait_timer, CLOCK_SECOND * NET_LINK_WAIT_MS / 1000);
#endif
		g_net_state = NET_STATE_WAIT_IP;
		break;

	case NET_STATE_WAIT_IP:
		if (at_type.dhcpc_mode) {
			if (link_down_poll())
				break;
			netdev_process_input(); //AS ONLY Polling...
			netdev_process_timers();
			handle_dhcp_timeout();
			head = check_dhcp_bound();
			if (head && has_bound_ready(head)) {
				g_net_state = NET_STATE_READY; //= mark_network_ready
			}
		} else {
			if (has_bound_ready("DHCPC dhcpc_mode off")) {
				g_net_state = NET_STATE_READY;
			}
		}
		/* Start the 10s RX logging window */
		if (g_net_state == NET_STATE_READY) {
			rx_log_start();
			//show_valid_license(); //Added
		}
		break;

	case NET_STATE_READY:
		break;
	}
}
