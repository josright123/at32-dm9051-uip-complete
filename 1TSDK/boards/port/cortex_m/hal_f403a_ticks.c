//#include "at32f413_clock.h"
#include "board_def.h"
#include "developer_conf.h"

//void hw_systick_10ms_init(void)
//{
//	NVIC_InitTypeDef NVIC_InitStructure;
//	
//    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK);//֎հʱדѡձFCLKطΪʱדԴ
//    if (SysTick_Config(SystemCoreClock / 32000))
//    {
//        while (1);
//    }
//    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
//	
//    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
//    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
//    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
//    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
//    NVIC_Init(&NVIC_InitStructure);		
//}
void hw_systick_10ms_init(void)
{
    uint32_t systick_ticks;
    crm_clocks_freq_type crm_clocks_freq_struct = {0};

    crm_clocks_freq_get(&crm_clocks_freq_struct);

    /* Use AHB clock (no division) as SysTick clock source */
    systick_clock_source_config(SYSTICK_CLOCK_SOURCE_AHBCLK_NODIV);

    /* Calculate ticks for 10ms interval: ahb_freq / 100 */
    systick_ticks = (crm_clocks_freq_struct.ahb_freq / 100) - 1;

    if (SysTick_Config(systick_ticks) != 0)
    {
        atm_print("Fail [AT32F403A] hw_systick_10ms_init: failed!\r\n");
        while(1);
    }

    //atm_print("\r\n");
    atm_print("\r\n");
    atm_print("# [AT32F403A] \r\n");
    atm_print("# [AT32F403A] OK hw_systick_10ms_init: %lu Hz, %lu ticks (10ms)\r\n",
           (unsigned long)(crm_clocks_freq_struct.ahb_freq / (systick_ticks + 1)),
           (unsigned long)systick_ticks);
    atm_print("# [AT32F403A] \r\n");
}

/**
  * @brief  Configure TIM14 for a 10 ms periodic update interrupt.
  * @note   Prescaler divides PCLK down to 1 MHz; period of 10 000 ticks
  *         yields a 10 ms (100 Hz) interrupt rate.
  *         NVIC priority is set to 1 (range 0–3 on Cortex-M0).
  */
static void hw_tmr5_10ms_init(void)
{
	//empty
}

/**
  * @brief  Public wrapper — initialise TIM14 for 10 ms periodic interrupt.
  */
/*Has below defined in developer_conf.h */
/*#define CFG_PRIMARY_TIMER_SRC PRIMARY_TIMER_SRC_SYSTICK*/  /* 0: TMR5, 1: SYSTICK */
void hw_tmr_10ms_init(void)
{
    hw_tmr5_10ms_init();
    //tim14_10ms_config();
}

/* So NOT coding here! */
#if 0
///**
//  * @brief  Public wrapper — initialise TIM14 for 10 ms periodic interrupt.
//  */
//void hw_tmr5_10ms_init(void)
//{
//    crm_clocks_freq_type crm_clocks_freq_struct = {0};

//    crm_periph_clock_enable(CRM_TMR5_PERIPH_CLOCK, TRUE);

//    crm_clocks_freq_get(&crm_clocks_freq_struct);
//    /* period=99, prescaler → 10ms overflow (100 Hz) */
//    tmr_base_init(TMR5, 99, (crm_clocks_freq_struct.apb1_freq * 2 / 10000) - 1);
//    tmr_cnt_dir_set(TMR5, TMR_COUNT_UP);

//    /* overflow interrupt enable */
//    tmr_interrupt_enable(TMR5, TMR_OVF_INT, TRUE);

//    nvic_priority_group_config(NVIC_PRIORITY_GROUP_4);
//    nvic_irq_enable(TMR5_GLOBAL_IRQn, 1, 0);
//    tmr_counter_enable(TMR5, TRUE);

//    udp_print("[AT32F413] hw_tmr5_10ms_init: TMR5 configured, 10ms tick\r\n");
//}

//void hw_tmr_10ms_init(void)
//{
//    hw_tmr5_10ms_init(); //tim14_10ms_config();
//}
#endif
