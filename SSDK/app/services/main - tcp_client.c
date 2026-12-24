/* main.c
 */
#include <stdio.h>
#include <string.h>
#include "uip.h"
#include "clock.h"
#include "developer_conf.h" //#include "main_control.h"
#include "atcommand.h"
#include "appcommand.h"
#include "at32f403a_407_board.h"
#include "trans_level.h"
#include "dm9051_constants.h"
#include "developer_conf.h"
#include "etherbridge.h"
//#include "uip_keepalive.h"
#include "phc_timer.h"

struct at_funcation at_show;
struct eeprom_funcation eeprom_show;

boolean util_start = FALSE; //boolean net_connect = FALSE;
boolean keyin_mode = FALSE;
boolean dscnnt_start = FALSE;

struct uip_conn *active_tcp_tcpconn; //global save
struct uip_udp_conn *active_udp_tcpconn; //global save

uint8_t auto_send_started = 0;
uint8_t periodic_send_started = 0;  // 0: periodic float the way, 1: restart the periodic counting

struct timer composed_pack_tm;

int main(void)
{
	project_board_init(115200); /* smode_init() */
	npat_flash_init();

	project_net_init();
	project_net_log("f403a");
	npat_version();

	phc_start_clock();
	phc_second_timer_set(&composed_pack_tm, SEC_SEND_NETPORT); //SEC_SEND*CLOCK_SECOND

	while (1) {
		npat_composed_data_send_eth(&composed_pack_tm);
		project_net_loop();
		project_ready_loop();
		atcmd_handle_deferred_reset(); // 5. deferred_reset
	}
}
