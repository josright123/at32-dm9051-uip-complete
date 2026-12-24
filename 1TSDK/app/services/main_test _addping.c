#include "developer_conf.h"
#include "atcommand.h"
#include "board_def.h"
#include "eth_packet_if.h"
#include "dm9051.h"
//#include "dm9051_hal.h"
#include "net_port_uip_boundary.h"
#include "trans_level.h"

#ifdef TEST_DM9051_PING
#include <string.h>
#include "timer.h"
#include "uip_arp.h"
#endif

boolean boot_start = TRUE;
struct uip_conn *active_tcp_tcpconn;
struct uip_udp_conn *active_udp_tcpconn;

void usart_debug_udp_print_setup(void);
void usart_at_command_trans_setup(void);

int main(void)
{
	project_clock_init();
	usart_debug_udp_print_setup();
	BSP_DELAY_MS(30);
	printf("POWER-ON - System...\r\n");
	usart_at_command_trans_setup();
	BSP_DELAY_MS(30);
	print_atm_setup("[POWER-ON].system");
	print_resp_boot();

//=.BSP_SYSTEM_TIMER_INIT();
//= project_low_level_init();
//=	project_low_level_init();
	netdev_low_level_config();
	
	uint32_t apb2clk, spi_div;
	apb2clk = dm9051_spi_busclk(); //hhhal_403a_spi_speed_apb2();
	spi_div = dm9051_spi_divclk(); //hhhal_403a_spi_speed_clkdiv(spi_x);

	hal_print("\r\n");
	hal_print("+$\r\n");
	if (spi_div) {
		uint32_t spi_hz = apb2clk / spi_div;
		hal_print("+$ [DRIVER %s] SPI CLK: PCLK2_Frequency %lu MHz / %lu = SPI %lu.%03lu MHz\r\n",
			//hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE),
			//hal_transport_info(HAL_TRANSPORT_INFO_INSTANCE),
			PROJECT_MCU_NAME,
			(unsigned long)(apb2clk / 1000000),
			(unsigned long)spi_div,
			(unsigned long)(spi_hz / 1000000),
			(unsigned long)((spi_hz % 1000000) / 1000));
	} else {
		hal_print("+$ [DRIVER %s] SPI bit-bang speed requires measurement\r\n",
			//hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE)
			//hal_transport_info(HAL_TRANSPORT_INFO_INSTANCE)
			PROJECT_MCU_NAME
			);
	}
	hal_print("+$\r\n");
	hal_print("\r\n");

	uint16_t pid;
	pid = netdev_low_level_probe();
	if (pid == 0x9051) {
		hal_print("DM9051 found: %04x\r\n", pid);
	} else {
		hal_print("DM9051 not found: %04x\r\n", pid);
		//.dm9051_force_stop();
		while (1)
		  ; /* System halt — DM9051 not found */
	}
	
	typedef enum { DM9051_REV = 0, DM9051A_REV = 1 } Rev_Type;
	#define tapdev DM9051_REV
	
	/* random to chip */
	uint8_t randmac[6];
	uint32_t rand_val;
	if (tapdev == DM9051A_REV) {
		dm9051_phc_start_clock(); //init_phc_random();
		rand_val = netdev_low_level_random(); //_phc_generate_random_number();
	} else {
		rand_val = (uint32_t)eeprom_show.ee_lastport;
	}

	randmac[0] = 0x00;
	randmac[1] = 0x60;
	randmac[2] = 0x6e;
	randmac[3] = (rand_val >> 16) & 0xff; //(uint8_t)rand() + 0; /*need real random*/
	randmac[4] = (rand_val >> 8) & 0xff; //(uint8_t)rand() + 1; /*need real random*/
	randmac[5] = rand_val & 0xff; //(uint8_t)rand() + 2; /*need real random*/

	const uint8_t *mac = netdev_low_level_init(eeprom_show.macaddr, randmac);
	const uip_ipaddr_t ip = IP_ADDR_MAP(192,168,6,100); //NET_IP_ADDR_DEF;
	const uip_ipaddr_t mask = IP_ADDR_MAP(255,255,255,0); //NET_MASK_ADDR_DEF;
	const uip_ipaddr_t gateway = IP_ADDR_MAP(192,168,6,254); //NET_GW_ADDR_DEF;

#ifdef TEST_DM9051_PING
	{
//		BSP_SYSTEM_TIMER_INIT();
		uip_init();
		uip_arp_init();
		//if (!mac_valid) {
		//	while (1);
		//}

		memcpy(uip_ethaddr.addr, mac, sizeof(uip_ethaddr.addr));
		uip_sethostaddr(ip);
		uip_setnetmask(mask);
		uip_setdraddr(gateway);

		hal_print("[DM9051] MAC %02X:%02X:%02X:%02X:%02X:%02X\r\n",
			mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
		hal_print("[PING] IP %u.%u.%u.%u\r\n",
			uip_ipaddr1(ip), uip_ipaddr2(ip),
			uip_ipaddr3(ip), uip_ipaddr4(ip));

		struct timer arp_timer;
		BSP_SYSTEM_TIMER_INIT();
		timer_set(&arp_timer, CLOCK_SECOND * 10);

		/* [POLL Mode] */
		while (1) {
			netdev_process_rx();
//#if 0
//			if (timer_expired(&arp_timer)) {
//				timer_reset(&arp_timer);
//				uip_arp_timer();
//			}
//#endif
		}
	}
#else
	printf("EOT - End of Test\r\n");
	while (1);
#endif
}
