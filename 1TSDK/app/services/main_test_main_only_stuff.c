#include <stdio.h>
#include <stdint.h>
#include "board_def.h"
#include "uip.h" //#include "uip_arp.h"

/*---------------------------------------------------------------------------*/
//u16_t
//htons(u16_t val)
//{
//  return HTONS(val);
//}

void conf_log(void)
{
	uint32_t apb2clk, spi_div;
	apb2clk = dm9051_spi_busclk(); //hhhal_403a_spi_speed_apb2();
	spi_div = dm9051_spi_divclk(); //hhhal_403a_spi_speed_clkdiv(spi_x);

	hal_print("\r\n");
	hal_print("+$\r\n");
	if (spi_div) {
		uint32_t spi_hz = apb2clk / spi_div;
		hal_print("+$ [DRIVER %s] SPI CLK: PCLK2_Frequency %lu MHz / %lu = SPI %lu.%03lu MHz\r\n",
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
	hal_print("+$\r\n");
	hal_print("\r\n");
}

void probe_log(uint16_t pid)
{
	if (pid == 0x9051) {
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
