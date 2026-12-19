#ifndef HHHAL_F413_SPI_SPEED_H
#define HHHAL_F413_SPI_SPEED_H

static uint32_t hhhal_f413_spi_speed_apb2(void)
{
//	RCC_ClocksTypeDef clocks;

//	RCC_GetClocksFreq(&clocks);
//	return clocks.PCLK2_Frequency;
	crm_clocks_freq_type clocks = {0};

	crm_clocks_freq_get(&clocks);
	return clocks.apb2_freq;
}

/* ret: n spi_clkdiv, 
 *      0 NO spi used, it's bitbang.
 */
static uint32_t hhhal_f413_spi_speed_clkdiv(const spi_type *spi_x)
{
//	if (spi_x) {
//		return 2U << ((spi_x->CR1 & SPI_CR1_BR) >> 3);
//	}
//	return 0;
	if (spi_x)
		return 2U << (spi_x->ctrl1_bit.mdiv_l |
				(spi_x->ctrl2_bit.mdiv_h << 3));
	return 0;
}

#endif //HHHAL_F413_SPI_SPEED_H
