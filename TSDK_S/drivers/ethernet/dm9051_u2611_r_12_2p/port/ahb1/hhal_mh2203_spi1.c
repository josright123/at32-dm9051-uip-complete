#include "../../core/dm9051_hal.h"
#include "../dm9051_port.h"
#include "mh22xx.h"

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
 *******************************************************************************
 * @file    hhal_mh2203_spi1.c
 * @brief   Hardware Abstraction Layer of DM9051 Ethernet Controller
 *
 * @details SPI1 hardware interface for MH2203 (Cortex-M3, SPL-based).
 *          Pin assignment:
 *            PB3 : SCK  (SPI1)
 *            PB4 : MISO (SPI1)
 *            PB5 : MOSI (SPI1)
 *            PA15: CS
 *            PF7 : RST
 *
 * @version 1.0.0
 * @author  Joseph CHANG
 * @copyright (c) 2023-2025 Davicom Semiconductor, Inc.
 * @date    2026-06-24
 *******************************************************************************
 */
 
#define DM9051_SPI_TIMEOUT       1000000u

/**
 * @brief GPIO port and pin structure for MH2203
 */
struct gpio_t {
	GPIO_TypeDef *port;
	uint16_t pin;
};
void dm9_hw_cs_low(void);
void dm9_hw_cs_high(void);

static const char *spi_info[] = {
//#if defined(DMPLUG_INT)		
//	"MH2203 SPI1 / INT",
//#else
//	"MH2203 SPI1 / POLL",
//#endif
	"MH2203 SPI1",
	"sck/mosi/miso/ PB3/PB5/PB4, cs/ PA15, rst PF7",
	"SPI1, dummy line", //no used!
	"SPI1 INTRFCE",
};

static SPI_TypeDef* master_spi_x = SPI1; /* no 'const' allow */
static uint16_t dm9051_spi_prescaler = SPI_BaudRatePrescaler_4;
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

/*
 * At the observed 128 MHz PCLK2, /2 gives 64 MHz theoretically.
 * Verify the SPI device and board limits before increasing the clock.
 * SPI_BaudRatePrescaler_2   64 MHz  fastest
 * SPI_BaudRatePrescaler_4   32 MHz
 * SPI_BaudRatePrescaler_8   16 MHz
 * SPI_BaudRatePrescaler_16   8 MHz
 * SPI_BaudRatePrescaler_32   4 MHz
 * SPI_BaudRatePrescaler_64   2 MHz  slowest
 */
void hhal_transport_configure_speed(void)
{
	dm9051_spi_prescaler = SPI_BaudRatePrescaler_4;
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

/* SPI and GPIO Configuration for MH2203 */
static void hal_init_parameters(void)
{
//	cs.port  = GPIOA;
//	cs.pin   = GPIO_Pin_15;
//	rst.port = GPIOF;
//	rst.pin  = GPIO_Pin_7;
//	master_spi_x = SPI1;
}

//.const void *hhal_spi_typedef(void)
//.{
//.	return master_spi_x;
//.}

uint32_t hhal_transport_busclk(void)
{
	return hhhal_mh2203_spi_speed_apb2();
}

uint32_t hhal_transport_divclk(void)
{
	return hhhal_mh2203_spi_speed_clkdiv(master_spi_x);
}

void hhal_transport_print_speed(void)
{
	hhhal_mh2203_spi_speed_print(master_spi_x);
}

//static void reset_dm9051_hardware(void)
//{
//	/* Hardware reset pulse for DM9051 via PF7 */
//	GPIO_SetBits(rst.port, rst.pin);
//	HAL_davicom_delay_ms(10);
//	GPIO_ResetBits(rst.port, rst.pin);
//	HAL_davicom_delay_ms(3);
//	GPIO_SetBits(rst.port, rst.pin);
//	HAL_davicom_delay_ms(5);
//}

static void deselect_dm9051(void)
{
	hhal_spi_cs_high();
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
void hhal_transport_initialize(void)
{
	GPIO_InitTypeDef gpio;
	SPI_InitTypeDef  spi;

	hal_init_parameters();

	/* --- Enable clocks --- */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
	                       RCC_APB2Periph_GPIOB |
	                       RCC_APB2Periph_GPIOF, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);

	/* --- CS: PA15 output, deselect --- */
	gpio.GPIO_Pin   = cs.pin;
	gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
	gpio.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(cs.port, &gpio);
	deselect_dm9051();

	/* --- RST: PF7 output --- */
	//.gpio.GPIO_Pin   = rst.pin;
	//.gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
	//.gpio.GPIO_Speed = GPIO_Speed_50MHz;
	//.GPIO_Init(rst.port, &gpio);
	//.reset_dm9051_hardware();

	/* --- SPI pins: disable JTAG to release PA15/PB3/PB4 --- */
	GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);
	/* Remap SPI1 from PA5/6/7 to PB3/4/5 */
	GPIO_PinRemapConfig(GPIO_Remap_SPI1, ENABLE);

	/* PB3(SCK), PB5(MOSI): AF push-pull output */
	gpio.GPIO_Pin   = DM9051_SCK_PIN;
	gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
	gpio.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DM9051_SCK_PORT, &gpio);

	gpio.GPIO_Pin   = DM9051_MOSI_PIN;
	gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
	gpio.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DM9051_MOSI_PORT, &gpio);

	/* PB4(MISO): floating input */
	gpio.GPIO_Pin   = DM9051_MISO_PIN;
	gpio.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
	gpio.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DM9051_MISO_PORT, &gpio);

	/* --- Configure SPI1 --- */
	SPI_I2S_DeInit(master_spi_x);
	SPI_StructInit(&spi);
	spi.SPI_Direction         = SPI_Direction_2Lines_FullDuplex;
	spi.SPI_Mode              = SPI_Mode_Master;
	spi.SPI_DataSize          = SPI_DataSize_8b;
	spi.SPI_CPOL              = SPI_CPOL_Low;
	spi.SPI_CPHA              = SPI_CPHA_1Edge;
	spi.SPI_NSS               = SPI_NSS_Soft;
	spi.SPI_BaudRatePrescaler = dm9051_spi_prescaler;
	spi.SPI_FirstBit          = SPI_FirstBit_MSB;
	spi.SPI_CRCPolynomial     = 7;
	SPI_Init(master_spi_x, &spi);
	SPI_Cmd(master_spi_x, ENABLE);
}

/* --- CS pin (PA15) ------------------------------------------------------- */

void hhal_spi_cs_low(void)
{
	GPIO_ResetBits(cs.port, cs.pin);
}

void hhal_spi_cs_high(void)
{
	GPIO_SetBits(cs.port, cs.pin);
}

/* -----------------------------------------------------------------------
 * SPI byte transfer (polled, used for single-byte register access)
 * ----------------------------------------------------------------------- */
uint8_t hhal_spi_transfer_byte(uint8_t TxData)
{
	uint32_t timeout;

	timeout = DM9051_SPI_TIMEOUT;
	while (SPI_I2S_GetFlagStatus(master_spi_x, SPI_I2S_FLAG_TXE) == RESET) {
		if (--timeout == 0u) {
			return 0x00u;
		}
	}
	SPI_I2S_SendData(master_spi_x, TxData);

	timeout = DM9051_SPI_TIMEOUT;
	while (SPI_I2S_GetFlagStatus(master_spi_x, SPI_I2S_FLAG_RXNE) == RESET) {
		if (--timeout == 0u) {
			return 0x00u;
		}
	}
	return (uint8_t)SPI_I2S_ReceiveData(master_spi_x);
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
