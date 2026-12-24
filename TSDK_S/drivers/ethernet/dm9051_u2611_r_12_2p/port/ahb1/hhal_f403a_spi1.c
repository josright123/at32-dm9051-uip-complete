#include "at32f403a_407.h"
#include "../../core/dm9051_hal.h"
#include "../dm9051_port.h"
#include "../../core/dm9051.h"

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
 
#define DM9051_SPI_TIMEOUT       1000000u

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

/* CS Pin Selection: change SPI1_CS_SEL below to select PA4 or PA15 */
#define SPI1_CS_PA4			0
#define SPI1_CS_PA15		1
#define SPI1_CS_SEL			SPI1_CS_PA15	/* << select: SPI1_CS_PA4 or SPI1_CS_PA15 */

static const char *spi_info[] = {
//#if defined(DMPLUG_INT)		
//	"AT32F403A ETHERNET SPI1 / INT",
//#else
//	"AT32F403A ETHERNET SPI1 / POLL",
//#endif
	"AT32F403A SPI1",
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

static spi_type* master_spi_x = SPI1;

#if SPI1_CS_SEL == SPI1_CS_PA15
const static struct gpio_t gpio_cs = {GPIOA, GPIO_PINS_15};
#else
const static struct gpio_t gpio_cs = {GPIOA, GPIO_PINS_4};
#endif

const static struct gpio_t gpio_x = {
	GPIOA,
	GPIO_PINS_5 | 
	GPIO_PINS_7 | 
	GPIO_PINS_6}; //PINS_CLKMOMI;

/* Static Configuration Data */
//.typedef char dm9051_spi_mclk_div_valid_test[-1];
static spi_mclk_freq_div_type dm9051_spi_mclk_div = SPI_MCLK_DIV_4;
//int apb2_speed, spi_speed;

/*
 * Clock file documents a 240 MHz system / 120 MHz APB2 configuration.
 * Its fastest theoretical SPI clock is 60 MHz; verify device and board limits.
 * Current 120 MHz system / 60 MHz APB2 gives the speeds below:
 * SPI_MCLK_DIV_2   30 MHz     fastest
 * SPI_MCLK_DIV_4   15 MHz
 * SPI_MCLK_DIV_8    7.5 MHz
 * SPI_MCLK_DIV_16   3.75 MHz
 * SPI_MCLK_DIV_32   1.875 MHz
 * SPI_MCLK_DIV_64   0.9375 MHz slowest
 */
void hhal_transport_configure_speed(void)
{
	//dm9051_spi_mclk_div = SPI_MCLK_DIV_2;
	dm9051_spi_mclk_div = SPI_MCLK_DIV_4;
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
	return hhhal_f403a_spi_speed_apb2();
}

uint32_t hhal_transport_divclk(void)
{
	return hhhal_f403a_spi_speed_clkdiv(master_spi_x);
}

void hhal_transport_print_speed(void)
{
//	crm_clocks_freq_type clocks = {0};
//	uint32_t spi_div;
//	uint32_t spi_hz;

//	crm_clocks_freq_get(&clocks);

//	#if 0
//	atm_print("+$ [%s] CLK:%lu(sclk_freq)\r\n",
//		hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.sclk_freq); //"[DRIVER %s mode]", hal_active_interrupt_desc()
//	//atm_print("+$ [%s] CLK:%lu(ahb_freq)\r\n",
//	//	hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.ahb_freq); //"[DRIVER %s mode]", hal_active_interrupt_desc()
//	atm_print("+$ [%s] CLK:%lu(apb2_freq)*\r\n",
//		hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.apb2_freq); //"[DRIVER %s mode]", hal_active_interrupt_desc()
//	#if 0 //not this apbn
//	//atm_print("+$ [%s] CLK:%lu(apb1_freq)\r\n",
//	//	hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), (unsigned long)clocks.apb1_freq); //"[DRIVER %s mode]", hal_active_interrupt_desc()
//	#endif
//	#endif
//	if (master_spi_x) {
//		spi_div = 2U << (master_spi_x->ctrl1_bit.mdiv_l |
//			(master_spi_x->ctrl2_bit.mdiv_h << 3));
//		spi_hz = clocks.apb2_freq / spi_div;
//		atm_print("+$ [%s] spi_div:%lu *\r\n",
//			hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), spi_div); //"[DRIVER %s mode]", hal_active_interrupt_desc()
//		atm_print("+$ [%s] SPI CLK: apb2_freq %lu MHz / %lu = SPI %lu.%03lu MHz\r\n",
//			hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE), //"[DRIVER %s mode]", hal_active_interrupt_desc()
//			(unsigned long)(clocks.apb2_freq / 1000000),
//			(unsigned long)spi_div,
//			(unsigned long)(spi_hz / 1000000),
//			(unsigned long)((spi_hz % 1000000) / 1000));
//	} else {
//		atm_print("+$ [%s] SPI bit-bang speed requires measurement\r\n",
//			hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE)); //"[DRIVER %s mode]", hal_active_interrupt_desc()
//	}
//	atm_print("\r\n");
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



void hhal_transport_initialize(void)
{
//static 
spi_init_type spi_init_struct; // Make it static global
	//spi_init_type spi_init_struct;
	gpio_init_type gpio_init_struct;
	
//	printf("[DRIVER init] AT32F403A SPI1 Running...\r\n");

#if SPI_NSSPIN_SELECT == CS_PA15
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
	spi_init_struct.mclk_freq_division = dm9051_spi_mclk_div;
	spi_init_struct.first_bit_transmission = SPI_FIRST_BIT_MSB;
	spi_init_struct.frame_bit_num = SPI_FRAME_8BIT;
	spi_init_struct.clock_polarity = SPI_CLOCK_POLARITY_LOW;    /* CPOL = 0 */
	spi_init_struct.clock_phase = SPI_CLOCK_PHASE_1EDGE;        /* CPHA = 0 */

	/* Initialize and enable SPI1 */
	spi_init(master_spi_x, &spi_init_struct);
	spi_enable(master_spi_x, TRUE);

	/* Enable GPIOA peripheral clock */
	crm_periph_clock_enable(GPIOPORT_CLK, TRUE);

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
	gpio_init_struct.gpio_pins = gpio_x.pin; //pin
	gpio_init(gpio_x.port, &gpio_init_struct); //port

	/* Configure alternate function multiplexer for SPI pins */
//	gpio_pin_mux_config(gpio_x.port, m[0].source, m[0].mux);  /* SCK */
//	gpio_pin_mux_config(gpio_x.port, m[1].source, m[1].mux);  /* MOSI */
//	gpio_pin_mux_config(gpio_x.port, m[2].source, m[2].mux);  /* MISO */

//	crm_clocks_freq_type crm_clocks_freq_struct = {0};
//	crm_clocks_freq_get(&crm_clocks_freq_struct);	
//	apb2_speed = (crm_clocks_freq_struct.apb2_freq / 1000000);
//	spi_speed = (crm_clocks_freq_struct.apb2_freq / 1000000) / (2 << spi_init_struct.mclk_freq_division);
		
//{
//		crm_clocks_freq_type crm_clocks_freq_struct = {0};
//		crm_clocks_freq_get(&crm_clocks_freq_struct);

//		printf("CLK:%d(sclk_freq) %d %d(apb2_freq) %d(apb1_freq) \r\n",
//			crm_clocks_freq_struct.sclk_freq,
//			crm_clocks_freq_struct.ahb_freq,
//			crm_clocks_freq_struct.apb2_freq,
//			crm_clocks_freq_struct.apb1_freq);
//		printf("SPI CLK use %s %dMhz, set to %dMhz\r\n", 
//			"apb2_freq", 
//			(crm_clocks_freq_struct.apb2_freq / 1000000),
//			(crm_clocks_freq_struct.apb2_freq / 1000000) / (2 << spi_init_struct.mclk_freq_division));
//}	
}

/* --- CS pin (PA15) ------------------------------------------------------- */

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

