/**
 * @file    hhal_f413_int7.c
 * @brief   DM9051 external interrupt terminal (AT32F413, PC7 / EXINT7).
 *
 * Implements the interrupt part of the dm9051_port.h contract:
 * hhal_interrupt_initialize(), hhal_interrupt_enable(),
 * hhal_interrupt_event_take/clear(), hhal_interrupt_service_complete(),
 * hhal_int_info(). Chip-side interrupt masking is owned by
 * core/dm9051.c; this file owns only the MCU pin, EXINT line and NVIC.
 *
 * @version 1.0.0
 * @author  Joseph CHANG
 * @copyright (c) 2026 Davicom Semiconductor, Inc.
 * @date    2026-11-09
 */
#include "at32f413.h"

/* ------------------------------------------------------------------ */
/* Board pin selection: change this block only.                        */
/* INT is active-low from the DM9051; falling-edge triggered.          */
/* Each item may also be overridden from the project preprocessor      */
/* settings; the defaults below match the reference board (PC7).       */
/* ------------------------------------------------------------------ */
#ifndef DM9051_INT_GPIO_PORT
#define DM9051_INT_GPIO_PORT    GPIOC                       /* INT port */
#endif
#ifndef DM9051_INT_GPIO_PIN
#define DM9051_INT_GPIO_PIN     GPIO_PINS_7                 /* INT = PC7 */
#endif
#ifndef DM9051_INT_GPIO_CLK
#define DM9051_INT_GPIO_CLK     CRM_GPIOC_PERIPH_CLOCK      /* port clock */
#endif
#ifndef DM9051_INT_PIN_NAME
#define DM9051_INT_PIN_NAME     "PC7"                       /* for logs */
#endif

#define DM9051_INT_IOMUX_CLK    CRM_IOMUX_PERIPH_CLOCK
#define DM9051_INT_PORT_SOURCE  GPIO_PORT_SOURCE_GPIOC
#define DM9051_INT_PIN_SOURCE   GPIO_PINS_SOURCE7
#define DM9051_INT_EXINT_LINE   EXINT_LINE_7
#define DM9051_INT_IRQn         EXINT9_5_IRQn
#define DM9051_INT_PRIORITY     1                           /* NVIC preemption priority */
#define DM9051_INT_SUBPRIORITY  0

static char *int_info[] = {
	"AT32F413 INTERRUPT GPIO, " DM9051_INT_PIN_NAME,
	"int/ pc7",
};

/** Set by EXINT9_5_IRQHandler, consumed by hhal_interrupt_event_take(). */
volatile int dm9051_interrupt_event = 0;

char *hhal_int_info(int index)
{
	return int_info[index];
}

uint32_t hhal_irqline(void)
{
	return DM9051_INT_EXINT_LINE;
}

uint32_t hhal_interrupt_initialize(void)
{
	gpio_init_type gpio_init_struct;
	exint_init_type exint_init_struct;

	/* IOMUX clock must be enabled for gpio_exint_line_config(). */
	crm_periph_clock_enable(DM9051_INT_IOMUX_CLK, TRUE);
	crm_periph_clock_enable(DM9051_INT_GPIO_CLK, TRUE);

	/* INT pin: input with pull-up (active-low interrupt). */
	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
	gpio_init_struct.gpio_pull = GPIO_PULL_UP;
	gpio_init_struct.gpio_pins = DM9051_INT_GPIO_PIN;
	gpio_init(DM9051_INT_GPIO_PORT, &gpio_init_struct);

	/* Map the pin to its EXINT line, falling-edge triggered. */
	gpio_exint_line_config(DM9051_INT_PORT_SOURCE, DM9051_INT_PIN_SOURCE);

	exint_default_para_init(&exint_init_struct);
	exint_init_struct.line_enable = TRUE;
	exint_init_struct.line_mode = EXINT_LINE_INTERRUPUT;
	exint_init_struct.line_select = DM9051_INT_EXINT_LINE;
	exint_init_struct.line_polarity = EXINT_TRIGGER_FALLING_EDGE;
	exint_init(&exint_init_struct);

	/* Start from a clean state: no spurious pending interrupt. */
	exint_flag_clear(DM9051_INT_EXINT_LINE);
	NVIC_ClearPendingIRQ(DM9051_INT_IRQn);

	return DM9051_INT_EXINT_LINE;
}

void hhal_interrupt_enable(void)
{
	nvic_priority_group_config(NVIC_PRIORITY_GROUP_4);
	nvic_irq_enable(DM9051_INT_IRQn, DM9051_INT_PRIORITY, DM9051_INT_SUBPRIORITY);
}

void hhal_disable_mcu_irq(void)
{
	NVIC_DisableIRQ(DM9051_INT_IRQn);
}

void hhal_interrupt_service_complete(uint32_t exint_line)
{
	(void)exint_line; /* EXINT flag is cleared in the IRQ handler. */
}

void hhal_interrupt_event_clear(uint32_t exint_line)
{
	if (exint_line == DM9051_INT_EXINT_LINE)
		dm9051_interrupt_event = 0;
}

int hhal_interrupt_event_take(uint32_t exint_line)
{
	if (exint_line == DM9051_INT_EXINT_LINE && dm9051_interrupt_event) {
		dm9051_interrupt_event = 0;
		return 1;
	}
	return 0;
}

/* Compatibility helpers kept for existing callers. */
void hhal_set_interrupt_event(uint32_t exint_line)
{
	if (exint_line == DM9051_INT_EXINT_LINE)
		dm9051_interrupt_event = 1;
}

void hhal_interrupt_pending_clear_IRQHandler(uint32_t exint_line)
{
	(void)exint_line;
	exint_flag_clear(DM9051_INT_EXINT_LINE);
}

void EXINT9_5_IRQHandler(void)
{
	if (exint_flag_get(DM9051_INT_EXINT_LINE) != RESET) {
		dm9051_interrupt_event = 1;
		exint_flag_clear(DM9051_INT_EXINT_LINE);
	}
}
