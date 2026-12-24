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
 * @file    hhal_mh2203_spi1_dma.c
 * @brief   Hardware Abstraction Layer of DM9051 Ethernet Controller
 *
 * @details SPI1 + DMA1 hardware interface for MH2203 (Cortex-M3, SPL-based).
 *          DMA channel mapping (standard Cortex-M3 fixed map):
 *            DMA1 Channel2 : SPI1_RX
 *            DMA1 Channel3 : SPI1_TX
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

//#define DM9051_SPI               SPI1
//#define DM9051_SPI_RX_DMA        DMA1_Channel2
//#define DM9051_SPI_TX_DMA        DMA1_Channel3
//#define DM9051_SPI_RX_DMA_FLAG   DMA1_FLAG_TC2
//#define DM9051_SPI_TX_DMA_FLAG   DMA1_FLAG_TC3
#define DM9051_SPI_TIMEOUT       1000000u
#define DM9051A_SPI_DMA_TIMEOUT   1000000u

/**
 * @brief GPIO port and pin structure for MH2203
 */
struct gpio_t {
	GPIO_TypeDef *port;
	uint16_t pin;
};
void dm9_hw_cs_low(void);
void dm9_hw_cs_high(void);
static uint8_t dummy_tx = 0xFF;
static uint8_t dummy_rx = 0x00;

static const char *spi_info[] = {
//#if defined(DMPLUG_INT)		
//	"MH2203 SPI1_DMA / INT",
//#else
//	"MH2203 SPI1_DMA / POL",
//#endif
	"MH2203 SPI1_DMA",
	"sck/mosi/miso/ PB3/PB5/PB4, cs/ PA15, rst PF7",
	"SPI1_DMA, dummy line", //no used!
	"SPI Instance", //("SPI1_DMA MODE",)
};

static SPI_TypeDef* master_spi_x = SPI1; /* no 'const' allow */
static uint16_t dm9051_spi_prescaler = SPI_BaudRatePrescaler_4;
static const struct gpio_t cs = {
	GPIOA,
	GPIO_Pin_15
};
//#define DM9051_CS_PORT           GPIOA
//#define DM9051_CS_PIN            GPIO_Pin_15

//.#define DM9051_RST_PORT          GPIOF
//.#define DM9051_RST_PIN           GPIO_Pin_7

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
	dm9051_spi_prescaler = SPI_BaudRatePrescaler_2; //OK
	//dm9051_spi_prescaler = SPI_BaudRatePrescaler_4;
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
	//cs.port = GPIOA;
	//cs.pin  = GPIO_Pin_15;
	//master_spi_x = SPI1;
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
//	GPIO_SetBits(DM9051_RST_PORT, DM9051_RST_PIN);
//	HAL_davicom_delay_ms(10);
//	GPIO_ResetBits(DM9051_RST_PORT, DM9051_RST_PIN);
//	HAL_davicom_delay_ms(3);
//	GPIO_SetBits(DM9051_RST_PORT, DM9051_RST_PIN);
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
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);

	/* --- CS: PA15 output, deselect --- */
	gpio.GPIO_Pin   = cs.pin;
	gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
	gpio.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(cs.port, &gpio);
	deselect_dm9051();

	/* --- RST: PF7 output --- */
	//.gpio.GPIO_Pin   = DM9051_RST_PIN;
	//.gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
	//.gpio.GPIO_Speed = GPIO_Speed_50MHz;
	//.GPIO_Init(DM9051_RST_PORT, &gpio);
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
	SPI_I2S_DMACmd(master_spi_x, SPI_I2S_DMAReq_Rx | SPI_I2S_DMAReq_Tx, ENABLE);
	SPI_Cmd(master_spi_x, ENABLE);
}

/* ------------------------------------------------------------------------- */

static uint8_t wait_for_spi_idle(void)
{
	uint32_t timeout = DM9051_SPI_TIMEOUT;

	while (SPI_I2S_GetFlagStatus(master_spi_x, SPI_I2S_FLAG_BSY) == SET) {
		if (--timeout == 0u) {
			return 0u;
		}
	}

	return 1u;
}

static void finish_spi_transfer(void)
{
	(void)wait_for_spi_idle();
	while (SPI_I2S_GetFlagStatus(master_spi_x, SPI_I2S_FLAG_RXNE) == SET) {
		(void)SPI_I2S_ReceiveData(master_spi_x);
	}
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
	/* -------------------------------- */
	/* no extra: of: finish_spi_transfer(); */
}

