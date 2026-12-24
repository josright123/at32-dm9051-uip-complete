/* main.c
 */
#include "developer_conf.h" //NOT need as //"main_control.h"/"developer_conf.h"
#include "atcommand.h"
#include "net_port_uip_boundary.h"
#include "phc_timer.h"
#include "trans_level.h"
#include "dm9051_hal.h"
#include "dm9051_port.h"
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

void usart_debug_udp_print_setup(void);
void usart_at_command_trans_setup(void);
void usart_at_command_trans_update(void);
int main(void)
{
	hal_system_clock_config(); //project_clock_init();
	usart_debug_udp_print_setup(); //.
	usart_at_command_trans_setup(); //:
	project_delay_init();

	// ANSI escape code to clear screen, clear scrollback buffer, and move cursor to home position
	print_resp_boot();

#if 1 //temp
	/* Not has 'uip_udp_conn' yet
	 */
	BSP_SYSTEM_TIMER_INIT();
	u2eth_flash_init();
	usart_at_command_trans_update(); //:
#else //std

	u2eth_flash_init();
	usart_at_command_trans_update(); //;
	/* Not has 'uip_udp_conn' yet
	 */
	BSP_SYSTEM_TIMER_INIT();
#endif
	
	project_low_level_init1();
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
