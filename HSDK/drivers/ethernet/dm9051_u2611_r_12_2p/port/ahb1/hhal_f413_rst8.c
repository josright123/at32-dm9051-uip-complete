//#include "at32f413_board.h"
//#include "at32f413_clock.h"
#include "at32f413.h"

#define F413_RST8_PIN	GPIO_PINS_8

void hhal_rst_initialize(void)
{
	gpio_init_type gpio_init_struct;

	crm_periph_clock_enable(CRM_GPIOB_PERIPH_CLOCK, TRUE);

	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_mode = GPIO_MODE_OUTPUT;
	gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
	gpio_init_struct.gpio_pins = F413_RST8_PIN;
	gpio_init(GPIOB, &gpio_init_struct);

	gpio_bits_set(GPIOB, F413_RST8_PIN);
}

void hhal_rst_lo(void)
{
	gpio_bits_reset(GPIOB, F413_RST8_PIN);
}

void hhal_rst_hi(void)
{
	gpio_bits_set(GPIOB, F413_RST8_PIN);
}
