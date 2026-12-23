/**
 * @file    hhal_f413_spi1.c
 * @brief   DM9051 SPI1 transport terminal (AT32F413).
 *
 * Implements the transport part of the dm9051_port.h contract:
 * hhal_transport_*() management and hhal_spi_*() transaction
 * primitives. SPI opcodes are owned by core/hal.c; this file
 * owns only the MCU peripheral and its pins.
 */
#include "at32f413.h"

#define DM9051_SPI_TIMEOUT       1000000u

/* ------------------------------------------------------------------ */
/* Board pin selection: change this block only.                        */
/* SCK/MISO/MOSI are fixed by the SPI1 alternate function; CS is a     */
/* software GPIO and may be PA4 (default) or PA15.                     */
/* ------------------------------------------------------------------ */
#define DM9051_SPI1_CS_PA4      0
#define DM9051_SPI1_CS_PA15     1
#ifndef DM9051_SPI1_CS_SEL
#define DM9051_SPI1_CS_SEL      DM9051_SPI1_CS_PA4  /* << select CS pin */
#endif

#define DM9051_SPI1_PERIPH      SPI1
#define DM9051_SPI1_CLK         CRM_SPI1_PERIPH_CLOCK
#define DM9051_SPI1_GPIO_PORT   GPIOA
#define DM9051_SPI1_GPIO_CLK    CRM_GPIOA_PERIPH_CLOCK
#define DM9051_SPI1_SCK_PIN     GPIO_PINS_5         /* SCK  = PA5 */
#define DM9051_SPI1_MISO_PIN    GPIO_PINS_6         /* MISO = PA6 */
#define DM9051_SPI1_MOSI_PIN    GPIO_PINS_7         /* MOSI = PA7 */
#define DM9051_SPI1_AF_PINS     (DM9051_SPI1_SCK_PIN | DM9051_SPI1_MISO_PIN | DM9051_SPI1_MOSI_PIN)

#if DM9051_SPI1_CS_SEL == DM9051_SPI1_CS_PA15
#define DM9051_SPI1_CS_PORT     GPIOA
#define DM9051_SPI1_CS_PIN      GPIO_PINS_15        /* CS = PA15 (JTAG JTDI: remap required) */
#define DM9051_SPI1_CS_NAME     "pa15"
#elif DM9051_SPI1_CS_SEL == DM9051_SPI1_CS_PA4
#define DM9051_SPI1_CS_PORT     GPIOA
#define DM9051_SPI1_CS_PIN      GPIO_PINS_4         /* CS = PA4 */
#define DM9051_SPI1_CS_NAME     "pa4"
#else
#error "DM9051_SPI1_CS_SEL must be DM9051_SPI1_CS_PA4 or DM9051_SPI1_CS_PA15"
#endif

/** GPIO port and pin pair. */
struct gpio_t {
	gpio_type *port;
	uint16_t pin;
};

static const char *spi_info[] = {
	"AT32F413 SPI1",
	"sck/mosi/miso/ pa5/pa7/pa6, cs/ " DM9051_SPI1_CS_NAME,
	"SPI1, dummy line", /* not used */
	"SPI1 INTERFACE",
};

static spi_type *master_spi_x = DM9051_SPI1_PERIPH;

static const struct gpio_t gpio_cs = {DM9051_SPI1_CS_PORT, DM9051_SPI1_CS_PIN};
static const struct gpio_t gpio_x = {DM9051_SPI1_GPIO_PORT, DM9051_SPI1_AF_PINS};

/* SPI clock: APB2 100 MHz / DIV_4 = 25 MHz (DIV_2 = 50, DIV_8 = 12.5). */
static spi_mclk_freq_div_type dm9051_spi_mclk_div = SPI_MCLK_DIV_4;

void hhal_transport_configure_speed(void)
{
	dm9051_spi_mclk_div = SPI_MCLK_DIV_4;
}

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
static uint32_t hhhal_f413_spi_speed_clkdiv(void)
{
//	if (spi_x) {
//		return 2U << ((spi_x->CR1 & SPI_CR1_BR) >> 3);
//	}
//	return 0;
	if (master_spi_x)
		return 2U << (master_spi_x->ctrl1_bit.mdiv_l |
				(master_spi_x->ctrl2_bit.mdiv_h << 3));
	return 0;
}

const char *hhal_transport_info(int index)
{
	if (index == 0)
		return spi_info[0];
	if (index == 1)
		return spi_info[1];
	if (index == 2)
		return spi_info[2];
	if (index == 3)
		return spi_info[3];
	return spi_info[0];
}

const void *hhal_spi_typedef(void)
{
	return master_spi_x;
}

uint32_t hhal_transport_busclk(void)
{
	return hhhal_f413_spi_speed_apb2();
}

uint32_t hhal_transport_divclk(void)
{
	return hhhal_f413_spi_speed_clkdiv();
}

