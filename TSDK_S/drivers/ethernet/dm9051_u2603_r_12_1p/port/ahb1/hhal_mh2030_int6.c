/**
 *******************************************************************************
 * @file    hhal_mh2030_int6.c
 * @brief   Hardware Abstraction Layer of DM9051 Ethernet Controller
 * 
 * @details This file provides functions for SPI initialization and communication with
 *          the DM9051 Ethernet controller.
 * 
 * @version 1.6.1
 * @author  Joseph CHANG
 * @copyright (c) 2023-2025 Davicom Semiconductor, Inc.
 * @date    2026-06-10
 *
 * @api     MCU Irq Control:
 *	    - hal_irqline() : ext line no
 *	    - hal_disable_mcu_irq()  : (disable)
 *          - hal_enable_mcu_irq()  : enable
 *	    - hal_int_initialize() - davicom_halintrruptinit() : interrupt configuration
 *******************************************************************************
 */
#include "mh20xx.h"

static char *int_info[] = {
	"MH2030 INTERRUPT GPIO PF6",
	"int/ pf6",
};

/* -----------------------------------------------------------------------
 * INTERRUPT LINE
 * PF6 (as the designed circuit)
 * ----------------------------------------------------------------------- */
#define GPIO_GROUP_TEST		GPIOF
#define GPIO_PIN_TEST		GPIO_Pin_6

extern int isr_flag;

/* Hal - abstract for INT
 */
char *hal_int_info(int index)
{
	return int_info[index];
}

uint32_t hal_int_initialize(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	EXTI_InitTypeDef  EXTI_InitStructure;
	
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOF, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_PIN_TEST;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_Level_1;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;	
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(GPIO_GROUP_TEST, &GPIO_InitStructure);

	SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOF, EXTI_PinSource6);
	
	NVIC_InitStructure.NVIC_IRQChannel = EXTI4_15_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
	EXTI_InitStructure.EXTI_Line = EXTI_Line6;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_Init(&EXTI_InitStructure);
	
	return EXTI_Line6;
}

#if 1
//only for tell NEVER used in this modle, when 'initialization'
//void hal_disable_mcu_irq(void)
//{
//	NVIC_DisableIRQ(EXTI4_15_IRQn);
//}

 //only for tell used in this modle, when 'initialization'
void hal_enable_mcu_irq(void)
{
	NVIC_EnableIRQ(EXTI4_15_IRQn);
}
#endif

uint32_t hal_irqline(void){
	return EXTI_Line6;
}

int dm9051_interrupt_event = 0;

//void hal_clr_int_event_only_flag_service_done(void)
//{
//	dm9051_interrupt_event = 0; //isr_flag = 0;
//}
void hal_clr_int_event_clear_pendingbit_service_done(uint32_t exint_line)
{
//	EXTI_ClearITPendingBit(exint_line); //or in "mh20xx_it.c"
}
void hal_clr_int_event_clear_pendingbit_IRQHandler(uint32_t exint_line)
{
	EXTI_ClearITPendingBit(exint_line); //or in "mh20xx_it.c"
}

//void hal_clr_int_event_clear_pendingbit(uint32_t exint_line)
//{
//	EXTI_ClearITPendingBit(exint_line); //or in "mh20xx_it.c"
//}

void hal_clr_int_event(uint32_t exint_line) //only when 'initialization'
{
//	dm9051_interrupt_event = 0; //isr_flag = 0;
//	//EXTI_ClearITPendingBit(exint_line); //or in "mh20xx_it.c"
  if (exint_line == hal_irqline())
  {
    dm9051_interrupt_event = 0;
  }
}

void hal_set_int_event(uint32_t exint_line)
{
  if (exint_line == hal_irqline())
  {
    dm9051_interrupt_event = 1;
  }
}

int hat_get_int_event(uint32_t exint_line)
{
	if (exint_line == hal_irqline()) {
		if (dm9051_interrupt_event) {
			dm9051_interrupt_event = 0;
			return 1;
		}
	}
	return 0;
}

#include "dm9051_constants.h"
#if defined(DMPLUG_INT) && 0
#define HAL_IRQLine hal_irqline
#define HAL_SET_INT_Event hal_set_int_event

void EXTI4_15_IRQHandler(void)
{
	if(EXTI_GetITStatus(HAL_IRQLine())==SET)
	{
		HAL_SET_INT_Event(HAL_IRQLine()); //(EXTI_Line6)
		hal_clr_int_event_clear_pendingbit_IRQHandler(HAL_IRQLine()); //hal_clr_int_event_clear_pendingbit_(EXTI_Line6); //EXTI_ClearITPendingBit(EXTI_Line6);
	}
}
#endif

