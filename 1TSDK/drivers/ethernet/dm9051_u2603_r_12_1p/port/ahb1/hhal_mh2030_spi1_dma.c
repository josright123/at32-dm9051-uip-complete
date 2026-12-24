#include "dm9051_constants.h"
#include "mh20xx.h"

#define DM9051_SPI               SPI1
#define DM9051_SPI_RX_DMA        DMA1_Channel2
#define DM9051_SPI_TX_DMA        DMA1_Channel3
#define DM9051_SPI_RX_DMA_FLAG   DMA1_FLAG_TC2
#define DM9051_SPI_TX_DMA_FLAG   DMA1_FLAG_TC3
#define DM9051_CS_PORT           GPIOA
#define DM9051_CS_PIN            GPIO_Pin_15
#define DM9051_SCK_PORT          GPIOB
#define DM9051_SCK_PIN           GPIO_Pin_3
#define DM9051_MOSI_PORT         GPIOB
#define DM9051_MOSI_PIN          GPIO_Pin_5
#define DM9051_MISO_PORT         GPIOB
#define DM9051_MISO_PIN          GPIO_Pin_4
#define DM9051_RST_PORT          GPIOF
#define DM9051_RST_PIN           GPIO_Pin_7
#define DM9051_SPI_TIMEOUT       1000000u

/**
 * @brief GPIO port and pin structure for AT32F413
 */
struct gpio_t {
	GPIO_TypeDef *port;
	uint32_t pin;
};
void dm9_hw_cs_low(void);
void dm9_hw_cs_high(void);

//static uint32_t periph_clock_spipin;
//static uint32_t periph_clock_cs;
//static uint32_t periph_clock_rst;
//static struct gpio_t clk;
//static struct gpio_t mo;
//static struct gpio_t mi;
static struct gpio_t cs;
//static struct gpio_t rst;
static SPI_TypeDef* master_spi_x;
//static DMA_TypeDef* dma_type_no;
//static uint32_t dma_CHy_rx, dma_CHy_tx;
//static uint16_t dmaReq_rx, dmaReq_tx;

static const char *spi_info[] = {
#if defined(DMPLUG_INT)		
	"MH2030 ETHERNET SPI1_DMA / INT",
#else
	"MH2030 ETHERNET SPI1_DMA / POL",
#endif
	"sck/mosi/miso/ PB5/PB3/PB4, cs/ PA15, rst PF7",
	"SPI1_DMA, dummy line", //no used!
	"SPI1_DMA INTERFACE",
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
//	periph_clock_spipin = RCC_AHBPeriph_GPIOB;
//	periph_clock_cs = RCC_AHBPeriph_GPIOA;
//	periph_clock_rst = RCC_AHBPeriph_GPIOF;
//	
//	clk.port = GPIOB;
//	clk.pin = GPIO_Pin_3; //+GPIO_PinSource3
//	mo.port = GPIOB;
//	mo.pin = GPIO_Pin_5; //+GPIO_PinSource5
//	
//	mi.port = GPIOB;
//	mi.pin = GPIO_Pin_4; //+GPIO_PinSource4
	cs.port = GPIOA;
	cs.pin = GPIO_Pin_15;
//	rst.port = GPIOF;
//	rst.pin = GPIO_Pin_7;
//	
	master_spi_x = SPI1;
//	
//	/* DMA extra */
//	dma_type_no = DMA1;
//	dma_CHy_rx = DMA1_CH2_SPI1_RX;
//	dma_CHy_tx = DMA1_CH3_SPI1_TX;
//	
//	dmaReq_rx = SPI_I2S_DMAReq_Rx;
//	dmaReq_tx = SPI_I2S_DMAReq_Tx;
	
}

void hal_default_output_gpio(GPIO_InitTypeDef *gpio)
{
    GPIO_StructInit(gpio);
    gpio->GPIO_Mode = GPIO_Mode_OUT;
    gpio->GPIO_Speed = GPIO_Speed_50MHz;
    gpio->GPIO_OType = GPIO_OType_PP;
    gpio->GPIO_PuPd = GPIO_PuPd_UP;
}

void hal_default_af_gpio(GPIO_InitTypeDef *gpio)
{
    GPIO_StructInit(gpio);
    gpio->GPIO_Mode = GPIO_Mode_AF;
    gpio->GPIO_Speed = GPIO_Speed_50MHz;
    gpio->GPIO_OType = GPIO_OType_PP;
    gpio->GPIO_PuPd = GPIO_PuPd_NOPULL;
}

