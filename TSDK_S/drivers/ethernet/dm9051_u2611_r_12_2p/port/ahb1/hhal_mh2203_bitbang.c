#include "../../core/dm9051_hal.h"
#include "../dm9051_port.h"
#include "mh22xx.h"

/* GPIO bit-band access (MH2203: SCK PB3, MISO PB4, MOSI PB5, CS PA15) */
#define BITBAND(addr, bitnum) ((addr & 0xF0000000) + 0x2000000 + ((addr & 0xFFFFF) << 5) + (bitnum << 2))
#define MEM_ADDR(addr)        *((volatile unsigned long *)(addr))
#define BIT_ADDR(addr, bitnum) MEM_ADDR(BITBAND(addr, bitnum))
#define GPIOA_ODR_Addr (GPIOA_BASE + 12)
#define GPIOB_ODR_Addr (GPIOB_BASE + 12)
#define GPIOB_IDR_Addr (GPIOB_BASE + 8)
#define PAout(n) BIT_ADDR(GPIOA_ODR_Addr, n)
#define PBout(n) BIT_ADDR(GPIOB_ODR_Addr, n)
#define PBin(n)  BIT_ADDR(GPIOB_IDR_Addr, n)
#define PA15_CS  PAout(15)
static uint32_t hhhal_mh2203_spi_speed_apb2(void)
{
	RCC_ClocksTypeDef clocks;
	RCC_GetClocksFreq(&clocks);
	return clocks.PCLK2_Frequency;
}

static uint32_t hhhal_mh2203_spi_speed_clkdiv(const SPI_TypeDef *spi_x)
{
	if (spi_x)
		return 2U << ((spi_x->CR1 & SPI_CR1_BR) >> 3);
	return 0;
}

static void hhhal_mh2203_spi_speed_print(const SPI_TypeDef *spi_x)
{
	(void)spi_x;
}

/**
 * @brief GPIO port and pin structure for MH2203
 */
struct gpio_t {
	GPIO_TypeDef *port;
	uint16_t pin;
};

static const char *spi_info[] = {
//#if defined(DMPLUG_INT)		
//	"MH2203 BIT-BANG / INT",
//#else
//	"MH2203 BIT-BANG / POLL",
//#endif
	"MH2203 BIT-BANG",
	"sck/mosi/miso/ PB5/PB3/PB4, cs/ PA15, rst PF7",
	"SPI bit-bang, no hardware clock divider", //no used!
	"SPI BIT-BANG",
};

static const struct gpio_t cs = {
	GPIOA,
	GPIO_Pin_15
};
//static const struct gpio_t rst = {
//	GPIOF,
//	GPIO_Pin_7
//};

#define DM9051_SCK_PORT          GPIOB
#define DM9051_SCK_PIN           GPIO_Pin_3
#define DM9051_MOSI_PORT         GPIOB
#define DM9051_MOSI_PIN          GPIO_Pin_5
#define DM9051_MISO_PORT         GPIOB
#define DM9051_MISO_PIN          GPIO_Pin_4

void hhal_transport_configure_speed(void)
{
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

//.const void *hhal_spi_typedef(void)
//.{
//.	return NULL;
//.}

uint32_t hhal_transport_busclk(void)
{
	return hhhal_mh2203_spi_speed_apb2();
}

uint32_t hhal_transport_divclk(void)
{
	return hhhal_mh2203_spi_speed_clkdiv(NULL);
}

void hhal_transport_print_speed(void)
{
	hhhal_mh2203_spi_speed_print(NULL);
}

/* -----------------------------------------------------------------------
 * Hardware reset pulse for DM9051 via PF7
 * ----------------------------------------------------------------------- */
//static void reset_dm9051_hardware(void)
//{
//	PFout(7) = 1;
//	HAL_davicom_delay_ms(10); //HAL_delay_ms(10);
//	PFout(7) = 0;
//	HAL_davicom_delay_ms(3); //HAL_delay_ms(3);
//	PFout(7) = 1;
//	HAL_davicom_delay_ms(5); //HAL_delay_ms(5);
//}

/* -----------------------------------------------------------------------
 * Full board-level init
 *
 * 1. SPI pins  : Disable JTAG (keep SWD), init PB3(SCK)/PB4(MISO)/PB5(MOSI)
 * 2. CS        : PA15 output, default HIGH (deselected)
 * 3. RST       : PF7 output, issue hardware reset pulse
 *
 * PA13/PA14 : SWDIO/SWCLK (J-Link SWD, left as-is)
 * ----------------------------------------------------------------------- */
void hhal_transport_initialize(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	/* --- SPI pins: PB3(SCK) PB5(MOSI) output, PB4(MISO) input --- */
//	udp_print("[SPI_BITBANG_Init] Disabling JTAG (keep SWD) to free PA15/PB3/PB4\n");
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
	                       RCC_APB2Periph_GPIOB |
	                       RCC_APB2Periph_GPIOF, ENABLE);

	GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

	//RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

	GPIO_InitStructure.GPIO_Pin   = DM9051_SCK_PIN;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DM9051_SCK_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin   = DM9051_MOSI_PIN;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DM9051_MOSI_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin  = DM9051_MISO_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(DM9051_MISO_PORT, &GPIO_InitStructure);

	PBout(3) = 1;   /* SCK idle HIGH */
	PBout(5) = 0;

	hhal_spi_transfer_byte(0xff); /* warm-up byte */

	/* --- CS: PA15 output, deselect --- */
	//RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	GPIO_InitStructure.GPIO_Pin   = cs.pin;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(cs.port, &GPIO_InitStructure);
	hhal_spi_cs_high(); // PAout(15) = 1;

	/* --- RST: PF7 output, issue reset pulse --- */
	//RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOF, ENABLE);

	//.GPIO_InitStructure.GPIO_Pin   = rst.pin;
	//.GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	//.GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	//.GPIO_Init(rst.port, &GPIO_InitStructure);
	//.reset_dm9051_hardware();
}

void hhal_spi_cs_low(void)
{
	PA15_CS = 0; // PAout(15) = 0;
}

void hhal_spi_cs_high(void)
{
	PA15_CS = 1; // PAout(15) = 1;
}

/* -----------------------------------------------------------------------
 * SPI bit-bang core
 * PB3: SCK   PB4: MISO   PB5: MOSI
 * Mode: CPOL=1 (idle HIGH), data sampled on falling SCK edge
 * ----------------------------------------------------------------------- */
//uint8_t SPI_ReadWriteByte(uint8_t TxData)
//{
//}
uint8_t hhal_spi_transfer_byte(uint8_t TxData)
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

void hhal_spi_transfer_buffer(uint8_t *rx, const uint8_t *tx, uint16_t len)
{
	uint16_t i;
	if (rx) {
		for (i = 0; i < len; i++)
			rx[i] = hhal_spi_transfer_byte(0);
		return;
	}
	for (i = 0; i < len; i++)
		hhal_spi_transfer_byte(tx[i]);
}
