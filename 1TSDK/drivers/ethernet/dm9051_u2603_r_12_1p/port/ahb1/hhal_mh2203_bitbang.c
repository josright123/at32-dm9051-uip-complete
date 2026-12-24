//#include <stdio.h>
//#include <stdint.h>
#include "dm9051_constants.h"
#include "hhal_mh2203_bitbang.h"

static const char *spi_info[] = {
#if defined(DMPLUG_INT)		
	"MH2203 BIT-BANG / INT",
#else
	"MH2203 BIT-BANG / POLL",
#endif
	"sck/mosi/miso/ PB5/PB3/PB4, cs/ PA15, rst PF7",
	"SPI bit-bang, no hardware clock divider", //no used!
	"SPI BIT-BANG",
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

/* -----------------------------------------------------------------------
 * Hardware reset pulse for DM9051 via PF7
 * ----------------------------------------------------------------------- */
static void dm9_hw_reset(void)
{
	PFout(7) = 1;
	HAL_davicom_delay_ms(10); //HAL_delay_ms(10);
	PFout(7) = 0;
	HAL_davicom_delay_ms(3); //HAL_delay_ms(3);
	PFout(7) = 1;
	HAL_davicom_delay_ms(5); //HAL_delay_ms(5);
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

	/* --- SPI pins: PB3(SCK) PB5(MOSI) output, PB4(MISO) input --- */
//	udp_print("[SPI_BITBANG_Init] Disabling JTAG (keep SWD) to free PA15/PB3/PB4\n");
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
	GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_3 | GPIO_Pin_5;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_4;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	PBout(3) = 1;   /* SCK idle HIGH */
	PBout(5) = 0;

	hal_transfer_spi_byte(0xff); /* warm-up byte */

	/* --- CS: PA15 output, deselect --- */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	hal_stdpin_hi();

	/* --- RST: PF7 output, issue reset pulse --- */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOF, ENABLE);
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOF, &GPIO_InitStructure);
	dm9_hw_reset();

//	udp_print("[SPI_BITBANG_Init] Done\n");
}

void hal_stdpin_lo(void)
{
	PA15_CS = 0;
}

void hal_stdpin_hi(void)
{
	PA15_CS = 1;
}

/* -----------------------------------------------------------------------
 * SPI bit-bang core
 * PB3: SCK   PB4: MISO   PB5: MOSI
 * Mode: CPOL=1 (idle HIGH), data sampled on falling SCK edge
 * ----------------------------------------------------------------------- */
//uint8_t SPI_ReadWriteByte(uint8_t TxData)
//{
//}
uint8_t hal_transfer_spi_byte(uint8_t TxData)
{
	u8 RxData = 0;
	u8 i;
	for (i = 0; i < 8; i++)
	{
		PBout(5) = (TxData & 0x80) ? 1 : 0;
		TxData <<= 1;
		PBout(3) = 0;
		RxData <<= 1;
		if (PBin(4)) RxData |= 0x01;
		PBout(3) = 1;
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

