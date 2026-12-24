#include "dm9051_constants.h"
#include "mh20xx.h"
/**
 * @brief GPIO port and pin structure for AT32F413
 */
struct gpio_t {
	GPIO_TypeDef *port;
	uint32_t pin;
};
void dm9_hw_cs_low(void);
void dm9_hw_cs_high(void);

static uint32_t periph_clock_spipin;
static uint32_t periph_clock_cs;
static uint32_t periph_clock_rst;
static struct gpio_t clk;
static struct gpio_t mo;
static struct gpio_t mi;
static struct gpio_t cs;
static struct gpio_t rst;
static SPI_TypeDef* master_spi_x;

static const char *spi_info[] = {
#if defined(DMPLUG_INT)		
	"MH2030 ETHERNET SPI1 / INT",
#else
	"MH2030 ETHERNET SPI1 / POLL",
#endif
	"sck/mosi/miso/ PB5/PB3/PB4, cs/ PA15, rst PF7",
	"SPI1, dummy line", //no used!
	"SPI1 INTERFACE",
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
	
	clk.port = GPIOB;
	clk.pin = GPIO_Pin_3; //+GPIO_PinSource3
	mo.port = GPIOB;
	mo.pin = GPIO_Pin_5; //+GPIO_PinSource5
	
	mi.port = GPIOB;
	mi.pin = GPIO_Pin_4; //+GPIO_PinSource4
	cs.port = GPIOA;
	cs.pin = GPIO_Pin_15;
	rst.port = GPIOF;
	rst.pin = GPIO_Pin_7;
	
	master_spi_x = SPI1;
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

static void deselect_dm9051(void)
{
    hal_stdpin_hi();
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

    RCC_AHBPeriphClockCmd(periph_clock_spipin | periph_clock_cs | periph_clock_rst, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);

    hal_default_output_gpio(&gpio);
    gpio.GPIO_Pin = cs.pin;
    GPIO_Init(cs.port, &gpio);
    deselect_dm9051(); //dm9_hw_cs_high();

    hal_default_output_gpio(&gpio);
    gpio.GPIO_Pin = rst.pin;
    GPIO_Init(rst.port, &gpio);

	/* Hardware reset pulse for DM9051 via PF7 */
	GPIO_SetBits(rst.port, rst.pin); //PFout(7, 1);
	HAL_davicom_delay_ms(10);
	GPIO_ResetBits(rst.port, rst.pin); //PFout(7, 0);
	HAL_davicom_delay_ms(3);
	GPIO_SetBits(rst.port, rst.pin); //PFout(7, 1);
	HAL_davicom_delay_ms(5);

    GPIO_PinAFConfig(clk.port, GPIO_PinSource3, GPIO_AF_0);
    GPIO_PinAFConfig(mi.port, GPIO_PinSource4, GPIO_AF_0);
    GPIO_PinAFConfig(mo.port, GPIO_PinSource5, GPIO_AF_0);

    hal_default_af_gpio(&gpio);
    gpio.GPIO_Pin = clk.pin;
    GPIO_Init(clk.port, &gpio);

    hal_default_af_gpio(&gpio);
    gpio.GPIO_Pin = mo.pin;
    GPIO_Init(mo.port, &gpio);

    hal_default_af_gpio(&gpio);
    gpio.GPIO_Pin = mi.pin;
    gpio.GPIO_PuPd = GPIO_PuPd_UP;               // MISO pull-up: detect if DM9051A drives it
    GPIO_Init(mi.port, &gpio);

    SPI_I2S_DeInit(master_spi_x);
    SPI_StructInit(&spi);
    spi.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
    spi.SPI_Mode = SPI_Mode_Master;
    spi.SPI_DataSize = SPI_DataSize_8b;
    spi.SPI_CPOL = SPI_CPOL_Low;
    spi.SPI_CPHA = SPI_CPHA_1Edge;
    spi.SPI_NSS = SPI_NSS_Soft;
    spi.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;   // 72MHz / 4 = 18MHz
    spi.SPI_FirstBit = SPI_FirstBit_MSB;
    spi.SPI_CRCPolynomial = 7;
    SPI_Init(master_spi_x, &spi);
    SPI_RxFIFOThresholdConfig(master_spi_x, SPI_RxFIFOThreshold_QF);
    SPI_Cmd(master_spi_x, ENABLE);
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

uint8_t hal_transfer_spi_byte(uint8_t TxData)
{
    uint32_t timeout;

    timeout = 1000000u;
    while (SPI_I2S_GetFlagStatus(master_spi_x, SPI_I2S_FLAG_TXE) == RESET) {
        if (--timeout == 0u) {
            return 0x00u;
        }
    }
    SPI_SendData8(master_spi_x, TxData);

    timeout = 1000000u;
    while (SPI_I2S_GetFlagStatus(master_spi_x, SPI_I2S_FLAG_RXNE) == RESET) {
        if (--timeout == 0u) {
            return 0x00u;
        }
    }
    return SPI_ReceiveData8(master_spi_x);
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

