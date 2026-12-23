/*
 * main_uip_example.c — AT32F413 + DM9051 + uIP 主程式
 * 流程：收封包 -> ARP/IP 處理 -> 有回覆就送出；定時跑 periodic 與 ARP timer。
 *
 * 驗證用全域變數（debugger Watch 視窗看）：
 *   g_dm9051_id  應為 0x90510A46，代表 SPI 通了
 *   g_link_up    插上網路線後應變 1
 */
#include <stdio.h>
#include <stdarg.h>
#include "board_config.h"
#include "../drivers/ethernet/dm9051_u2611_r_12_2p/core/dm9051.h" //#include "dm9051.h"
#include "uip-conf.h"
#include "uip.h"
#include "uip_arp.h"
#include "timer.h"
//#include "hello-world.h"
#include "httpd.h"          /* webserver: httpd_init() 監聽 TCP port 80 */

#define BUF ((struct uip_eth_hdr *)&uip_buf[0])

volatile int g_link_up;

void hal_uart_at_trans_write_byte(uint8_t byte)
{
	while (usart_flag_get(USART1, USART_TDBE_FLAG) == RESET);
	usart_data_transmit(USART1, byte);
}

void hhal_board_print(const uint8_t *src, uint16_t len)
{
	uint16_t k ;
	
	for (k = 0; k < len; k++) {
		hal_uart_at_trans_write_byte((uint8_t)*src++);
	}
}

void app_hal_print(const char *format, ...)
{
	char at_tmpstr[256];
	va_list args;
	uint16_t txlen;

	va_start(args, format);
	txlen = vsnprintf(at_tmpstr, sizeof(at_tmpstr), format, args);
	va_end(args);

	if (txlen > sizeof(at_tmpstr) - 1) {
		txlen = sizeof(at_tmpstr) - 1;
	}

	hhal_board_print((const uint8_t *)at_tmpstr, txlen);
}

void hal_print(const char *format, ...)
{
	char at_tmpstr[256];
	va_list args;
	uint16_t txlen;

	va_start(args, format);
	txlen = vsnprintf(at_tmpstr, sizeof(at_tmpstr), format, args);
	va_end(args);

	if (txlen > sizeof(at_tmpstr) - 1) {
		txlen = sizeof(at_tmpstr) - 1;
	}

	hhal_board_print((const uint8_t *)at_tmpstr, txlen);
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
	main_log("uip");
	//hal_print("+$ [%s]\r\n", dm9051_transport_info());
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

void probe_log(uint32_t pid)
{
	if (pid == DM9051_PID) { //DM9051_PID=0x9051, or 0x90510A46
		app_hal_print("DM9051 found: %04x\r\n", pid);
	} else {
		app_hal_print("DM9051 not found: %04x\r\n", pid);
		while (1)
		  ; /* System halt — DM9051 not found */
	}
}

void mac_log(const uint8_t *mac)
{
	app_hal_print("[DM9051] MAC %02X:%02X:%02X:%02X:%02X:%02X\r\n",
		mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}
void ip_log(const uint8_t *ip)
{
	app_hal_print("[PING] IP %u.%u.%u.%u\r\n",
		ip[0], ip[1], ip[2], ip[3]);
}

int dm9051_link_up(void)
{
	uint16_t cs = dm9051_status();
	return cs & 0x4000 ? 1 : 0;
}

int main(void)
{
    int i;
	uint32_t g_dm9051_id;
    struct timer periodic_timer, arp_timer;
    static const uint8_t mac[6] = BOARD_MAC_ADDR;
    struct uip_eth_addr ethaddr;
    uip_ipaddr_t ipaddr;

    board_systick_init();               /* SysTick 1 ms */
    board_usart1_init(115200);

    dm9051_conf();
	conf_log();

    /* 驗證第 1 步：先讀 ID，Watch 看 g_dm9051_id 是否為 0x90510A46。
       不是的話先查接腳（board_config.h）、CS、SPI mode，不要往下查 uIP。 */
    //board_delay_ms(10);

    g_dm9051_id = dm9051_probe();
	probe_log(g_dm9051_id);

    dm9051_init(mac);
	mac_log(mac);
    g_link_up = dm9051_link_up();

    timer_set(&periodic_timer, CLOCK_SECOND / 2);
    timer_set(&arp_timer, CLOCK_SECOND * 10);

    uip_init();

    ethaddr.addr[0] = mac[0]; ethaddr.addr[1] = mac[1];
    ethaddr.addr[2] = mac[2]; ethaddr.addr[3] = mac[3];
    ethaddr.addr[4] = mac[4]; ethaddr.addr[5] = mac[5];
    uip_setethaddr(ethaddr);

    {
        static const uint8_t ip[4]  = BOARD_IP_ADDR;
        static const uint8_t msk[4] = BOARD_NETMASK;
        static const uint8_t gw[4]  = BOARD_GATEWAY;
        uip_ipaddr(ipaddr, ip[0], ip[1], ip[2], ip[3]);
        uip_sethostaddr(ipaddr);
        uip_ipaddr(ipaddr, msk[0], msk[1], msk[2], msk[3]);
        uip_setnetmask(ipaddr);
        uip_ipaddr(ipaddr, gw[0], gw[1], gw[2], gw[3]);
        uip_setdraddr(ipaddr);
		ip_log(ip);
    }

    hello_world_init();                 /* 監聽 TCP port 1000 */
#ifdef HTTP_SERVER_SUPPORT
    httpd_init();                       /* 監聽 TCP port 80，瀏覽器開 http://<BOARD_IP_ADDR>/ */
#endif //HTTP_SERVER_SUPPORT

    for (;;) {
        uip_len = dm9051_rx(uip_buf); //dm9051_rx(uip_buf, UIP_BUFSIZE);
        if (uip_len > 0) {
            if (BUF->type == HTONS(UIP_ETHTYPE_IP)) {
                uip_arp_ipin();
                uip_input();
                if (uip_len > 0) {
                    uip_arp_out();
                    dm9051_tx(uip_buf, uip_len);
                }
            } else if (BUF->type == HTONS(UIP_ETHTYPE_ARP)) {
                uip_arp_arpin();
                if (uip_len > 0)
                    dm9051_tx(uip_buf, uip_len);
            }
        } else if (timer_expired(&periodic_timer)) {
            timer_reset(&periodic_timer);
            g_link_up = dm9051_link_up();
            for (i = 0; i < UIP_CONNS; i++) {
                uip_periodic(i);
                if (uip_len > 0) {
                    uip_arp_out();
                    dm9051_tx(uip_buf, uip_len);
                }
            }
            if (timer_expired(&arp_timer)) {
                timer_reset(&arp_timer);
                uip_arp_timer();
            }
        }
    }
}