void hhal_transport_print_speed(void)
{
//	crm_clocks_freq_type clocks = {0};
//	uint32_t spi_div;
//	uint32_t spi_hz;

//	crm_clocks_freq_get(&clocks);

//#if 0
//	atm_print("+$ [%s] CLK:%lu(sclk_freq)\r\n",
//		hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.sclk_freq); //"[DRIVER %s mode]", hal_active_interrupt_desc()
//	//atm_print("+$ [DRIVER %s mode] CLK:%lu(sclk_freq) CLK:%lu(apb2_freq)*\r\n",
//	//	hal_active_interrupt_desc(), (unsigned long)clocks.sclk_freq, (unsigned long)clocks.apb2_freq);
//	//atm_print("+$ [DRIVER %s mode] CLK:%lu(apb2_freq)*\r\n",
//	//	hal_active_interrupt_desc(), (unsigned long)clocks.apb2_freq);
//#endif
//	if (master_spi_x) {
//		spi_div = 2U << (master_spi_x->ctrl1_bit.mdiv_l |
//			(master_spi_x->ctrl2_bit.mdiv_h << 3));
//		spi_hz = clocks.apb2_freq / spi_div;
//		atm_print("+$ [%s] CLK:%lu (apb2_freq) * / %lu = SPI %lu.%03lu MHz\r\n",
//			hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), //"[DRIVER %s mode]", hal_active_interrupt_desc(),
//			(unsigned long)clocks.apb2_freq,
//			(unsigned long)spi_div,
//			(unsigned long)(spi_hz / 1000000),
//			(unsigned long)((spi_hz % 1000000) / 1000));
//	}
//	atm_print("\r\n");
}

void hhal_transport_initialize(void)
{
//static 
spi_init_type spi_init_struct;
	gpio_init_type gpio_init_struct;

#if DM9051_SPI1_CS_SEL == DM9051_SPI1_CS_PA15
	crm_periph_clock_enable(CRM_IOMUX_PERIPH_CLOCK, TRUE);
	gpio_pin_remap_config(SWJTAG_GMUX_010, TRUE);
#endif

	/* Enable SPI1 peripheral clock */
	crm_periph_clock_enable(DM9051_SPI1_CLK, TRUE);

	/* Initialize SPI configuration structure */
	spi_default_para_init(&spi_init_struct);

	/* Configure SPI1 parameters */
	spi_init_struct.transmission_mode = SPI_TRANSMIT_FULL_DUPLEX;
	spi_init_struct.master_slave_mode = SPI_MODE_MASTER;
	spi_init_struct.mclk_freq_division = dm9051_spi_mclk_div;
	spi_init_struct.first_bit_transmission = SPI_FIRST_BIT_MSB;
	spi_init_struct.frame_bit_num = SPI_FRAME_8BIT;
	spi_init_struct.clock_polarity = SPI_CLOCK_POLARITY_LOW;    /* CPOL = 0 */
	spi_init_struct.clock_phase = SPI_CLOCK_PHASE_1EDGE;        /* CPHA = 0 */

	/* Initialize and enable SPI1 */
	spi_init(master_spi_x, &spi_init_struct);
	spi_enable(master_spi_x, TRUE);

	/* Enable GPIOA peripheral clock */
	crm_periph_clock_enable(DM9051_SPI1_GPIO_CLK, TRUE);

	/* Configure CS (Chip Select) GPIO as output */
	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_mode = GPIO_MODE_OUTPUT;
	gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
	gpio_init_struct.gpio_pins = gpio_cs.pin;
	gpio_init(gpio_cs.port, &gpio_init_struct);

	/* Set CS high (inactive) initially */
	gpio_bits_set(gpio_cs.port, gpio_cs.pin);

	/* Configure SPI pins (SCK, MOSI, MISO) as alternate function */
	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
	gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
	gpio_init_struct.gpio_pins = gpio_x.pin;
	gpio_init(gpio_x.port, &gpio_init_struct);

//	crm_clocks_freq_type crm_clocks_freq_struct = {0};
//	crm_clocks_freq_get(&crm_clocks_freq_struct);
//	apb2_speed = (crm_clocks_freq_struct.apb2_freq / 1000000);
//	spi_speed = (crm_clocks_freq_struct.apb2_freq / 1000000) / (2 << spi_init_struct.mclk_freq_division);

//	printf("CLK:%d(sclk_freq) %d(apb2_freq) %d(apb1_freq) \r\n",
//		crm_clocks_freq_struct.sclk_freq,
//		crm_clocks_freq_struct.apb2_freq,
//		crm_clocks_freq_struct.apb1_freq);
//	printf("SPI CLK use %s %dMhz, set to %dMhz\r\n",
//		"apb2_freq",
//		(crm_clocks_freq_struct.apb2_freq / 1000000),
//		(crm_clocks_freq_struct.apb2_freq / 1000000) / (2 << spi_init_struct.mclk_freq_division));
}

/* --- CS pin and SPI transaction primitives ------------------------------- */

void hhal_spi_cs_low(void)
{
	gpio_bits_reset(gpio_cs.port, gpio_cs.pin);
}

void hhal_spi_cs_high(void)
{
	gpio_bits_set(gpio_cs.port, gpio_cs.pin);
}

uint8_t hhal_spi_transfer_byte(uint8_t byte)
{
	uint32_t timeout;

	timeout = DM9051_SPI_TIMEOUT;
	while (spi_i2s_flag_get(master_spi_x, SPI_I2S_TDBE_FLAG) == RESET) {
	if (--timeout == 0u) {
	    return 0x00u;
	}
	}
	spi_i2s_data_transmit(master_spi_x, byte);

	timeout = DM9051_SPI_TIMEOUT;
	while (spi_i2s_flag_get(master_spi_x, SPI_I2S_RDBF_FLAG) == RESET) {
	if (--timeout == 0u) {
	    return 0x00u;
	}
	}
	return (uint8_t)spi_i2s_data_receive(master_spi_x);
}

void hhal_spi_transfer_buffer(uint8_t *rx, const uint8_t *tx, uint16_t len)
{
	uint16_t i;
	if (rx) {
		for (i = 0; i < len; i++)
			rx[i] = hhal_spi_transfer_byte(0);
		return;
	}
	for (i = 0; i < len; i++) {
		hhal_spi_transfer_byte(tx[i]);
	}
}
