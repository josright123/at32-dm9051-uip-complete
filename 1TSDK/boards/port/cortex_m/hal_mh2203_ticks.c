/**
  **************************************************************************
  * @file     mh2030_env.c
  * @version  v1.1
  * @date     2026-06-10
  * @brief    MH2030 board environment initialisation — SysTick & TIM14
  *           10 ms periodic timer setup.
  **************************************************************************
  *                       Copyright notice & Disclaimer
  *
  * The software Board Support Package (BSP) that is made available to
  * download from Artery official website is the copyrighted work of Artery.
  * Artery authorizes customers to use, copy, and distribute the BSP
  * software and its related documentation for the purpose of design and
  * development in conjunction with Artery microcontrollers. Use of the
  * software is governed by this copyright notice and the following disclaimer.
  *
  * THIS SOFTWARE IS PROVIDED ON "AS IS" BASIS WITHOUT WARRANTIES,
  * GUARANTEES OR REPRESENTATIONS OF ANY KIND. ARTERY EXPRESSLY DISCLAIMS,
  * TO THE FULLEST EXTENT PERMITTED BY LAW, ALL EXPRESS, IMPLIED OR
  * STATUTORY OR OTHER WARRANTIES, GUARANTEES OR REPRESENTATIONS,
  * INCLUDING BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY,
  * FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT.
  *
  **************************************************************************
  */

#include "mh22xx.h" //"mh2203.h" //"mh20xx.h"
#include "ticks_2203.h"
#include <stdio.h>

/* =========================================================================
 * SysTick — 10 ms periodic interrupt
 * ========================================================================= */

/**
  * @brief  Configure SysTick for a 10 ms tick (100 Hz).
  * @note   Uses HCLK_Frequency from RCC_GetClocksFreq().
  */
//void hw_systick_10ms_init(void)
//{
//    RCC_ClocksTypeDef clocks;
//    RCC_GetClocksFreq(&clocks);  /* clocks.HCLK_Frequency == SystemCoreClock */
//    SysTick_Config(clocks.HCLK_Frequency / 100);  /* 10 ms tick */
//}

void hw_systick_10ms_init(void)
{
  RCC_ClocksTypeDef clocks;
  RCC_GetClocksFreq(&clocks);
  SysTick_Config(clocks.HCLK_Frequency / 100);  /* 10 ms tick */
}

/* =========================================================================
 * TIM14 — 10 ms periodic interrupt (used by uIP / lwIP timer)
 * ========================================================================= */

/**
  * @brief  Configure TIM14 for a 10 ms periodic update interrupt.
  * @note   Prescaler divides PCLK down to 1 MHz; period of 10 000 ticks
  *         yields a 10 ms (100 Hz) interrupt rate.
  *         NVIC priority is set to 1 (range 0–3 on Cortex-M0).
  */
static void hw_tmr5_10ms_init(void)
{
  TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
  NVIC_InitTypeDef NVIC_InitStructure;
  RCC_ClocksTypeDef clocks;

  RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM5, ENABLE);
  RCC_GetClocksFreq(&clocks);
  /* APB1 timer clock = HCLK (PCLK1=HCLK/2, timer clock=PCLK1*2=HCLK) */
  /* Prescaler -> 10 kHz; Period = 100 ticks -> 10 ms per overflow */
  TIM_TimeBaseStructure.TIM_Period        = 100 - 1;
  TIM_TimeBaseStructure.TIM_Prescaler     = (clocks.HCLK_Frequency / 10000) - 1;
  TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
  TIM_TimeBaseStructure.TIM_CounterMode   = TIM_CounterMode_Up;
  TIM_TimeBaseInit(TIM5, &TIM_TimeBaseStructure);

  TIM_ITConfig(TIM5, TIM_IT_Update, ENABLE);

  NVIC_InitStructure.NVIC_IRQChannel                   = TIM5_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
  NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
  NVIC_Init(&NVIC_InitStructure);

  TIM_Cmd(TIM5, ENABLE);
}

/**
  * @brief  Public wrapper — initialise TIM14 for 10 ms periodic interrupt.
  */
void hw_tmr_10ms_init(void)
{
    hw_tmr5_10ms_init();
    //tim14_10ms_config();
}
