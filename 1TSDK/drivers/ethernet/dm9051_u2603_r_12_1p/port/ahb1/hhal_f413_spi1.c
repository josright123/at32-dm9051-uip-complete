#include "at32f413_board.h"    /* MCU board support package */
#include "at32f413_clock.h"    /* MCU clock configuration */
#include "dm9051_constants.h"

/**
 * @brief GPIO port and pin structure for AT32F413
 */
struct gpio_t {
	gpio_type *port;
	uint16_t pin;
};

//static uint32_t periph_clock_spipin;
//static uint32_t periph_clock_cs;
//static uint32_t periph_clock_rst;
//static struct gpio_t clk;
//static struct gpio_t mo;
//static struct gpio_t mi;
//static struct gpio_t cs;
//static struct gpio_t rst;

static spi_type* master_spi_x = SPI1; //#define master_spi_x  SPI1

/* CS Pin Selection: change SPI1_CS_SEL below to select PA4 or PA15 */
#define SPI1_CS_PA4			0
#define SPI1_CS_PA15		1
#define SPI1_CS_SEL			SPI1_CS_PA4	/* << select: SPI1_CS_PA4 or SPI1_CS_PA15 */

static const char *spi_info[] = {
#if defined(DMPLUG_INT)		
	"AT32F413 ETHERNET SPI1 / INT",
#else
	"AT32F413 ETHERNET SPI1 / POLL",
#endif
#if SPI1_CS_SEL == SPI1_CS_PA15
	"sck/mosi/miso/ pa5/pa7/pa6, cs/ pa15",
#else
	"sck/mosi/miso/ pa5/pa7/pa6, cs/ pa4",
#endif
	"SPI1, dummy line", //no used!
	"SPI1 INTERFACE",
};

/* SPI and GPIO Configuration Macros for AT32F413 */
#define SPIDATA_CLK	    CRM_SPI1_PERIPH_CLOCK
#define GPIOPORT_CLK	CRM_GPIOA_PERIPH_CLOCK

#define SPIDATA_SPI	    SPI1
#define PINS_CLKMOMI	{GPIOA, GPIO_PINS_5 | GPIO_PINS_7 | GPIO_PINS_6,}

#define CSPORT				GPIOA
#if SPI1_CS_SEL == SPI1_CS_PA15
#define CSPIN		    	GPIO_PINS_15
#else
#define CSPIN		    	GPIO_PINS_4
#endif
//#define CS_GPIOPORT_CLK	CRM_GPIOB_PERIPH_CLOCK
//#define CSPORT			GPIOB
//#define CSPIN		    	GPIO_PINS_12

/* Static Configuration Data */
const static struct gpio_t p = PINS_CLKMOMI;
int apb2_speed, spi_speed;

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

///* SPI and GPIO Configuration for AT32F413 */
//static void hal_init_parameters(void)
//{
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
//	cs.port = GPIOA;
//	cs.pin = GPIO_Pin_15;
//	rst.port = GPIOF;
//	rst.pin = GPIO_Pin_7;
//	
//	master_spi_x = SPI1;
//}

//void hal_default_output_gpio(GPIO_InitTypeDef *gpio)
//{
//    GPIO_StructInit(gpio);
//    gpio->GPIO_Mode = GPIO_Mode_OUT;
//    gpio->GPIO_Speed = GPIO_Speed_50MHz;
//    gpio->GPIO_OType = GPIO_OType_PP;
//    gpio->GPIO_PuPd = GPIO_PuPd_UP;
//}

//void hal_default_af_gpio(GPIO_InitTypeDef *gpio)
//{
//    GPIO_StructInit(gpio);
//    gpio->GPIO_Mode = GPIO_Mode_AF;
//    gpio->GPIO_Speed = GPIO_Speed_50MHz;
//    gpio->GPIO_OType = GPIO_OType_PP;
//    gpio->GPIO_PuPd = GPIO_PuPd_NOPULL;
//}

static spi_init_type spi_init_struct; // Make it static global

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
	//spi_init_type spi_init_struct;
	gpio_init_type gpio_init_struct;
	
#if SPI1_CS_SEL == SPI1_CS_PA15
	crm_periph_clock_enable(CRM_IOMUX_PERIPH_CLOCK, TRUE); //Non-f437,iomux-config
	gpio_pin_remap_config(SWJTAG_GMUX_010, TRUE); //Non-f437,iomux-config
