/**
 *******************************************************************************
 * @file    hhal_f403a_int7.c
 * @brief   Hardware Abstraction Layer of DM9051 Ethernet Controller
 *
 * @details This file provides functions for SPI initialization and communication with
 *          the DM9051 Ethernet controller.
 *
 * @version 1.6.1
 * @author  Joseph CHANG
 * @copyright (c) 2023-2025 Davicom Semiconductor, Inc.
 * @date    2026-06-21
 *
 * @api     MCU Irq Control:
 *	    - hal_irqline() : ext line no
 *	    - hal_disable_mcu_irq()  : (disable)
 *          - hal_interrupt_enable()  : enable
 *	    - hhal_interrupt_initialize() - davicom_halintrruptinit() : interrupt configuration
 *******************************************************************************
 */
#include "at32f403a_407.h"
#include <stdio.h>
#include "../../core/dm9051_config.h"
#include "../../core/dm9051_hal.h"
#include "../dm9051_port.h"

static char *int_info[] = {
	"AT32F403A INTERRUPT GPIO, PC7",
	"int/ pc7",
};

/* Clock Configuration for AT32F403A */
#define DM9051_INT_GPIO_CLK	    CRM_GPIOC_PERIPH_CLOCK
#define DM9051_INT_IOMUX_CLK	    CRM_IOMUX_PERIPH_CLOCK     /* AT32F403A uses IOMUX instead of SCFG */

/* -----------------------------------------------------------------------
 * INTERRUPT LINE
 * PC7 (as the designed circuit)
 * ----------------------------------------------------------------------- */

#define DM9051_INT_GPIO_PORT		GPIOC
#define DM9051_INT_GPIO_PIN			GPIO_PINS_7

/* External Interrupt Configuration for AT32F403A */
/* Static Configuration Data */
struct iomux_t {
	gpio_port_source_type port_source;
	gpio_pins_source_type pin_source;
};
struct exint_t {
	IRQn_Type irqn;
	nvic_priority_group_type priority_group;
	uint32_t line;
	exint_polarity_config_type polarity;
};

#define EXINT_IOMUX		{GPIO_PORT_SOURCE_GPIOC, GPIO_PINS_SOURCE7};
#define EXINT_STRUCT		{EXINT9_5_IRQn, NVIC_PRIORITY_GROUP_4, EXINT_LINE_7, EXINT_TRIGGER_FALLING_EDGE,};

const static struct iomux_t s1 = EXINT_IOMUX;
const static struct exint_t es1 = EXINT_STRUCT;


/* Hal - abstract for INT
 */
char *hhal_int_info(int index)
{
	return int_info[index];
}

uint32_t hhal_interrupt_initialize(void)
{
//
//

//
//
//
	gpio_init_type gpio_init_struct;
	exint_init_type exint_init_struct;

	printf("[DRIVER init] AT32F403A INT Running...\r\n");

	/* Enable peripheral clocks (IOMUX clock must be enabled for gpio_exint_line_config) */
	crm_periph_clock_enable(DM9051_INT_IOMUX_CLK, TRUE);     /* Enable IOMUX clock */
	crm_periph_clock_enable(DM9051_INT_GPIO_CLK, TRUE);     /* Enable GPIOC clock */

	/* Initialize GPIO structure with default values */
	gpio_default_para_init(&gpio_init_struct);

	/* Configure PC7 as input for external interrupt */
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
	gpio_init_struct.gpio_pull = GPIO_PULL_UP;      /* Pull-up for active-low interrupt */
	gpio_init_struct.gpio_pins = DM9051_INT_GPIO_PIN; //p7.pin
	gpio_init(DM9051_INT_GPIO_PORT, &gpio_init_struct); //p7.port

	/* Configure external interrupt line mapping */
	gpio_exint_line_config(s1.port_source, s1.pin_source);

	/* Initialize external interrupt configuration */
	exint_default_para_init(&exint_init_struct);
	exint_init_struct.line_enable = TRUE;
	exint_init_struct.line_mode = EXINT_LINE_INTERRUPUT;
	exint_init_struct.line_select = es1.line;
	exint_init_struct.line_polarity = es1.polarity;  /* Falling edge for DM9051 */
	exint_init(&exint_init_struct);

	/* Clear any pending EXINT flag to prevent spurious interrupts on initialization */
	exint_flag_clear(es1.line);

	/* Clear pending IRQ in NVIC to ensure a clean state */
	NVIC_ClearPendingIRQ(es1.irqn);

	return es1.line;
}

#if 1

void hhal_interrupt_enable(void)
{
	nvic_priority_group_config(es1.priority_group);
	nvic_irq_enable(es1.irqn, 1, 0);
}

void hhal_disable_mcu_irq(void)
{
	NVIC_DisableIRQ(es1.irqn);
}
#endif

uint32_t hhal_irqline(void){
	return es1.line;
}

volatile int dm9051_interrupt_event = 0;

void hhal_interrupt_service_complete(uint32_t exint_line)
{
}
void hhal_interrupt_pending_clear_IRQHandler(uint32_t exint_line)
{
	exint_flag_clear(hhal_irqline());
}

void hhal_interrupt_event_clear(uint32_t exint_line) //only when 'initialization'
{
  if (exint_line == hhal_irqline())
  {
    dm9051_interrupt_event = 0;
  }
}

void hhal_set_int_event(uint32_t exint_line)
{
  if (exint_line == hhal_irqline())
  {
    dm9051_interrupt_event = 1;
  }
}

int hhal_interrupt_event_take(uint32_t exint_line)
{
	if (exint_line == hhal_irqline()) {
		if (dm9051_interrupt_event) {
			dm9051_interrupt_event = 0;
			return 1;
		}
	}
	return 0;
}

#if defined(DMPLUG_INT) && 1
#define HAL_IRQLine hhal_irqline
#define HAL_SET_INT_Event hhal_set_int_event

void EXINT9_5_IRQHandler(void) //.....
{
	if (exint_flag_get(HAL_IRQLine()) != RESET)
	{
		HAL_SET_INT_Event(HAL_IRQLine()); //(EXTI_Line7)
		hhal_interrupt_pending_clear_IRQHandler(HAL_IRQLine()); //hal_clr_int_event_clear_pendingbit_(EXTI_Line7);
	}
}
#endif

