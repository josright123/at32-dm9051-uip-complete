/**
 *******************************************************************************
 * @file    hhal_f413_int7.c
 * @brief   Hardware Abstraction Layer of DM9051 Ethernet Controller
 *          External interrupt (PC7, EXINT line 7) for AT32F413
 *
 * @version 1.0.0
 * @author  Joseph CHANG
 * @copyright (c) 2026 Davicom Semiconductor, Inc.
 * @date    2026-11-09
 *
 * @api     MCU Irq Control:
 *          - hal_irqline()
 *          - hal_disable_mcu_irq()
 *          - hal_interrupt_enable()
 *          - hhal_interrupt_initialize()
 *******************************************************************************
 */
//#include "at32f413_board.h"    /* MCU board support package */
//#include "at32f413_clock.h"    /* MCU clock configuration */
#include "at32f413.h"

static char *int_info[] = {
	"AT32F413 INTERRUPT GPIO, PC7",
	"int/ pc7",
};

/* Clock Configuration for AT32F413 */
#define INTPORT_CLK	    CRM_GPIOC_PERIPH_CLOCK
#define INTSCFG_CLK	    CRM_IOMUX_PERIPH_CLOCK

/* -----------------------------------------------------------------------
 * INTERRUPT LINE
 * PC7 (as the designed circuit)
 * ----------------------------------------------------------------------- */
#define IRQ_PORT		GPIOC
#define IRQ_PIN			GPIO_PINS_7

/* External Interrupt Configuration for AT32F413 */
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

extern int isr_flag;

/* Hal - abstract for INT
 */
char *hhal_int_info(int index)
{
	return int_info[index];
}

uint32_t hhal_interrupt_initialize(void)
{
	gpio_init_type gpio_init_struct;
	exint_init_type exint_init_struct;

	//printf("[hhal_f413_int7] AT32F413 INT Running...\r\n");

	/* Enable peripheral clocks (IOMUX clock must be enabled for gpio_exint_line_config) */
	crm_periph_clock_enable(INTSCFG_CLK, TRUE);     /* Enable IOMUX clock */
	crm_periph_clock_enable(INTPORT_CLK, TRUE);     /* Enable GPIOC clock */

	/* Initialize GPIO structure with default values */
	gpio_default_para_init(&gpio_init_struct);

	/* Configure PC7 as input for external interrupt */
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
	gpio_init_struct.gpio_pull = GPIO_PULL_UP;      /* Pull-up for active-low interrupt */
	gpio_init_struct.gpio_pins = IRQ_PIN;
	gpio_init(IRQ_PORT, &gpio_init_struct);

	/* Configure external interrupt line mapping */
	gpio_exint_line_config(s1.port_source, s1.pin_source);

	/* Initialize external interrupt configuration */
	exint_default_para_init(&exint_init_struct);
	exint_init_struct.line_enable = TRUE;
	exint_init_struct.line_mode = EXINT_LINE_INTERRUPUT;
	exint_init_struct.line_select = es1.line;
	exint_init_struct.line_polarity = es1.polarity;  /* Falling edge for DM9051 */
	exint_init(&exint_init_struct);

	/* Clear any pending EXINT flag to prevent spurious interrupts */
	exint_flag_clear(es1.line);

	/* Clear pending IRQ in NVIC to ensure a clean state */
	NVIC_ClearPendingIRQ(es1.irqn);

	return es1.line;
}

void hhal_interrupt_enable(void)
{
	nvic_priority_group_config(es1.priority_group);
	nvic_irq_enable(es1.irqn, 1, 0);
}

uint32_t hhal_irqline(void)
{
	return es1.line;
}

volatile int dm9051_interrupt_event = 0;

void hhal_interrupt_service_complete(uint32_t exint_line)
{
//	exint_flag_clear(hhal_irqline());
}

void hhal_interrupt_pending_clear_IRQHandler(uint32_t exint_line)
{
	exint_flag_clear(hhal_irqline());
}

void hhal_interrupt_event_clear(uint32_t exint_line)
{
	if (exint_line == hhal_irqline()) {
		dm9051_interrupt_event = 0;
	}
}

void hhal_set_interrupt_event(uint32_t exint_line)
{
	if (exint_line == hhal_irqline()) {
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

#if defined(DMPLUG_INT) || 1
#define HAL_IRQLine hhal_irqline
//#define HAL_SET_INT_Event hal_set_int_event

void EXINT9_5_IRQHandler(void)
{
	if (exint_flag_get(HAL_IRQLine()) != RESET) {
		hhal_set_interrupt_event(HAL_IRQLine()); //HAL_SET_INT_Event(HAL_IRQLine());
		hhal_interrupt_pending_clear_IRQHandler(HAL_IRQLine());
	}
}
#endif
