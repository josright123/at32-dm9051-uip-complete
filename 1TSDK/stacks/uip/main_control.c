/**
  **************************************************************************
  * @file     main_control.c
  * @version  v1.0
  * @date     2026-06-26
  * @brief    Main application control flow (Layer 0 / 1 common parts)
  **************************************************************************
  */
#include <string.h>
#include "uip.h"
#include "developer_conf.h"
#include "hal_system.h"
#include "clock-arch.h"
#include "atcommand.h"
#include "net_port_uip_boundary.h"
#include "net_control_config.h"
#include "eth_packet_if.h"
#include "dm9051.h"
//#include "_dm9051_hal.h"
#include "dm9051_hal.h"

boolean boot_start = TRUE;
struct uip_conn *active_tcp_tcpconn;
struct uip_udp_conn *active_udp_tcpconn;

void main_log(char *head)
{
	hal_print("+$ [PROJ %s]\r\n", head);
}

void conf_log(void)
{
	uint32_t apb2clk, spi_div;
	apb2clk = dm9051_spi_busclk(); //hhhal_403a_spi_speed_apb2();
	spi_div = dm9051_spi_divclk(); //hhhal_403a_spi_speed_clkdiv(spi_x);

	hal_print("\r\n");
	hal_print("+$\r\n");
	main_log("uip");
	hal_print("+$ [%s]\r\n", dm9051_transport_info());
	if (spi_div) {
		uint32_t spi_hz = apb2clk / spi_div;
		hal_print("+$ [%s MCU] SPI CLK: PCLK2_Frequency %lu MHz / %lu = SPI %lu.%03lu MHz\r\n",
			PROJECT_MCU_NAME,
			(unsigned long)(apb2clk / 1000000),
			(unsigned long)spi_div,
			(unsigned long)(spi_hz / 1000000),
			(unsigned long)((spi_hz % 1000000) / 1000));
	} else {
		hal_print("+$ [%s MCU] Bit-bang operate SPI, speed requires measurement\r\n",
			PROJECT_MCU_NAME
			);
	}
	hal_print("+$\r\n");
	hal_print("\r\n");
}

void probe_log(uint16_t pid)
{
	if (pid == DM9051_PID) {
		hal_print("DM9051 found: %04x\r\n", pid);
	} else {
		hal_print("DM9051 not found: %04x\r\n", pid);
		while (1)
		  ; /* System halt — DM9051 not found */
	}
}

