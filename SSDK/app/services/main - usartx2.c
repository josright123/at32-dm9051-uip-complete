#include "at32f403a_407_board.h"
#include "developer_conf.h"
#include "appcommand.h"
#include "ticks_f403a.h"

boolean dscnnt_start = FALSE; //not used in this project

void smode_init(uint32_t baudrate)
{
	CLK_Configuration();
	
	uart_print_init(baudrate);
//	print_clear_screen_on_boot();

	uart_pins_init(baudrate);
	
	// Initialize SysTick for 10ms interrupts
//	if (SysTick_Config(SystemCoreClock / 100)) {
//		while (1) { // Configuration error: stay in infinite loop
//		    ;
//		}
//	}
	hw_systick_10ms_init();
}

void smoke_test(void)
{
//	dm9051_conf();
//	dm9051_init(NULL);

	atm_print("(%s..)\r\n", U2_APP_BANNER);
}

void app_start_auto_task(void)
{
//static int util_state_machine = 0;
//if (!util_state_machine) {
//	util_state_machine = 1;
//	timer_set(&periodic_tm, SEC_SEND_U2*CLOCK_SECOND);
//} else

	//static struct timer periodic_tm;
	usart_composed_in_send_usart_data(); //This is util, auto send per 'SEC_SEND_U2' seconds
}

int main(void)
{
	smode_init(APP_USART_BAUD);
	smoke_test();

	coding_app_keyin_command();

	while (1) {
		atm_receive_handler();
		u2_fwd_process_pending();
		atcmd_handle_deferred_reset(); //RST command detect and execute
		u2_rx_pop_u32comBytes_poll(); //This is input-USART forward to send pin-USART
		app_start_auto_task();
	}
}
