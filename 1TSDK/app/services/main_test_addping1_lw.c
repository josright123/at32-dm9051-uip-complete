#include <stdint.h>
#include <string.h>

#include "dm9051.h"
#include "dm9051_hal.h"
#include "dm9051_port.h"
#include "hal_system.h"

#include "board_def.h" //#include "ticks_f413.h"
#include "lwip/etharp.h"
#include "lwip/init.h"
#include "lwip/ip4_addr.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/timeouts.h"
#include "netif/ethernet.h"

#define DM9051_FRAME_SIZE 1536

static struct netif netif;
static uint8_t rx_frame[DM9051_FRAME_SIZE];
static uint8_t tx_frame[DM9051_FRAME_SIZE];

/* main_control.c */
//static const uint8_t *dm9051_mac;
//static const uint8_t fallback_mac[6] = { 0x00, 0x60, 0x6e, 0x25, 0x26, 0x27};
const uint8_t *mac; //const uint8_t *mac;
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
	if (spi_div) {
		uint32_t spi_hz = apb2clk / spi_div;
		hal_print("+$ [MCU %s] SPI CLK: PCLK2_Frequency %lu MHz / %lu = SPI %lu.%03lu MHz\r\n",
			PROJECT_MCU_NAME,
			(unsigned long)(apb2clk / 1000000),
			(unsigned long)spi_div,
			(unsigned long)(spi_hz / 1000000),
			(unsigned long)((spi_hz % 1000000) / 1000));
	} else {
		hal_print("+$ [DRIVER %s] SPI bit-bang speed requires measurement\r\n",
			PROJECT_MCU_NAME
			);
	}
	main_log("LWIP");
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
		  ; /* System halt � DM9051 not found */
	}
}

