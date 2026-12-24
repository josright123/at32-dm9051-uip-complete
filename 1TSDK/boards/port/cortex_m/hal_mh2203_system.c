#include "mh22xx.h"
#include "developer_conf.h"

extern volatile uint32_t dbg_systick_cnt;

void hal_systick_handler(void)
{
  dbg_systick_cnt++;
  time_update(TIMER_SRC_SYSTICK);
}

void hal_system_clock_config(void)
{
	RCC_ClocksTypeDef rcc_clocks;

	RCC_DeInit();
	RCC_HSICmd(ENABLE);
	while(RCC_GetFlagStatus(RCC_FLAG_HSIRDY) == RESET);

	RCC_PLLCmd(DISABLE);
	FLASH_SetLatency(FLASH_Latency_2);
	RCC_PLLConfig(RCC_PLLSource_HSI_Div2, RCC_PLLMul_32);

	RCC_PLLCmd(ENABLE);
	while(RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

	RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
	RCC_HCLKConfig(RCC_SYSCLK_Div1);
	RCC_PCLK1Config(RCC_HCLK_Div2);
	RCC_PCLK2Config(RCC_HCLK_Div1);

	RCC_GetClocksFreq(&rcc_clocks);
	SysTick_Config(rcc_clocks.HCLK_Frequency / 1000);
}

/**
 * atcmd rst(): Reset MCU.
 * AT command: RST
 */
void hal_atcmd_rst(void)
{
	NVIC_SystemReset(); // of "core_cm3.h"
}
