#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "uip_arp.h"

#include "dm9051.h"
#include "hal_system.h"

#include "net_control_config.h"
#include "clock-arch.h"
#include "dm9051_diag_n.h"

#define BUF ((struct uip_eth_hdr *)&uip_buf[0])

int main(void)
{
    //int i;
	uint16_t pid;
	const uint8_t *mac;
	struct uip_eth_addr ethaddr;
	uip_ipaddr_t ip, mask, gateway;
	//struct timer periodic_timer, arp_timer;

	hal_system_clock_config();
	//hal_mcu_delay_init();
	usart_debug_udp_print_setup();
	//hal_mcu_delay_ms(30);
	usart_at_command_trans_setup();
	//hal_mcu_delay_ms(30);
//	hal_sw_delay_init(); //hal_system_delay_init(); //project_delay_init();

	dm9051_conf();
	conf_log();
	pid = dm9051_probe();
	probe_log(pid);
	printf("MOT - End of Test\r\n");
	//while (1);
	mac = dm9051_init(NULL);
	#if 0
	timer_set(&periodic_timer, CLOCK_SECOND / 2);
	timer_set(&arp_timer, CLOCK_SECOND * 10);
	#endif
	uip_ipaddr(&ip, 192, 168, 6, 100);
	uip_ipaddr(&mask, 255, 255, 255, 0);
	uip_ipaddr(&gateway, 192, 168, 6, 254);

	uip_init();
	uip_arp_init();

	memcpy(ethaddr.addr, mac, sizeof(ethaddr.addr));
	uip_setethaddr(ethaddr);

	uip_sethostaddr(ip);
	uip_setnetmask(mask);
	uip_setdraddr(gateway);
	mac_log(mac);
	ip_log(ip);
	
	//rx_log_start(); //monitoring...
	hw_systick_10ms_init();
	
  //#if APP_DM9006_RAW_CAPTURE//#endif
	dm9006_asked_current_duration(); //stage latch
	printf("NEXT - Ping the ICMP Test\r\n");
	
	while (1) {
		uip_len = dm9051_rx(uip_buf);

//#if APP_DM9006_RAW_CAPTURE//#endif
		if (dm9006_capture_matches(uip_buf, uip_len, uip_len)) { //dummy now, no check now
		  dm_reserve_input_hexdump(uip_buf, uip_len); //'uip_buf'
		}
//#if APP_DM9006_RAW_CAPTURE//#endif
		if (dm9006_capture_poll(atp_mstick())) {
			ip_log(ip);
		}
			
		if (uip_len > 0) {
	//		rx_log_acc(0, 1); //recv 1 packet //monitoring...
	//		rx_log(0); //0 meanless, time monitor  //monitoring...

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
		#if 0
		else if (timer_expired(&periodic_timer)) {
			timer_reset(&periodic_timer);
			#if 0
			for (i = 0; i < UIP_CONNS; ++i) {
					uip_periodic(i);
					if (uip_len > 0) {
						uip_arp_out();
						dm9051_tx(&uip_buf[0], uip_len); //=ethernetif_output();
					}
				}
			#endif
			#if 0
			#if UIP_UDP
			for (i = 0; i < UIP_UDP_CONNS; ++i) {
				uip_udp_periodic(i);
				if (uip_len > 0) {
					uip_arp_out();
					dm9051_tx(&uip_buf[0], uip_len); //=ethernetif_output();
				}
			}
			#endif
			#endif
			if (timer_expired(&arp_timer)) {
				timer_reset(&arp_timer);
				uip_arp_timer();
			}
		}
		#endif
	}
}
