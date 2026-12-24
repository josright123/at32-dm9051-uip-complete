/* main.c
 */
#include "developer_conf.h" //NOT need as //"main_control.h"/"developer_conf.h"
#include "atcommand.h"
#include "net_port_uip_boundary.h"
#include "trans_level.h"
#include "hal_system.h"

/* 'util_start' and 'keyin_mode',
 * NOT used, TRUE in MH2203 u2eth so to pass the working flow track, 
 * in etherbridge.c for //--- UART1 income data ---
 */
boolean util_start = /*FALSE;*/ TRUE; //NOT used, TRUE in MH2203 u2eth
boolean keyin_mode = /*FALSE;*/ TRUE; //NOT used, TRUE in MH2203 u2eth
boolean dscnnt_start = /*FALSE;*/ FALSE; //NOT used, TRUE in MH2203 u2eth

//boolean boot_start = TRUE; //cold start
//struct uip_conn *active_tcp_tcpconn; //global save
//struct uip_udp_conn *active_udp_tcpconn; //global save

#if AT_SHOW_MACRO
struct at_funcation at_show;
struct eeprom_funcation eeprom_show;
#endif

//[HW Temp]
//#define STEP_DELAY_MS 50
//static __IO uint32_t fac_us;
//static __IO uint32_t fac_ms;	

//void hhal_hw_delay_init(void)
//{
//	systick_clock_source_config(SYSTICK_CLOCK_SOURCE_AHBCLK_NODIV);
//	fac_us = system_core_clock / 1000000U;
//	fac_ms = fac_us * 1000U;					
//}				
//void hhal_hw_delay_ms(uint16_t nms)
//{	 		  	  
//	uint32_t temp = 0;
//	while (nms) {
//		if (nms > STEP_DELAY_MS) {
//			SysTick->LOAD = (uint32_t)(STEP_DELAY_MS * fac_ms);
//			nms -= STEP_DELAY_MS;
//		} else {
//			SysTick->LOAD = (uint32_t)(nms * fac_ms);
//			nms = 0;
//		}
//		SysTick->VAL = 0x00;
//		SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
//		do {
//			temp = SysTick->CTRL;
//		} while ((temp & 0x01) && !(temp & (1 << 16)));
//		SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
//		SysTick->VAL = 0x00;
//	}     					
//} 

int main(void)
{
	hal_system_clock_config(); //project_clock_init();
	usart_debug_udp_print_setup(); //.
	usart_at_command_trans_setup(); //:
//	project_delay_init();

	// ANSI escape code to clear screen, clear scrollback buffer, and move cursor to home position
	
//	print_resp_boot();

#if 1 //temp
	/* Not has 'uip_udp_conn' yet
	 */
	BSP_SYSTEM_TIMER_INIT();
print_resp_boot();
	u2eth_flash_init();
	usart_at_command_trans_update(); //:
	project_low_level_init1();
#else //std

	u2eth_flash_init();
	usart_at_command_trans_update(); //;
	project_low_level_init1();
	/* Not has 'uip_udp_conn' yet
	 */
	BSP_SYSTEM_TIMER_INIT();
#endif
	
	//memcpy(&uip_ethaddr.addr[0], mac, MAC_ADDR_LENGTH);
	project_net_init();
	project_net_log(U2ETH_BANNER); //"u2Eth"
	
	/* direct force checking 
	 * .get_new_offer_flag(); //done by "direct force checking "
	 */
	do {
		int lincense = init_print_license();
		project_no_license_steps(lincense);
		project_do_license_steps(lincense);
	} while(0);
}