static void reset_dm9051_hardware(void)
{
    GPIO_ResetBits(DM9051_RST_PORT, DM9051_RST_PIN);
    HAL_davicom_delay_ms(2); //Delay_Ms(2);
    GPIO_SetBits(DM9051_RST_PORT, DM9051_RST_PIN);
    HAL_davicom_delay_ms(10); //Delay_Ms(10);
}

static void deselect_dm9051(void)
{
    hal_stdpin_hi(); //GPIO_SetBits(DM9051_CS_PORT, DM9051_CS_PIN);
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
    GPIO_InitTypeDef gpio;
    SPI_InitTypeDef spi;

    hal_init_parameters();

//void hal_spi_initialize(void)
//{
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOB, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOF, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);

    DMA_RemapConfig(DMA1, DMA1_CH2_SPI1_RX);
    DMA_RemapConfig(DMA1, DMA1_CH3_SPI1_TX);

    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = DM9051_CS_PIN;
    gpio.GPIO_Mode = GPIO_Mode_OUT;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_OType = GPIO_OType_PP;
    gpio.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(DM9051_CS_PORT, &gpio);
    deselect_dm9051();

    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = DM9051_RST_PIN;
    gpio.GPIO_Mode = GPIO_Mode_OUT;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_OType = GPIO_OType_PP;
    gpio.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(DM9051_RST_PORT, &gpio);
    reset_dm9051_hardware();

    GPIO_PinAFConfig(GPIOB, GPIO_PinSource3, GPIO_AF_0);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource4, GPIO_AF_0);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource5, GPIO_AF_0);

    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = DM9051_SCK_PIN | DM9051_MOSI_PIN;
    gpio.GPIO_Mode = GPIO_Mode_AF;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_OType = GPIO_OType_PP;
    gpio.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOB, &gpio);

    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = DM9051_MISO_PIN;
    gpio.GPIO_Mode = GPIO_Mode_AF;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_OType = GPIO_OType_PP;
    gpio.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOB, &gpio);

    SPI_I2S_DeInit(DM9051_SPI);
    SPI_StructInit(&spi);
    spi.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
    spi.SPI_Mode = SPI_Mode_Master;
    spi.SPI_DataSize = SPI_DataSize_8b;
    spi.SPI_CPOL = SPI_CPOL_Low;
    spi.SPI_CPHA = SPI_CPHA_1Edge;
    spi.SPI_NSS = SPI_NSS_Soft;
    spi.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;
    spi.SPI_FirstBit = SPI_FirstBit_MSB;
    spi.SPI_CRCPolynomial = 7;
    SPI_Init(DM9051_SPI, &spi);
    SPI_RxFIFOThresholdConfig(DM9051_SPI, SPI_RxFIFOThreshold_QF);
    SPI_I2S_DMACmd(DM9051_SPI, SPI_I2S_DMAReq_Rx | SPI_I2S_DMAReq_Tx, ENABLE);
    SPI_Cmd(DM9051_SPI, ENABLE);
//}
}

/* ------------------------------------------------------------------------- */

static uint8_t wait_for_spi_idle(void)
{
    uint32_t timeout = DM9051_SPI_TIMEOUT;

    while (SPI_I2S_GetFlagStatus(DM9051_SPI, SPI_I2S_FLAG_BSY) == SET) {
        if (--timeout == 0u) {
            return 0u;
        }
    }

    return 1u;
}

static void finish_spi_transfer(void)
{
    (void)wait_for_spi_idle();
    while (SPI_I2S_GetFlagStatus(DM9051_SPI, SPI_I2S_FLAG_RXNE) == SET) {
        (void)SPI_ReceiveData8(DM9051_SPI);
    }
}

/* --- CS pin (PA15) ------------------------------------------------------- */

void hal_stdpin_lo(void)
{
	GPIO_ResetBits(cs.port, cs.pin);
}

void hal_stdpin_hi(void)
{
	GPIO_SetBits(cs.port, cs.pin);
}

/* -----------------------------------------------------------------------
 * SPI bit-bang core
 * PB3: SCK   PB4: MISO   PB5: MOSI
 * Mode: CPOL=1 (idle HIGH), data sampled on falling SCK edge
 * ----------------------------------------------------------------------- */
uint8_t hal_transfer_spi_byte(uint8_t TxData)
{
    #define DM9051A_SPI_DMA_TIMEOUT   1000000u
    uint32_t timeout;

    timeout = DM9051A_SPI_DMA_TIMEOUT;
    while (SPI_I2S_GetFlagStatus(master_spi_x, SPI_I2S_FLAG_TXE) == RESET) {
        if (--timeout == 0u) {
            return 0x00u;
        }
    }
    SPI_SendData8(master_spi_x, TxData);

    timeout = DM9051A_SPI_DMA_TIMEOUT;
    while (SPI_I2S_GetFlagStatus(master_spi_x, SPI_I2S_FLAG_RXNE) == RESET) {
        if (--timeout == 0u) {
            return 0x00u;
        }
    }
    return SPI_ReceiveData8(master_spi_x);
    /* -------------------------------- */
    /* -------------------------------- */
    /* no extra: of: finish_spi_transfer(); */
}

