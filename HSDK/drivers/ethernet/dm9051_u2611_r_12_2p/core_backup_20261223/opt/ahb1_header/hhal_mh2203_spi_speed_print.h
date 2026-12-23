#ifndef HHAL_MH2203_SPI_SPEED_H
#define HHAL_MH2203_SPI_SPEED_H

//#include "developer_conf.h"
#include "dm9051_hal.h"
#include "dm9051_port.h"
#include "mh22xx.h"
//#include "mh2203_board.h"

static void hhal_mh2203_spi_speed_print(const SPI_TypeDef *spi_x)
{
	RCC_ClocksTypeDef clocks;

	RCC_GetClocksFreq(&clocks);

	hal_print("\r\n");
	hal_print("+$ [DRIVER %s] CLK:%lu(SYSCLK_Frequency)\r\n",
		hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.SYSCLK_Frequency);
//	atm_print("+$ [DRIVER %s] CLK:%lu(HCLK_Frequency)\r\n",
//		hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.HCLK_Frequency);
	hal_print("+$ [DRIVER %s] CLK:%lu(PCLK2_Frequency)*\r\n",
		hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.PCLK2_Frequency);
//	atm_print("+$ [DRIVER %s] CLK:%lu(PCLK1_Frequency)\r\n",
//		hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.PCLK1_Frequency);
	if (spi_x) {
		uint32_t spi_div = 2U << ((spi_x->CR1 & SPI_CR1_BR) >> 3);
		uint32_t spi_hz = clocks.PCLK2_Frequency / spi_div;

		hal_print("+$ [DRIVER %s] spi_div:%lu *\r\n",
			hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), spi_div);
		hal_print("+$ [DRIVER %s] SPI CLK: PCLK2_Frequency %lu MHz / %lu = SPI %lu.%03lu MHz\r\n",
			hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE),
			(unsigned long)(clocks.PCLK2_Frequency / 1000000),
			(unsigned long)spi_div,
			(unsigned long)(spi_hz / 1000000),
			(unsigned long)((spi_hz % 1000000) / 1000));
	} else {
		hal_print("+$ [DRIVER %s] SPI bit-bang speed requires measurement\r\n",
			hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE)); //hal_active_interrupt_desc()
	}
	hal_print("\r\n");
}

#endif
