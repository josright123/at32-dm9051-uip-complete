/**
 * @file    hhal_f413_rst8.c
 * @brief   DM9051 hardware reset terminal (AT32F413, PB8 by default).
 *
 * Implements the reset part of the dm9051_port.h contract:
 * hhal_rst_initialize(), hhal_rst_lo(), hhal_rst_hi().
 * Pulse timing is owned by core/hal.c (hal_platform_reset());
 * this file owns only the pin and its level.
 */
#include "at32f413.h"

/* ------------------------------------------------------------------ */
/* Board pin selection: change this block only.                        */
/* Each item may also be overridden from the project preprocessor       */
/* settings; the defaults below match the reference board (PB8).       */
/* ------------------------------------------------------------------ */
#ifndef DM9051_RST_GPIO_PORT
#define DM9051_RST_GPIO_PORT    GPIOB                       /* RST port */
#endif
#ifndef DM9051_RST_GPIO_PIN
#define DM9051_RST_GPIO_PIN     GPIO_PINS_8                 /* RST = PB8 */
#endif
#ifndef DM9051_RST_GPIO_CLK
#define DM9051_RST_GPIO_CLK     CRM_GPIOB_PERIPH_CLOCK      /* port clock */
#endif
#ifndef DM9051_RST_PIN_NAME
#define DM9051_RST_PIN_NAME     "PB8"                       /* for logs */
#endif

void hhal_rst_initialize(void)
{
	gpio_init_type gpio_init_struct;

	crm_periph_clock_enable(DM9051_RST_GPIO_CLK, TRUE);

	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_mode = GPIO_MODE_OUTPUT;
	gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
	gpio_init_struct.gpio_pins = DM9051_RST_GPIO_PIN;
	gpio_init(DM9051_RST_GPIO_PORT, &gpio_init_struct);

	gpio_bits_set(DM9051_RST_GPIO_PORT, DM9051_RST_GPIO_PIN);
}

void hhal_rst_lo(void)
{
	gpio_bits_reset(DM9051_RST_GPIO_PORT, DM9051_RST_GPIO_PIN);
}

void hhal_rst_hi(void)
{
	gpio_bits_set(DM9051_RST_GPIO_PORT, DM9051_RST_GPIO_PIN);
}