#endif
	/* Enable SPI1 peripheral clock */
	crm_periph_clock_enable(SPIDATA_CLK, TRUE);
	
	/* Initialize SPI configuration structure */
	spi_default_para_init(&spi_init_struct);
	
	/* Configure SPI1 parameters */
	spi_init_struct.transmission_mode = SPI_TRANSMIT_FULL_DUPLEX;
	spi_init_struct.master_slave_mode = SPI_MODE_MASTER;
	spi_init_struct.mclk_freq_division = SPI_MCLK_DIV_4; //SPI_MCLK_DIV_2;        /* SPI clock = PCLK/4 */
	spi_init_struct.first_bit_transmission = SPI_FIRST_BIT_MSB;
	spi_init_struct.frame_bit_num = SPI_FRAME_8BIT;
	spi_init_struct.clock_polarity = SPI_CLOCK_POLARITY_LOW;    /* CPOL = 0 */
	spi_init_struct.clock_phase = SPI_CLOCK_PHASE_1EDGE;        /* CPHA = 0 */

	/* Initialize and enable SPI1 */
	spi_init(SPIDATA_SPI, &spi_init_struct);
	spi_enable(SPIDATA_SPI, TRUE);

	/* Enable GPIOA peripheral clock */
	crm_periph_clock_enable(GPIOPORT_CLK, TRUE);

	/* Enable GPIOB peripheral clock */ //[Add for CS is GPIOB which is different to SPI mo/mi/clk]
	//crm_periph_clock_enable(CS_GPIOPORT_CLK, TRUE);

	/* Configure CS (Chip Select) GPIO as output */
	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_mode = GPIO_MODE_OUTPUT;
	gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
	gpio_init_struct.gpio_pins = CSPIN;
	gpio_init(CSPORT, &gpio_init_struct);
	
	/* Set CS high (inactive) initially */
	gpio_bits_set(CSPORT, CSPIN);

	/* Configure SPI pins (SCK, MOSI, MISO) as alternate function */
	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
	gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
	gpio_init_struct.gpio_pins = p.pin;
	gpio_init(p.port, &gpio_init_struct);

	crm_clocks_freq_type crm_clocks_freq_struct = {0};
	crm_clocks_freq_get(&crm_clocks_freq_struct);	
	apb2_speed = (crm_clocks_freq_struct.apb2_freq / 1000000);
	spi_speed = (crm_clocks_freq_struct.apb2_freq / 1000000) / (2 << spi_init_struct.mclk_freq_division);
		
{
		crm_clocks_freq_type crm_clocks_freq_struct = {0};
		crm_clocks_freq_get(&crm_clocks_freq_struct);

		printf("CLK:%d(sclk_freq) %d %d(apb2_freq) %d(apb1_freq) \r\n",
			crm_clocks_freq_struct.sclk_freq,
			crm_clocks_freq_struct.ahb_freq,
			crm_clocks_freq_struct.apb2_freq,
			crm_clocks_freq_struct.apb1_freq);
		printf("SPI CLK use %s %dMhz, set to %dMhz\r\n", 
			"apb2_freq", 
			(crm_clocks_freq_struct.apb2_freq / 1000000),
			(crm_clocks_freq_struct.apb2_freq / 1000000) / (2 << spi_init_struct.mclk_freq_division));
}	
}

/* --- CS pin (PA15) ------------------------------------------------------- */

void hal_stdpin_lo(void)
{
	gpio_bits_reset(CSPORT, CSPIN);
}

void hal_stdpin_hi(void)
{
	gpio_bits_set(CSPORT, CSPIN);
}

uint8_t hal_transfer_spi_byte(uint8_t byte)
{
	uint32_t timeout;

	timeout = 1000000u;
	while (spi_i2s_flag_get(master_spi_x, SPI_I2S_TDBE_FLAG) == RESET) {
	if (--timeout == 0u) {
	    return 0x00u;
	}
	}
	spi_i2s_data_transmit(master_spi_x, byte);

	timeout = 1000000u;
	while (spi_i2s_flag_get(master_spi_x, SPI_I2S_RDBF_FLAG) == RESET) {
	if (--timeout == 0u) {
	    return 0x00u;
	}
	}
	return (uint8_t)spi_i2s_data_receive(master_spi_x);
}

void hal_transfer_spi_buffer(uint8_t *rx, uint8_t *tx, uint16_t len)
{
	uint16_t i;
	if (rx) {
		for (i = 0; i < len; i++)
			rx[i] = hal_transfer_spi_byte(0);
		return;
	}
	for (i = 0; i < len; i++) {
		hal_transfer_spi_byte(tx[i]);
	}
}

