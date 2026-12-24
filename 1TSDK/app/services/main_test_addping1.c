#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "dm9051.h"
#include "hal_system.h"

#include "uip_arp.h"
//#include "developer_conf.h"
#include "net_control_config.h"
#if DHCPC_EN | 1
#include "main_control.h"
#endif
//#include "developer_common_local.h"
#include "net_port_uip_boundary.h"
void echo_init_and_udp_print_init(uint8_t show_ipconfig); //"etherbridgr.h"
uint32_t dm9006_asked_current_duration(void); //#include "dm9051_diag_n.h"
int dm9006_capture_poll(uint32_t now); //#include "trans_level.h"
void net_stat_hostip(void);

#define BUF ((struct uip_eth_hdr *)&uip_buf[0])
	
extern struct timer periodic_timer, arp_timer;

int main(void)
{
	uint16_t pid;
	const uint8_t *mac;
	uip_ipaddr_t ip, mask, gateway;

	hal_system_clock_config();
	usart_debug_udp_print_setup();
	usart_at_command_trans_setup();
	project_delay_init();

	//.hw_systick_10ms_init();
	dm9051_conf();
	conf_log();
	pid = dm9051_probe();
	probe_log(pid);

	mac = dm9051_init(NULL);
	if (!mac) {
		uint8_t randmac[6];
		random_addr(randmac);
		mac = dm9051_setup_random(randmac);
	}
	//.mac_log(mac);
	
	/* essential for uip-periodic
	 */
	//.hw_systick_10ms_init();
	timer_set(&periodic_timer, CLOCK_SECOND / 2);
	timer_set(&arp_timer, CLOCK_SECOND * 10);
#if 1
	//udp_log_init()
#endif

	uip_ipaddr(&ip, 192, 168, 6, 100);
	uip_ipaddr(&mask, 255, 255, 255, 0);
	uip_ipaddr(&gateway, 192, 168, 6, 254);

	uip_init();
	uip_arp_init();
	memcpy(uip_ethaddr.addr, mac, sizeof(uip_ethaddr.addr));
	uip_sethostaddr(ip);
	uip_setnetmask(mask);
	uip_setdraddr(gateway);
	mac_log(mac);
	ip_log(ip);

/* further test, web 
 */
#ifdef HTTP_SERVER_SUPPORT
	httpd_init();
#endif //HTTP_SERVER_SUPPORT

#if DHCPC_EN
//dhcp_client_init();
	g_net_state = NET_STATE_INIT;
	dhcpc_preset_ifconfig(ip, mask, gateway);
	dhcp_net_set_mode(DHCPC_EN); //set 0, will become static-ip..
	//hal_print("       ------ NETDEV is to NET_STATE_WAIT_IP ... ------\r\n");
	//dhcp_init(); //very early
#else
//static_ip_ready();
	g_net_state = NET_STATE_READY;
	hal_print("       ------ NETDEV preset to static-ip NET_STATE_READY ... ------\r\n");

	echo_init_and_udp_print_init(DISPLAY_IPCONFIG); //#if 1 //#endif
	//"stage latch [Essential to trigger to start effecting dm9006_capture_poll()]"
	dm9006_asked_current_duration(); //#if 1 //#endif
#endif

	rx_log_start(); //monitoring...
	hw_systick_10ms_init();

	while (1) {
		#if DHCPC_EN
		if ((g_net_state == NET_STATE_WAIT_IP ||
		     g_net_state == NET_STATE_READY) &&
		    link_down_poll()) {
			continue;
		}
		//dhcp_net_loop(); //::project_partial_steps //.project_net_loop(); to do
//	=dhcp_discover_loop();
		switch (g_net_state) {
			case NET_STATE_INIT:
				//link_up_poll_toggle_init(0);
				//hal_print("       ------ NETDEV is to check NET_LINK_UPDATION ... ------\r\n");
				g_net_state = NET_STATE_LINK_DOWN;
				break;
			case NET_STATE_LINK_DOWN:
				link_up_poll();
				break;
			case NET_STATE_LINK_UP:
				hal_print("       ------ NETDEV is to NET_STATE_WAIT_IP ... ------\r\n");
				g_net_state = NET_STATE_WAIT_IP;
				dhcp_init(); //very early
				break;
				
			case NET_STATE_WAIT_IP:
				switch (dhcpc_wait_bound()) {
					case 1:
						hal_print("       ------ NETDEV is to dhcpc NET_STATE_READY ... ------\r\n");
						g_net_state = NET_STATE_READY;
						break;
					case 2:
						hal_print("       ------ NETDEV is to static-ip NET_STATE_READY or ... ------\r\n");
						g_net_state = NET_STATE_READY;
						break;
				}
				if (g_net_state == NET_STATE_READY) {
					echo_init_and_udp_print_init(DISPLAY_IPCONFIG); //#if 1 //#endif
					//"stage latch [Essential to trigger to start effecting dm9006_capture_poll()]"
					dm9006_asked_current_duration(); //#if 1 //#endif
				}
				break;
			//case NET_STATE_READY:
			//	break;
		}
		#endif
		
		if (g_net_state == NET_STATE_WAIT_IP || g_net_state == NET_STATE_READY) {
				//= partial of 'project_ready_loop()'
				uip_len = dm9051_rx(uip_buf);
				
		//#if APP_DM9006_RAW_CAPTURE//#endif
				if (dm9006_capture_matches(uip_buf, uip_len, uip_len)) { //dummy now, no check now
				  dm_reserve_input_hexdump(uip_buf, uip_len); //'uip_buf'
				}
		//#if APP_DM9006_RAW_CAPTURE//#endif
				if (dm9006_capture_poll(atp_mstick()))
					net_stat_hostip(); //for easy in read ip in test

				if (uip_len > 0) {
					rx_log_acc(0, 1); //recv 1 packet //monitoring...
					rx_log(0); //0 meanless, time monitor  //monitoring...

					if (BUF->type == htons(UIP_ETHTYPE_IP)) {
						uip_arp_ipin();
						uip_input(); /* uip_input() handle the frames */ 
						if (uip_len > 0) {
							uip_arp_out();
							dm9051_tx(uip_buf, uip_len);
						}
					} else if (BUF->type == htons(UIP_ETHTYPE_ARP)) {
						uip_arp_arpin();
						if (uip_len > 0) {
							dm9051_tx(uip_buf, uip_len);
						}
					}
				}
		} //if .READY
		if (g_net_state == NET_STATE_WAIT_IP || g_net_state == NET_STATE_READY) {
			//=netdev_process_timers();
			if (timer_expired(&periodic_timer)) {
				//int sending;
				timer_reset(&periodic_timer);
				//sending = do_uip_periodic(); =
				//{
				int i; //sending = 0;
				for (i = 0; i < UIP_CONNS; ++i) {
						uip_periodic(i);
						if (uip_len > 0) {
							//netdev_send_pending_packet();=
							if (uip_len > 0) {
								uip_arp_out();
								dm9051_tx(&uip_buf[0], uip_len); //=ethernetif_output();
							}
							//sending = 1;
						}
					}
				#if UIP_UDP
					for (i = 0; i < UIP_UDP_CONNS; ++i) {
						uip_udp_periodic(i);
						if (uip_len > 0) {
							//netdev_send_pending_packet();=
							if (uip_len > 0) {
								uip_arp_out();
								dm9051_tx(&uip_buf[0], uip_len); //=ethernetif_output();
							}
							//sending = 1;
						}
					}
				#endif
				//}
				if (timer_expired(&arp_timer)) {
					timer_reset(&arp_timer);
					uip_arp_timer();
				}
			}
		} //if .READY
	}
}
