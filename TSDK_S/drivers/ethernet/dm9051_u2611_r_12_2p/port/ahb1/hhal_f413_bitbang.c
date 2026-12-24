#include "at32f413_board.h"
#include "at32f413_clock.h"
#include "../../core/opt/ahb1_header/hhhal_f413_spi_speed_print.h"

/* AT32F413 GPIOA ODT/IDT register addresses. */
#define GPIOA_ODT_ADDR	(GPIOA_BASE + 0x0CU)
#define GPIOA_IDT_ADDR	(GPIOA_BASE + 0x08U)

#define BITBAND_ALIAS(addr, bit) \
	(((addr) & 0xF0000000U) + 0x02000000U + \
	 (((addr) & 0x000FFFFFU) << 5) + ((bit) << 2))
#define BIT_ADDR(addr, bit) \
	(*(volatile uint32_t *)BITBAND_ALIAS((addr), (bit)))

#define PA_OUT(pin)	BIT_ADDR(GPIOA_ODT_ADDR, (pin))
#define PA_IN(pin)	BIT_ADDR(GPIOA_IDT_ADDR, (pin))

#define DM9051_SCK_PIN		5U
#define DM9051_MISO_PIN		6U
#define DM9051_MOSI_PIN		7U
#define DM9051_CS_PIN		4U

static const char *spi_info[] = {
	"AT32F413 BIT-BANG",
	"sck/mosi/miso/ pa5/pa7/pa6, cs/ pa4",
	"SPI bit-bang, no hardware clock divider",
	"SPI BIT-BANG",
};

static spi_type* master_spi_x = NULL;

void hhal_transport_configure_speed(void)
{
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
	if (index >= 0 && index < (int)(sizeof(spi_info) / sizeof(spi_info[0])))
		return spi_info[index];
	return spi_info[0];
}

const void *hhal_spi_typedef(void)
{
	return NULL;
}

uint32_t hhal_transport_busclk(void)
{
	return hhhal_f413_spi_speed_apb2();
}

uint32_t hhal_transport_divclk(void)
{
	return hhhal_f413_spi_speed_clkdiv(NULL);
}

void hhal_transport_print_speed(void)
{
//	atm_print("+$ [AT32F413] SPI bit-bang speed depends on CPU clock\r\n");
}

void hhal_transport_initialize(void)
{
	gpio_init_type gpio_init_struct;

	crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);

	/* SCK, MOSI and CS are outputs; MISO is an input. */
	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_mode = GPIO_MODE_OUTPUT;
	gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
	gpio_init_struct.gpio_pins = GPIO_PINS_4 | GPIO_PINS_5 | GPIO_PINS_7;
	gpio_init(GPIOA, &gpio_init_struct);

	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
	gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
	gpio_init_struct.gpio_pins = GPIO_PINS_6;
	gpio_init(GPIOA, &gpio_init_struct);

	PA_OUT(DM9051_CS_PIN) = 1U;
	PA_OUT(DM9051_SCK_PIN) = 0U;
	PA_OUT(DM9051_MOSI_PIN) = 0U;
}

void hhal_spi_cs_low(void)
{
	PA_OUT(DM9051_CS_PIN) = 0U;
}

void hhal_spi_cs_high(void)
{
	PA_OUT(DM9051_CS_PIN) = 1U;
}

/* SPI mode 0: CPOL=0, CPHA=0, sample MISO on the rising edge. */
uint8_t hhal_spi_transfer_byte(uint8_t tx_data)
{
	uint8_t rx_data = 0U;
	uint8_t i;

	for (i = 0U; i < 8U; i++) {
		PA_OUT(DM9051_MOSI_PIN) = (tx_data & 0x80U) ? 1U : 0U;
		tx_data <<= 1;
		PA_OUT(DM9051_SCK_PIN) = 1U;
		rx_data <<= 1;
		if (PA_IN(DM9051_MISO_PIN))
			rx_data |= 0x01U;
		PA_OUT(DM9051_SCK_PIN) = 0U;
	}

	return rx_data;
}

void hhal_spi_transfer_buffer(uint8_t *rx, const uint8_t *tx, uint16_t len)
{
	uint16_t i;

	if (rx) {
		for (i = 0U; i < len; i++)
			rx[i] = hhal_spi_transfer_byte(0U);
		return;
	}

	for (i = 0U; i < len; i++)
		hhal_spi_transfer_byte(tx[i]);
}
