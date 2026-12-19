#include "dm9051_constants.h"
#include "hhal_mh2030_bitbang.h"

static uint32_t periph_clock_spipin;
static uint32_t periph_clock_cs;
static uint32_t periph_clock_rst;
static struct gpio_t clkmo;
static struct gpio_t mi;
static struct gpio_t cs;
static struct gpio_t rst;

static const char *spi_info[] = {
#if defined(DMPLUG_INT)		
	"MH2030 ETHERNET SPI_Interface BIT-BANG / INT",
#else
	"MH2030 ETHERNET SPI_Interface BIT-BANG / POLL",
#endif
	"sck/mosi/miso/ PB5/PB3/PB4, cs/ PA15, rst PF7",
	"SPI bit-bang, no hardware clock divider", //no used!
	"SPI_INTERFACE_BIT-BANG",
};

const char *hhal_spi_info(int index)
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

/* SPI and GPIO Configuration for AT32F413 */
static void hal_init_parameters(void)
{
	periph_clock_spipin = RCC_AHBPeriph_GPIOB;
	periph_clock_cs = RCC_AHBPeriph_GPIOA;
	periph_clock_rst = RCC_AHBPeriph_GPIOF;
	clkmo.port = GPIOB;
	clkmo.pin = GPIO_Pin_3 | GPIO_Pin_5;
	mi.port = GPIOB;
	mi.pin = GPIO_Pin_4;
	cs.port = GPIOA;
	cs.pin = GPIO_Pin_15;
	rst.port = GPIOF;
	rst.pin = GPIO_Pin_7;
}

/* -----------------------------------------------------------------------
 * Full board-level init
 *
 * 1. SPI pins  : Disable JTAG (keep SWD), init PB3(SCK)/PB4(MISO)/PB5(MOSI)
 * 2. CS        : PA15 output, default HIGH (deselected)
 * 3. RST       : PF7 output, issue hardware reset pulse
 *
 * PA13/PA14 : SWDIO/SWCLK (J-Link SWD, left as-is)
 * ----------------------------------------------------------------------- */
void hal_spi_initialize(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	hal_init_parameters();

	/* --- Enable GPIO clocks (MH2030: GPIO is on AHB bus, no AFIO) --- */
	RCC_AHBPeriphClockCmd(periph_clock_spipin | periph_clock_cs | periph_clock_rst, ENABLE);

	/* --- SPI pins: PB3(SCK) PB5(MOSI) as output, PB4(MISO) as input ---
	 * MH2030 default debug is SWD only (PA13/PA14); PB3/PB4/PB5 are free GPIO. */
	GPIO_InitStructure.GPIO_Pin   = clkmo.pin; //GPIO_Pin_3 | GPIO_Pin_5;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
	GPIO_Init(clkmo.port, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin  = mi.pin;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(mi.port, &GPIO_InitStructure);

	PBout(3, 1);   /* SCK idle HIGH */
	PBout(5, 0);

	hal_transfer_spi_byte(0xff); /* warm-up byte */

	/* --- CS: PA15 output, deselect ---
	 * MH2030: PA15 is JTDI only when full JTAG enabled (not default);
	 * SWD (PA13/PA14) is the default debug interface, PA15 is free GPIO. */
	GPIO_InitStructure.GPIO_Pin   = cs.pin;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
	GPIO_Init(cs.port, &GPIO_InitStructure);
	PA15_CS_HIGH; //=dm9_hw_cs_high();

	/* --- RST: PF7 output, issue hardware reset pulse --- */
	GPIO_InitStructure.GPIO_Pin   = rst.pin; //GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
	GPIO_Init(rst.port, &GPIO_InitStructure);

	/* Hardware reset pulse for DM9051 via PF7 */
	PFout(7, 1);
	HAL_davicom_delay_ms(10);
	PFout(7, 0);
	HAL_davicom_delay_ms(3);
	PFout(7, 1);
	HAL_davicom_delay_ms(5);
}

void hal_stdpin_lo(void)
{
	PA15_CS_LOW;
}

void hal_stdpin_hi(void)
{
	PA15_CS_HIGH;
}

uint8_t hal_transfer_spi_byte(uint8_t TxData)
{
	u8 RxData = 0;
	u8 i;
	for (i = 0; i < 8; i++)
	{
		PBout(5, (TxData & 0x80) ? 1 : 0);
		TxData <<= 1;
		PBout(3, 0);
		RxData <<= 1;
		if (PBin(4)) RxData |= 0x01;
		PBout(3, 1);
	}
	return RxData;
}

void hal_transfer_spi_buffer(uint8_t *rx, uint8_t *tx, uint16_t len)
{
	uint16_t i;
	if (rx) {
		for (i = 0; i < len; i++)
			rx[i] = hal_transfer_spi_byte(0);
		return;
	}
	for (i = 0; i < len; i++)
		hal_transfer_spi_byte(tx[i]);
}

