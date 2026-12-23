#ifndef HHAL_MH2203_SPI_SPEED_H
#define HHAL_MH2203_SPI_SPEED_H

//#include "developer_conf.h"
#include "dm9051_hal.h"
#include "dm9051_port.h"
#include "mh22xx.h"
//#include "mh2203_board.h"

static uint32_t hhhal_mh2203_spi_speed_apb2(void)
{
	RCC_ClocksTypeDef clocks;

	RCC_GetClocksFreq(&clocks);
	return clocks.PCLK2_Frequency;
}

/* ret: n spi_clkdiv, 
 *      0 NO spi used, it's bitbang.
 */
static uint32_t hhhal_mh2203_spi_speed_clkdiv(const SPI_TypeDef *spi_x)
{
	if (spi_x) {
		return 2U << ((spi_x->CR1 & SPI_CR1_BR) >> 3);
	}
	return 0;
}

static void hhhal_mh2203_spi_speed_print(const SPI_TypeDef *spi_x)
{
#if 0
	uint32_t apb2clk = hhhal_403a_spi_speed_apb2();
	uint32_t spi_div = hhhal_403a_spi_speed_clkdiv(spi_x);
	//RCC_ClocksTypeDef clocks;
	//RCC_GetClocksFreq(&clocks);

#if 0
	hal_print("\r\n");
	hal_print("+$ [DRIVER %s] CLK:%lu(SYSCLK_Frequency)\r\n",
		hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.SYSCLK_Frequency);
//	atm_print("+$ [DRIVER %s] CLK:%lu(HCLK_Frequency)\r\n",
//		hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.HCLK_Frequency);
	hal_print("+$ [DRIVER %s] CLK:%lu(PCLK2_Frequency)*\r\n",
		hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.PCLK2_Frequency);
//	atm_print("+$ [DRIVER %s] CLK:%lu(PCLK1_Frequency)\r\n",
//		hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.PCLK1_Frequency);
#endif
	
	if (spi_div) {
		//uint32_t apb2clk = hhhal_403a_spi_speed_apb2();
		//uint32_t spi_div = 2U << ((spi_x->CR1 & SPI_CR1_BR) >> 3);
		uint32_t spi_hz = apb2clk / spi_div;

		hal_print("+$ [DRIVER %s] SPI_DIV:%lu *\r\n",
			hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), spi_div);
		hal_print("+$ [DRIVER %s] SPI CLK: PCLK2_Frequency %lu MHz / %lu = SPI %lu.%03lu MHz\r\n",
			hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE),
			(unsigned long)(apb2clk / 1000000),
			(unsigned long)spi_div,
			(unsigned long)(spi_hz / 1000000),
			(unsigned long)((spi_hz % 1000000) / 1000));
	} else {
		hal_print("+$ [DRIVER %s] SPI bit-bang speed requires measurement\r\n",
			hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE)); //hal_active_interrupt_desc()
	}
	hal_print("\r\n");
#endif
}

#endif