void mac_log(const uint8_t *mac)
{
	hal_print("[DM9051] MAC %02X:%02X:%02X:%02X:%02X:%02X\r\n",
		mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

//void ip_log(const uip_ipaddr_t ip)
//{
//	hal_print("[PING] IP %u.%u.%u.%u\r\n",
//		uip_ipaddr1(ip), uip_ipaddr2(ip),
//		uip_ipaddr3(ip), uip_ipaddr4(ip));
//}

void ip_log_lw(const ip4_addr_t ip)
{
	hal_print("[PING] IP %u.%u.%u.%u\r\n",
		ip4_addr1_16_val(ip), ip4_addr2_16_val(ip),
		ip4_addr3_16_val(ip), ip4_addr4_16_val(ip));
}

#if ACTIVE_MCU == MCU_MH2203 & 0
uint16_t usart_wordlen_conv(uint8_t wordlen);
uint16_t usart_parity_conv(uint8_t parity);
uint16_t xxusart_stop_conv(uint8_t stop);

uint16_t usart_wordlen_conv(uint8_t wordlen)
{
	//"Current  wordlen %u: must be 8\r\n".
	return (wordlen == 9) ? USART_WordLength_9b : USART_WordLength_8b;
}

uint16_t usart_parity_conv(uint8_t parity)
{
	//atm_print("Current  parity %u: must be 0, 1 or 2\r\n".
	if (parity == 1)
		return USART_Parity_Odd;
	if (parity == 2)
		return USART_Parity_Even;
	return USART_Parity_No;
}

uint16_t xxusart_stop_conv(uint8_t stop)
{
	//atm_print("Current  stop %u: must be 1 or 2\r\n".
	return (stop == 2) ? USART_StopBits_2 : USART_StopBits_1;
}
#else
uint8_t usart_wordlen_conv(uint8_t wordlen);
uint8_t usart_parity_conv(uint8_t parity);
uint8_t xxusart_stop_conv(uint8_t stop);

/* wordlen: 8 -> USART_DATA_8BITS(0x00), 9 -> USART_DATA_9BITS(0x01) */
uint8_t usart_wordlen_conv(uint8_t wordlen)
{
	//"Current  wordlen %u: must be 8\r\n".
	return (wordlen == 9) ? 0x01 : 0x00;
}

/* parity: 0 -> USART_PARITY_NONE(0x00), 1 -> USART_PARITY_ODD(0x02), 2 -> USART_PARITY_EVEN(0x01) */
uint8_t usart_parity_conv(uint8_t parity)
{
	//atm_print("Current  parity %u: must be 0, 1 or 2\r\n".
	if (parity == 1)
		return 0x02;
	if (parity == 2)
		return 0x01;
	return 0x00;
}

/* stop: 1 -> USART_STOP_1_BIT(0x00), 2 -> USART_STOP_2_BIT(0x02) */
uint8_t xxusart_stop_conv(uint8_t stop)
{
	//atm_print("Current  stop %u: must be 1 or 2\r\n".
	return (stop == 2) ? 0x02 : 0x00;
}
#endif

void uart_print_init(uint32_t baudrate, uint16_t wordlen, uint16_t parity, uint16_t stop)
{
//	//UART_Configuration(115200, USART_DATA_8BITS, USART_PARITY_NONE, USART_STOP_1_BIT);
//	UART_Configuration(baudrate, wordlen, parity, stop);
	
	wordlen = usart_wordlen_conv(wordlen);
	parity = usart_parity_conv(parity);
	stop = xxusart_stop_conv(stop);
	hal_uart_debug_init(baudrate, wordlen, parity, stop);

	//uart_pins_init(baudrate, wordlen, parity, stop);
}
void UART_CMD_Init_Update(uint32_t baud, uint16_t wordlen, uint16_t parity, uint16_t stop)
{
	wordlen = usart_wordlen_conv(wordlen);
	parity = usart_parity_conv(parity);
	stop = xxusart_stop_conv(stop);
	hal_uart_at_trans_init(baud, wordlen, parity, stop);
	
	//uart_cmd_init(baud, wordlen, parity, stop);
}

void usart_debug_udp_print_setup(void)
{
	uart_print_init(115200, 8 , 0, 1); //project_board_init(115200, 8 , 0, 1);
}

void usart_at_command_trans_setup(void)
{
	UART_CMD_Init_Update(115200, 8 , 0, 1); /* AT COMD temp configured */
}

/* udp_log.c */
uint8_t on_udp_print(char uartchar)
{
//	if (g_atcmd_udp_reply_ptr != NULL) {
//		if (g_atcmd_udp_reply_len < (int)sizeof(g_atcmd_report_buf)) { //NOT 1400
//			g_atcmd_udp_reply_ptr[g_atcmd_udp_reply_len++] = uartchar;
//		}
//		g_atcmd_udp_reply_len_want++;
//		return 1; //yes
//	}
	return 0; //no
}

extern uint32_t atp_mstick(void);
u32_t sys_now(void)
{
	return atp_mstick();
}

static err_t
dm9051_linkoutput(struct netif *netif, struct pbuf *p)
{
	LWIP_UNUSED_ARG(netif);

	if (p->tot_len > sizeof(tx_frame)) {
		return ERR_BUF;
	}

	if (pbuf_copy_partial(p, tx_frame, p->tot_len, 0) != p->tot_len) {
		return ERR_BUF;
	}

	dm9051_tx(tx_frame, p->tot_len);
	return ERR_OK;
}

static void
low_level_init(struct netif *netif)
{
	netif->hwaddr_len = ETH_HWADDR_LEN;
	netif->mtu = 1500;
	netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP |
		NETIF_FLAG_ETHERNET;
	
	//to. memcpy(netif->hwaddr, dm9051_mac, ETH_HWADDR_LEN);
	mac = dm9051_init(NULL);
	if (!mac) {
		uint8_t randmac[6];
		random_addr(randmac);
		mac = dm9051_setup_random(randmac);
	}
	memcpy(netif->hwaddr, mac, ETH_HWADDR_LEN); //do. memcpy
}

static err_t
dm9051_netif_init(struct netif *netif)
{
	netif->name[0] = 'd';
	netif->name[1] = 'm';
	netif->output = etharp_output;
	netif->linkoutput = dm9051_linkoutput;
//	low_level_init(netif); move to main()

	return ERR_OK;
}

///**
//  * @brief  this function notify user about link status changement.
//  * @param  netif: the network interface
//  * @retval none
//  */
//void ethernetif_notify_conn_changed(struct netif *netif)
//{
//  /* note : this is function could be implemented in user file 
//            when the callback is needed,
//  */

//#if LWIP_DHCP
//    /*  creates a new dhcp client for this interface on the first call.
//    note: you must call dhcp_fine_tmr() and dhcp_coarse_tmr() at
//    the predefined regular intervals after starting the client.
//    you can peek in the netif->dhcp struct for the actual dhcp status.*/

//  if (netif_is_link_up(netif)) {
//    netif_set_up(netif);
//    dhcp_start(netif);
//  }
//  else
//	{
//    netif_set_down(netif);
//    dhcp_stop(netif);
//	}
//#else
//  if (netif_is_link_up(netif))
//    netif_set_up(netif);
//  else
//    netif_set_down(netif);
//#endif	
//}

void project_delay_init(void)
{
#if APP_MCU_HW_DELAY //when 0, instead by "hhal_sw_ticks.c"
	HAL_MCU_DELAY_INIT();
	HAL_MCU_DELAY_MS(300);
#endif
#if 1
	/* sw preset procedure, 
	 * No print out
	 * Do delay after it.
	 */
	//xxx();
	HAL_SW_COUNT_DELAY_PRESET();
	HHAL_SW_DELAY_MS(300);
#endif
#if 1
	/* sw count with print out 
	 * That prove the suitable delay effect
	 * According to "sw preset procedure",
	 * Ommit "sw count" is OK, AND No problem.
	 */
	HAL_SW_COUNT_DELAY_INIT();
#endif
}

int main(void)
{
	uint16_t pid;
	ip4_addr_t ip, mask, gateway;

	hal_system_clock_config();
	//hal_mcu_delay_init();
	usart_debug_udp_print_setup();
	//hal_mcu_delay_ms(30);
	usart_at_command_trans_setup();
	//hal_mcu_delay_ms(30);

	project_delay_init();

	hw_systick_10ms_init(); //of 'BSP_SYSTEM_TIMER_INIT()'
	//hal_mcu_delay_ms(30);

	dm9051_conf();
	conf_log();
	pid = dm9051_probe();
	probe_log(pid);

//::netif_add(&ip, &mask, &gateway, dm9051_netif_init, ...) //::mac = dm9051_init(NULL);
	// netif_add::
	// netif->input = ethernet_input; (= input;)
	// dm9051_netif_init::
	// netif->output = etharp_output;
	// netif->linkoutput = dm9051_linkoutput;
	//memcpy(netif.hwaddr, mac, ETH_HWADDR_LEN); //fold the action in dm9051_netif_init() which NOT was done
#if LWIP_DHCP  //need DHCP server
	ip.addr = 0;
	mask.addr = 0;
	gateway.addr = 0;
#else
	IP4_ADDR(&ip, 192, 168, 6, 100);
	IP4_ADDR(&mask, 255, 255, 255, 0);
	IP4_ADDR(&gateway, 192, 168, 6, 254);
#endif
	lwip_init();
	if (netif_add(&netif, &ip, &mask, &gateway, NULL,
		      dm9051_netif_init, ethernet_input) == NULL) {
		while (1) ;
	}
	low_level_init(&netif); //explicirty later, here!
	mac_log(mac);
	ip_log_lw(ip);

#define HTTP_SERVER_SUPPORT
#undef HTTP_SERVER_SUPPORT
/* further test, web 
 */
#ifdef HTTP_SERVER_SUPPORT
	httpd_init(); //-- to do
#endif //HTTP_SERVER_SUPPORT

	netif_set_default(&netif);
	netif_set_up(&netif);
	netif_set_link_up(&netif);

#if LWIP_DHCP
  dhcp_start(&netif);
#endif
	
	while (1) {
		struct pbuf *p;
		uint16_t len;

		sys_check_timeouts();

		len = dm9051_rx(rx_frame);
		if (len == 0) {
			continue;
		}
		p = pbuf_alloc(PBUF_RAW, len, PBUF_POOL);
		if (p == NULL) {
			continue;
		}

		if (pbuf_take(p, rx_frame, len) != ERR_OK) {
			pbuf_free(p);
			continue;
		}
		
		if (ethernet_input(p, &netif) != ERR_OK) { //explicirty, here! //dm9051_process_rx(); netif.input(p, &netif);
			pbuf_free(p); /* ethernet_input(p) handle the frames */
			continue;
		}
		
		//if (pbuf_take(p, rx_frame, len) != ERR_OK ||
		//		netif.input(p, &netif) != ERR_OK) {
		//	pbuf_free(p);
		//}
	}
}
