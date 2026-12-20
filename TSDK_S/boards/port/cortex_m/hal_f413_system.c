#include "at32f413.h"
#include "hal_system.h"

//#define udp_print printf
//static void dm_porting_info(void)
//{
//  udp_print("[Porting File] %s\r\n", __FILE__);
//}

/**
  * @brief  system clock config program for AT32F413
  * @note   the system clock is configured as follow:
  *         - system clock        = hext / 2 * pll_mult
  *         - system clock source = pll (hext/2)
  *         - hext                = 8000000
  *         - sclk                = 100000000  (HEXT/2 * 25)
  *         - ahbdiv              = 1
  *         - ahbclk              = 100000000
  *         - apb2div             = 1
  *         - apb2clk             = 100000000
  *         - apb1div             = 2
  *         - apb1clk             = 50000000
  *         - pll_mult            = 25
  *         - pll_range           = GT72MHZ (greater than 72 mhz)
  * @param  none
  * @retval none
  */
//static 
void f413_system_clock_config(void)
{
  //.dm_porting_info();

  /* reset crm */
  crm_reset();

  crm_clock_source_enable(CRM_CLOCK_SOURCE_HEXT, TRUE);

   /* wait till hext is ready */
  while(crm_hext_stable_wait() == ERROR)
  {
  }

  /* config pll clock resource: HEXT(8MHz)/2 * 25 = 100 MHz */
  crm_pll_config(CRM_PLL_SOURCE_HEXT_DIV, CRM_PLL_MULT_25, CRM_PLL_OUTPUT_RANGE_GT72MHZ);

  /* enable pll */
  crm_clock_source_enable(CRM_CLOCK_SOURCE_PLL, TRUE);

  /* wait till pll is ready */
  while(crm_flag_get(CRM_PLL_STABLE_FLAG) != SET)
  {
  }

  /* config ahbclk */
  crm_ahb_div_set(CRM_AHB_DIV_1);

  /* config apb2clk */
  crm_apb2_div_set(CRM_APB2_DIV_1);
  //crm_apb2_div_set(CRM_APB2_DIV_2);

  /* config apb1clk */
  crm_apb1_div_set(CRM_APB1_DIV_2);

  /* enable auto step mode */
  crm_auto_step_mode_enable(TRUE);

  /* select pll as system clock source */
  crm_sysclk_switch(CRM_SCLK_PLL);

  /* wait till pll is used as system clock source */
  while(crm_sysclk_switch_status_get() != CRM_SCLK_PLL)
  {
  }

  /* disable auto step mode */
  crm_auto_step_mode_enable(FALSE);

  /* update system_core_clock global variable */
  system_core_clock_update();
}

void hal_system_clock_config(void)
{
  nvic_priority_group_config(NVIC_PRIORITY_GROUP_4);
  f413_system_clock_config();
}

/**
 * atcmd_rst(): Reset MCU.
 * AT command: RST
 */
void hal_atcmd_rst(void)
{
	__disable_irq();
	SysTick->CTRL = 0;
	NVIC_SystemReset();
	while (1) {
	}
}