/* -----------------------------------------------------------------------
 * DMA bulk transfer (used for packet read/write)
 * ----------------------------------------------------------------------- */
void hhal_spi_transfer_buffer(uint8_t *rx, const uint8_t *tx, uint16_t len)
{
	#define DM9051_SPI_RX_DMA        DMA1_Channel2
	#define DM9051_SPI_TX_DMA        DMA1_Channel3
	#define DM9051_SPI_RX_DMA_FLAG   DMA1_FLAG_TC2
	#define DM9051_SPI_TX_DMA_FLAG   DMA1_FLAG_TC3
	DMA_InitTypeDef dma;
	uint32_t timeout;

	if (len == 0u) {
		return;
	}

	if (!wait_for_spi_idle()) {
		return;
	}

	DMA_Cmd(DM9051_SPI_RX_DMA, DISABLE);
	DMA_Cmd(DM9051_SPI_TX_DMA, DISABLE);
	DMA_ClearFlag(DM9051_SPI_RX_DMA_FLAG | DM9051_SPI_TX_DMA_FLAG);

	/* --- RX DMA channel --- */
	DMA_DeInit(DM9051_SPI_RX_DMA);
	DMA_StructInit(&dma);
	dma.DMA_PeripheralBaseAddr = (uint32_t)&master_spi_x->DR;
	dma.DMA_MemoryBaseAddr     = (uint32_t)(rx ? rx : &dummy_rx);
	dma.DMA_DIR                = DMA_DIR_PeripheralSRC;
	dma.DMA_BufferSize         = len;
	dma.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
	dma.DMA_MemoryInc          = (rx == NULL) ? DMA_MemoryInc_Disable : DMA_MemoryInc_Enable;
	dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
	dma.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;
	dma.DMA_Mode               = DMA_Mode_Normal;
	dma.DMA_Priority           = DMA_Priority_VeryHigh;
	dma.DMA_M2M                = DMA_M2M_Disable;
	DMA_Init(DM9051_SPI_RX_DMA, &dma);

	/* --- TX DMA channel --- */
	DMA_DeInit(DM9051_SPI_TX_DMA);
	DMA_DeInit(DMA1_Channel3);
	dma.DMA_PeripheralBaseAddr = (uint32_t)&master_spi_x->DR;
	dma.DMA_MemoryBaseAddr     = (uint32_t)(tx ? tx : &dummy_tx);
	dma.DMA_DIR                = DMA_DIR_PeripheralDST;
	dma.DMA_BufferSize         = len;
	dma.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
	dma.DMA_MemoryInc          = (tx == NULL) ? DMA_MemoryInc_Disable : DMA_MemoryInc_Enable;
	dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
	dma.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;
	dma.DMA_Mode               = DMA_Mode_Normal;
	dma.DMA_Priority           = DMA_Priority_VeryHigh;
	dma.DMA_M2M                = DMA_M2M_Disable;
	DMA_Init(DM9051_SPI_TX_DMA, &dma);

	DMA_Cmd(DM9051_SPI_RX_DMA, ENABLE);
	DMA_Cmd(DM9051_SPI_TX_DMA, ENABLE);

	timeout = DM9051A_SPI_DMA_TIMEOUT * (uint32_t)len;
	while (DMA_GetFlagStatus(DM9051_SPI_RX_DMA_FLAG) == RESET) {
		if (--timeout == 0u) {
			DMA_Cmd(DM9051_SPI_TX_DMA, DISABLE);
			DMA_Cmd(DM9051_SPI_RX_DMA, DISABLE);
			return;
		}
	}

	timeout = DM9051A_SPI_DMA_TIMEOUT * (uint32_t)len;
	while (DMA_GetFlagStatus(DM9051_SPI_TX_DMA_FLAG) == RESET) {
		if (--timeout == 0u) {
			DMA_Cmd(DM9051_SPI_TX_DMA, DISABLE);
			DMA_Cmd(DM9051_SPI_RX_DMA, DISABLE);
			return;
		}
	}

	DMA_Cmd(DM9051_SPI_TX_DMA, DISABLE);
	DMA_Cmd(DM9051_SPI_RX_DMA, DISABLE);
	DMA_ClearFlag(DM9051_SPI_RX_DMA_FLAG | DM9051_SPI_TX_DMA_FLAG);

	wait_for_spi_idle();
	/* extra */
	finish_spi_transfer();
}
