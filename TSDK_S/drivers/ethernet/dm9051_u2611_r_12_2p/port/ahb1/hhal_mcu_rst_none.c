#include "../../core/dm9051_hal.h"
#include "../dm9051_port.h"
#define RST8_PIN	GPIO_PINS_8

void hhal_rst_initialize(void)
{
//	gpio_init_type gpio_init_struct;
//	crm_periph_clock_enable(CRM_GPIOB_PERIPH_CLOCK, TRUE);
//	gpio_default_para_init(&gpio_init_struct);
//	gpio_init_struct.gpio_pins = RST8_PIN;
//	gpio_init(GPIOB, &gpio_init_struct);
//	gpio_bits_set(GPIOB, RST8_PIN);
}

void hhal_rst_lo(void)
{
//	gpio_bits_reset(GPIOB, RST8_PIN);
}

void hhal_rst_hi(void)
{
//	gpio_bits_set(GPIOB, RST8_PIN);
}
