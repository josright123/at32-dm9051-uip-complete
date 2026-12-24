/**
 *******************************************************************************
 * @file    hhal_mh2203_int6.c
 * @brief   Hardware Abstraction Layer of DM9051 Ethernet Controller
 *
 * @details This file provides functions for interrupt configuration with
 *          the DM9051 Ethernet controller on MH2203.
 *
 * @version 1.6.1
 * @author  Joseph CHANG
 * @copyright (c) 2023-2025 Davicom Semiconductor, Inc.
 * @date    2026-06-23
 *
 * @api     MCU Irq Control:
 *	    - hal_irqline() : ext line no
 *	    - hal_disable_mcu_irq()  : (disable)
 *      - hal_interrupt_enable()  : enable
 *	    - hhal_interrupt_initialize() - davicom_halintrruptinit() : interrupt configuration
 *******************************************************************************
 */
#include "mh22xx.h"

static char *int_info[] = {
	"MH2203 INTERRUPT GPIO PF6",
	"int/ pf6",
};

/* -----------------------------------------------------------------------
 * INTERRUPT LINE
 * PF6 (as the designed circuit)
 * ----------------------------------------------------------------------- */
#define DM9051_INT_GPIO_PORT		GPIOF
#define DM9051_INT_GPIO_PIN		GPIO_Pin_6


/* Hal - abstract for INT
 */
char *hhal_int_info(int index)
{
	return int_info[index];
}

uint32_t hhal_interrupt_initialize(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	EXTI_InitTypeDef  EXTI_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOF, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);

	GPIO_InitStructure.GPIO_Pin = DM9051_INT_GPIO_PIN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(DM9051_INT_GPIO_PORT, &GPIO_InitStructure);

	GPIO_EXTILineConfig(GPIO_PortSourceGPIOF, GPIO_PinSource6);

	NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	EXTI_InitStructure.EXTI_Line = EXTI_Line6;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_Init(&EXTI_InitStructure);

	return EXTI_Line6;
}

uint32_t hhal_irqline(void){
	return EXTI_Line6;
}

volatile int dm9051_interrupt_event = 0;

void hhal_interrupt_service_complete(uint32_t exint_line)
{
}
void hhal_interrupt_pending_clear_IRQHandler(uint32_t exint_line)
{
	EXTI_ClearITPendingBit(exint_line); //or in "mh22xx_it.c"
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

#include "../../core/dm9051_config.h"
#include "../../core/dm9051_hal.h"
#include "../dm9051_port.h"
#if 1
void hhal_interrupt_enable(void)
{
	NVIC_EnableIRQ(EXTI9_5_IRQn);
}
#endif
#if EARLY_CLEAR_ISR_MODEL == 1
void hhal_disable_mcu_irq(void)
{
	NVIC_DisableIRQ(EXTI9_5_IRQn);
}
#endif

#if defined(DMPLUG_INT) && 1
void EXTI9_5_IRQHandler(void)
{
	if(EXTI_GetITStatus(hhal_irqline())==SET)
	{
		hhal_set_int_event(hhal_irqline()); //HAL_SET_INT_Event(hal_irqline()); //(EXTI_Line6)
		#if EARLY_CLEAR_ISR_MODEL == 1
		hhal_disable_mcu_irq(); // mcu disable //=HAL_disable_mcu_irq
		#endif
		hhal_interrupt_pending_clear_IRQHandler(hhal_irqline()); //EXTI_ClearITPendingBit(EXTI_Line6);
	}
}

#endif

