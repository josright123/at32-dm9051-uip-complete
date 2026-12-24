/**
  ******************************************************************************
  * @file    mh22xx_it.c 
  * @author  NONE
  * @version NONE
  * @date    NONE
  * @brief   NONE
  ******************************************************************************/
#include "mh22xx_it.h"
#include "developer_conf.h"
//#include "netconf.h"

volatile uint32_t dbg_systick_cnt = 0;
volatile uint32_t dbg_tmr5_cnt = 0;


 
void NMI_Handler(void)
{
}
 
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1)
  {
  }
}
 
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1)
  {
  }
}

 
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1)
  {
  }
}
 
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1)
  {
  }
}
 
void SVC_Handler(void)
{
}
 
void DebugMon_Handler(void)
{
}
 
void PendSV_Handler(void)
{
}
 
void SysTick_Handler(void)
{
  hal_systick_handler();
}

static void TIM5_Ops_Handler(void)
{
  dbg_tmr5_cnt++;
  time_update(TIMER_SRC_TMR5);
}

void TIM5_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM5, TIM_IT_Update) == SET)
	{
		TIM5_Ops_Handler();
		TIM_ClearITPendingBit(TIM5, TIM_IT_Update);
	}
}

/******************************************************************************/
/*                 mh22xx Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_mh22xx_xx.s).                                            */
/******************************************************************************/