// void transfer_spi_rx_buffer(uint8_t *rx, uint16_t len)
// {
// 	transfer_spi_dma_buffer(rx, &dm9051_dummy_tx_byte, len);
// 	/* extra */
// 	finish_spi_transfer();
// }

// void transfer_spi_tx_buffer(const uint8_t *tx, uint16_t len)
// {
// 	transfer_spi_dma_buffer(&dm9051_dummy_rx_byte, tx, len);
// 	/* extra */
// 	finish_spi_transfer();
// }

void hal_transfer_spi_buffer(uint8_t *rx, uint8_t *tx, uint16_t len)
{
//static uint8_t transfer_spi_dma_buffer(uint8_t *rx, const uint8_t *tx, uint16_t len)
//{
    DMA_InitTypeDef dma;
    uint32_t timeout;

    if (len == 0u) {
        return; //1u;
    }

    if (!wait_for_spi_idle()) {
        return; //0u;
    }

//    configure_spi_dma_transfer(rx, tx, len);
    DMA_Cmd(DM9051_SPI_RX_DMA, DISABLE);
    DMA_Cmd(DM9051_SPI_TX_DMA, DISABLE);
    DMA_ClearFlag(DM9051_SPI_RX_DMA_FLAG | DM9051_SPI_TX_DMA_FLAG);

    DMA_DeInit(DM9051_SPI_RX_DMA);
    DMA_StructInit(&dma);
    dma.DMA_PeripheralBaseAddr = (uint32_t)&DM9051_SPI->DR;
    dma.DMA_MemoryBaseAddr = (uint32_t)rx;
    dma.DMA_DIR = DMA_DIR_PeripheralSRC;
    dma.DMA_BufferSize = len;
    dma.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    dma.DMA_MemoryInc = (rx == NULL) ? DMA_MemoryInc_Disable : DMA_MemoryInc_Enable;
    dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    dma.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    dma.DMA_Mode = DMA_Mode_Normal;
    dma.DMA_Priority = DMA_Priority_VeryHigh;
    dma.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DM9051_SPI_RX_DMA, &dma);

    DMA_DeInit(DM9051_SPI_TX_DMA);
    DMA_StructInit(&dma);
    dma.DMA_PeripheralBaseAddr = (uint32_t)&DM9051_SPI->DR;
    dma.DMA_MemoryBaseAddr = (uint32_t)tx;
    dma.DMA_DIR = DMA_DIR_PeripheralDST;
    dma.DMA_BufferSize = len;
    dma.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    dma.DMA_MemoryInc = (tx == NULL) ? DMA_MemoryInc_Disable : DMA_MemoryInc_Enable;
    dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    dma.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    dma.DMA_Mode = DMA_Mode_Normal;
    dma.DMA_Priority = DMA_Priority_VeryHigh;
    dma.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DM9051_SPI_TX_DMA, &dma);


    DMA_Cmd(DM9051_SPI_RX_DMA, ENABLE);
    DMA_Cmd(DM9051_SPI_TX_DMA, ENABLE);

    timeout = DM9051_SPI_TIMEOUT * (uint32_t)len;
    while (DMA_GetFlagStatus(DM9051_SPI_RX_DMA_FLAG) == RESET) {
        if (--timeout == 0u) {
            DMA_Cmd(DM9051_SPI_TX_DMA, DISABLE);
            DMA_Cmd(DM9051_SPI_RX_DMA, DISABLE);
            return; //0u;
        }
    }

    timeout = DM9051_SPI_TIMEOUT * (uint32_t)len;
    while (DMA_GetFlagStatus(DM9051_SPI_TX_DMA_FLAG) == RESET) {
        if (--timeout == 0u) {
            DMA_Cmd(DM9051_SPI_TX_DMA, DISABLE);
            DMA_Cmd(DM9051_SPI_RX_DMA, DISABLE);
            return; //0u;
        }
    }

    DMA_Cmd(DM9051_SPI_TX_DMA, DISABLE);
    DMA_Cmd(DM9051_SPI_RX_DMA, DISABLE);
    DMA_ClearFlag(DM9051_SPI_RX_DMA_FLAG | DM9051_SPI_TX_DMA_FLAG);

    wait_for_spi_idle();
//}
	/* extra */
	finish_spi_transfer();
}