void mac_log(const uint8_t *mac)
{
	hal_print("[DM9051] MAC %02X:%02X:%02X:%02X:%02X:%02X\r\n",
		mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

void ip_log(const uip_ipaddr_t ip)
{
	hal_print("[PING] IP %u.%u.%u.%u\r\n",
		uip_ipaddr1(ip), uip_ipaddr2(ip),
		uip_ipaddr3(ip), uip_ipaddr4(ip));
}

void random_addr(uint8_t *randmac)
{
	/* random to chip */
	uint32_t rand_val = 0x252627;
	randmac[0] = 0x00;
	randmac[1] = 0x60;
	randmac[2] = 0x6e;
	randmac[3] = (rand_val >> 16) & 0xff; //(uint8_t)rand() + 0; /*need real random*/
	randmac[4] = (rand_val >> 8) & 0xff; //(uint8_t)rand() + 1; /*need real random*/
	randmac[5] = rand_val & 0xff; //(uint8_t)rand() + 2; /*need real random*/
}

void project_clock_init(void)
{
	BSP_CLOCK_INIT();
}

//void project_delay_init(void)
//{
//	hal_sw_delay_init(); //hal_system_delay_init();
//}

//void project_board_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
//{
//#if Hard_init_start || Soft_init_start
//#if ACTIVE_MCU == MCU_MH2203
//	BSP_UART_INIT(baudrate, USART_WordLength_8b, USART_Parity_No, USART_StopBits_1);
//#else
//	BSP_UART_INIT(baudrate, USART_DATA_8BITS, USART_PARITY_NONE, USART_STOP_1_BIT);
//#endif
//#endif
//}

void project_low_level_init1(void)
{
	extern struct uip_eth_addr uip_ethaddr;	
	uint16_t pid;
	const uint8_t *mac;

	dm9051_conf(); //= netdev_low_level_config();
	conf_log();

	pid = dm9051_probe(); //= netdev_low_level_probe();
	probe_log(pid);

	//HAL_SW_COUNT_DELAY_INIT(); //hal_sw_delay_init();hal_sw_count_delay_init();

	//=const uint8_t *mac = netdev_low_level_init(eeprom_show.macaddr, randmac);
	//=const uint8_t *mac = netdev_low_level_init(NULL, randmac);
	hal_print("[%s.Testing 1 1s.s]\r\n", PROJECT_MCU_NAME);
	hal_sw_delay_ms(1000); //hal_system_delay_ms(1000);
	hal_print("  ~[Testing 1 1s.e]\r\n");
	hal_print("[%s.Testing 1 10s.s]\r\n", PROJECT_MCU_NAME);
	hal_sw_delay_ms(10000); //hal_system_delay_ms(10000);
	hal_print("  ~[Testing 1 10s.e]\r\n");
	hal_print("\r\n");
#if 0
	hal_print("%s.dm9051_init...\r\n", PROJECT_MCU_NAME);
	hal_print("%s.Testing 1 .5s.s\r\n", PROJECT_MCU_NAME);
	hhal_sw_delay_ms(500); //HHAL_SW_DELAY_MS(1);
	//hal_print("Testing 1 mms.e\r\n");
	hal_print("  ~Testing 1 .5s.s\r\n");
	hhal_sw_delay_ms(500); //HHAL_SW_DELAY_MS(1);
	hal_print("  ~Testing 1 .5s.e\r\n");
	while(1) ;
#endif
	mac = dm9051_init(NULL);
	//mac = NULL; //.test ok
	if (!mac) {
		uint8_t randmac[6];
		random_addr(randmac);
		mac = dm9051_setup_random(randmac);
	}
	mac_log(mac);
	memcpy(&uip_ethaddr.addr[0], mac, sizeof(uip_ethaddr.addr)); //uip_setethaddr(uip_ethaddr.addr, uip_ethaddr.addr);
}

//void project_low_level_init(void)
//{
//	uint32_t apb2clk, spi_div;
//	uint16_t pid;
//	//const uint8_t *mac;

//	netdev_low_level_config();
//	
//	apb2clk = dm9051_spi_busclk(); //hhhal_403a_spi_speed_apb2();
//	spi_div = dm9051_spi_divclk(); //hhhal_403a_spi_speed_clkdiv(spi_x);

//	hal_print("\r\n");
//	hal_print("+$\r\n");
//	if (spi_div) {
//		uint32_t spi_hz = apb2clk / spi_div;
//		hal_print("+$ [DRIVER %s] SPI CLK: PCLK2_Frequency %lu MHz / %lu = SPI %lu.%03lu MHz\r\n",
//			//hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE),
//			//hal_transport_info(HAL_TRANSPORT_INFO_INSTANCE),
//			PROJECT_MCU_NAME,
//			(unsigned long)(apb2clk / 1000000),
//			(unsigned long)spi_div,
//			(unsigned long)(spi_hz / 1000000),
//			(unsigned long)((spi_hz % 1000000) / 1000));
//	} else {
//		hal_print("+$ [DRIVER %s] SPI bit-bang speed requires measurement\r\n",
//			//hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE)
//			//hal_transport_info(HAL_TRANSPORT_INFO_INSTANCE)
//			PROJECT_MCU_NAME
//			);
//	}
//	hal_print("+$\r\n");
//	hal_print("\r\n");

//	pid = netdev_low_level_probe();
//	if (pid == 0x9051) {
//		hal_print("DM9051 found: %04x\r\n", pid);
//	} else {
//		hal_print("DM9051 not found: %04x\r\n", pid);
//		dm9051_force_stop();
//	}

//	uint8_t randmac[6];
//	
//	/* random to chip */
//	uint32_t rand_val;
//	if (tapdev == DM9051A_REV) {
//		dm9051_phc_start_clock(); //init_phc_random();
//		rand_val = netdev_low_level_random(); //_phc_generate_random_number();
//	} else {
//		rand_val =  //(rand() & 0xff) << 16 + (rand() & 0xff) << 8 + (rand() & 0xff);
//					// _phc_generate_random_number();
//					(uint32_t)eeprom_show.ee_lastport;
//	}

//	randmac[0] = 0x00;
//	randmac[1] = 0x60;
//	randmac[2] = 0x6e;
//	randmac[3] = (rand_val >> 16) & 0xff; //(uint8_t)rand() + 0; /*need real random*/
//	randmac[4] = (rand_val >> 8) & 0xff; //(uint8_t)rand() + 1; /*need real random*/
//	randmac[5] = rand_val & 0xff; //(uint8_t)rand() + 2; /*need real random*/

//	//mac = 
//	_netdev_low_level_init(eeprom_show.macaddr, randmac);
//#if 0
//    //hal_print(" #-------------- main_control:: netdev mac %02x%02x%02x %02x%02x%02x ---\r\n",
//    //  mac[0], mac[1], mac[2],
//    //  mac[3], mac[4], mac[5]);
//#endif
//}

uint32_t uip_phc_generate_random_number(void)
{
	uint32_t rand_value;

	if (dm9051_is_dm9051a()) {
		rand_value = netdev_low_level_random();
	} else {
	
	//printf("NON DM9051A_REV, _phc_generate_random_number.s %x\r\n", eeprom_show.ee_lastport);
		//rand_value = ((uint32_t)rand() + eeprom_show.ee_lastport);
		rand_value = (uint32_t)eeprom_show.ee_lastport;
	//printf("NON DM9051A_REV, _phc_generate_random_number.e %x\r\n", eeprom_show.ee_lastport);
//	atm_print("NON DM9051A_REV, _random_number= [CTAddress2]: %x\r\n", eeprom_show.ee_lastport);
	}
	
	return rand_value;
}

void project_net_init(void)
{
	int link_up;

	tapdev_init();

#ifdef HTTP_SERVER_SUPPORT
	httpd_init();
#endif //HTTP_SERVER_SUPPORT

	link_up = BSP_NET_GET_LINK_STATUS(); //uip_link_init();
    if (link_up) {
        udp_print("[INIT] Link is UP during init\r\n");
    } else {
        udp_print("[INIT] Waiting for link...\r\n");
    }

	//display_loop_ops();
}

void project_net_log(char *head)
{
	//if (!at_type.dhcpc_mode)
	//	atm_print("%s %s DHCPC dhcpc_mode off\r\n", head, TRANSLEVEL_STR[0]);
	atm_print("\r\n");
}

void project_partial_steps(void)
{
	u2eth_rx_pop_pending(); //USART HANDLER for if not link-up is also included
	at_cmdProcess(); //USART HANDLER for if not link-up is also included
	dhcp_net_loop(); //.project_net_loop();
	//.project_ready_loop();
	atcmd_handle_deferred_reset();
	if (dm9006_capture_poll(atp_mstick())) { //#if APP_DM9006_RAW_CAPTURE//#endif //board_millis()
		if (!is_license_avail(0))
			show_no_license();
	}
	project_print_license(0);
}

int init_print_license(void)
{
	if (!is_license_avail(0)) {
		show_no_license();
		return 0;
	} else {
		show_valid_license(); //Added
		return 1;
	}
}
			
void project_scheduler_steps(void)
{
	u2eth_rx_pop_pending(); //USART HANDLER for if not link-up is also included
	at_cmdProcess(); //USART HANDLER for if not link-up is also included
	project_net_loop();
	project_ready_loop();
	atcmd_handle_deferred_reset();
    if (dm9006_capture_poll(atp_mstick())) { //#if APP_DM9006_RAW_CAPTURE//#endif //board_millis()
		if (!is_license_avail(0))
			show_no_license();
		net_stat_hostip(); //for easy in read ip in test
	}
	project_print_license(1);
}

void project_no_license_steps(int lincense)
{
	if (!lincense)
		while (1) {
			project_partial_steps(); //=.project_scheduler_steps();
		}
}

void project_do_license_steps(int lincense)
{
	(void) lincense;

	while (1) {
		project_scheduler_steps();
	}
}

void project_print_license(int license)
{
	static int ready_show_license_flg = 1;
	if (ready_show_license_flg && g_net_state == NET_STATE_READY) {
		//if (g_net_state == NET_STATE_READY) {
		ready_show_license_flg = 0;
		if (license == 0)
			show_no_license();
		else
			show_valid_license(); //Added
		atm_link_state();
		//}
	}
}


void netdev_process_input(void) //main
{
	int nRx = 0;
	while (netdev_process_rx() && (nRx < MAX_RX_PACKETS_PER_LOOP)) {
		nRx++;
	}
}

