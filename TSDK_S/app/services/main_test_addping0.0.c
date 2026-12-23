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

//void hal_print(const char *format, ...)
//{
//	printf(format);
//}

int main(void)
{
	uint16_t pid;
	const uint8_t *mac;
	struct uip_eth_addr ethaddr;
	uip_ipaddr_t ip, mask, gateway;

	hal_system_clock_config();
	usart_debug_udp_print_setup();
	usart_at_command_trans_setup();

	dm9051_conf();
	conf_log();

	pid = dm9051_probe();
	probe_log(pid);

	mac = dm9051_init(NULL);
	mac_log(mac);

	uip_init();
	uip_arp_init();

	//memcpy(ethaddr.addr, mac, sizeof(ethaddr.addr));
    ethaddr.addr[0] = mac[0]; ethaddr.addr[1] = mac[1];
    ethaddr.addr[2] = mac[2]; ethaddr.addr[3] = mac[3];
    ethaddr.addr[4] = mac[4]; ethaddr.addr[5] = mac[5];
	uip_setethaddr(ethaddr);

	uip_ipaddr(&ip, 192, 168, 6, 100);
	uip_ipaddr(&mask, 255, 255, 255, 0);
	uip_ipaddr(&gateway, 192, 168, 6, 1);
	uip_sethostaddr(ip);
	uip_setnetmask(mask);
	uip_setdraddr(gateway);
	ip_log(ip);
	
	hw_systick_10ms_init();			/* SysTick 10 ms */
	
  //#if APP_DM9006_RAW_CAPTURE//#endif
//.1	dm9006_asked_current_duration(); //stage latch
// 	printf("NEXT - Ping the ICMP Test\r\n");
	
	while (1) {
		uip_len = dm9051_rx(uip_buf);

//#if APP_DM9006_RAW_CAPTURE//#endif
//.2		if (dm9006_capture_matches(uip_buf, uip_len, uip_len)) { //dummy now, no check now
//		  dm_reserve_input_hexdump(uip_buf, uip_len); //'uip_buf'
//		}
//#if APP_DM9006_RAW_CAPTURE//#endif
//.3		if (dm9006_capture_poll(atp_mstick())) {
//			ip_log(ip);
//		}
			
		if (uip_len > 0) {
			if (BUF->type == htons(UIP_ETHTYPE_IP)) {
				uip_arp_ipin();
				uip_input(); 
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
	}
}
