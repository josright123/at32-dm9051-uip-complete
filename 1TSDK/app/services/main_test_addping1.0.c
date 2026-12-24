//=#include "board_def.h"
#include <stdio.h>
#include <stdint.h>

//#include "net_control_config.h"

//#include "eth_packet_if.h"
#include "dm9051.h"
#include "dm9051_hal.h"
#include "hal_system.h"

//void usart_debug_udp_print_setup(void);
//void usart_at_command_trans_setup(void);

#ifdef TEST_DM9051_PING
//#include <string.h>
//#include "timer.h"
#include "uip_arp.h"
//#define CLOCK_SECOND	1000
//#define BSP_SYSTEM_TIMER_INIT()   do { hw_systick_10ms_init(); hw_tmr_10ms_init(); } while(0)
#endif

#define IP_ADDR_MAP(p1,p2,p3,p4)  {((p1) | p2 << 8), ((p3) | p4 << 8)}
#define BUF ((struct uip_eth_hdr *)&uip_buf[0])

#if 0
//// ret: 0 fail, 1 succeed
//int netdev_low_level_config(void)
//{
//	dm9051_info();
//	dm9051_spi_speed_conf();
//	dm9051_conf();
//	dm9051_spi_speed_print();
//	
//	return dm9051_ticks_check();
//}

//uint16_t netdev_low_level_probe(void)
//{
//	uint16_t pid = dm9051_probe();
//	return pid;
//}

//const uint8_t *netdev_low_level_init(const uint8_t *adr, const uint8_t *randadr)
//{
//	//const uint8_t *mac;
//	//dm9051_info();
//	//dm9051_spi_speed_conf();
//	//dm9051_conf();
//	//dm9051_spi_speed_print();
//	const uint8_t *mac = dm9051_init(adr);
//	if (!mac) {
//		mac = dm9051_setup_random(randadr);
//	}
//	return mac;
//	//memcpy(&uip_ethaddr.addr[0], mac, MAC_ADDR_LENGTH); //uip_setethaddr(uip_ethaddr.addr, uip_ethaddr.addr);
//}
#endif

int main(void)
{
	uint16_t pid;
	const uint8_t *mac;
	uint8_t randmac[6];

	//project_clock_init();=
	//hal_system_clock_config();+ //=
	//hal_mcu_delay_init();
	hal_system_clock_config();
	hal_mcu_delay_init();
	
	usart_debug_udp_print_setup();
	hal_mcu_delay_ms(30); //BSP_DELAY_MS(30);
	usart_at_command_trans_setup();
	hal_mcu_delay_ms(30); //BSP_DELAY_MS(30);
	dm9051_conf(); //= netdev_low_level_config();
	conf_log();

	pid = dm9051_probe(); //= netdev_low_level_probe();
	probe_log(pid);

	//=const uint8_t *mac = netdev_low_level_init(eeprom_show.macaddr, randmac);
	//=const uint8_t *mac = netdev_low_level_init(NULL, randmac);
	random_addr(randmac);
	mac = dm9051_init(NULL);
	//mac = NULL; //.test ok
	if (!mac) {
		mac = dm9051_setup_random(randmac);
	}
	init_log(mac);

	//printf("EOT - End of Test\r\n");
	//.BSP_SYSTEM_TIMER_INIT();
	//while (1);
	
	const uip_ipaddr_t ip = IP_ADDR_MAP(192,168,6,100); //NET_IP_ADDR_DEF;
	const uip_ipaddr_t mask = IP_ADDR_MAP(255,255,255,0); //NET_MASK_ADDR_DEF;
	const uip_ipaddr_t gateway = IP_ADDR_MAP(192,168,6,254); //NET_GW_ADDR_DEF;
	
		uip_init();
		uip_arp_init();

		memcpy(uip_ethaddr.addr, mac, sizeof(uip_ethaddr.addr));
		uip_sethostaddr(ip);
		uip_setnetmask(mask);
		uip_setdraddr(gateway);
		ip_log(ip);
			
//	do {
//		struct timer arp_timer;
//		BSP_SYSTEM_TIMER_INIT();
//		timer_set(&arp_timer, CLOCK_SECOND * 10);
//	} while(0);
	
	/* [POLL Mode] */
	while (1) {
		//=netdev_process_rx();
		uip_len = dm9051_rx(&uip_buf[0]);
		if (uip_len > 0)
		{
			if (BUF->type == htons(UIP_ETHTYPE_IP)) {
				uip_arp_ipin();
				uip_input();

				if (uip_len > 0) {
					//=netdev_send_pending_packet();
					uip_arp_out();
					dm9051_tx(&uip_buf[0], uip_len); //low_level_output(); //ethernetif_output();
				}
			} else if (BUF->type == htons(UIP_ETHTYPE_ARP)) {
				uip_arp_arpin();
				if (uip_len > 0) {
					dm9051_tx(&uip_buf[0], uip_len); //low_level_output(); //ethernetif_output();
				}
			}
		}
	}
}
