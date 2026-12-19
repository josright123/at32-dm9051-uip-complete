#ifndef HHHAL_F403A_SPI_SPEED_H
#define HHHAL_F403A_SPI_SPEED_H

static uint32_t hhhal_f403a_spi_speed_apb2(void)
{
	crm_clocks_freq_type clocks = {0};
	crm_clocks_freq_get(&clocks);
	return clocks.apb2_freq;
}

static uint32_t hhhal_f403a_spi_speed_clkdiv(const spi_type *spi_x)
{
	if (spi_x)
		return 2U << (spi_x->ctrl1_bit.mdiv_l |
			(spi_x->ctrl2_bit.mdiv_h << 3));
	return 0;
}

#endif //HHHAL_F403A_SPI_SPEED_H
