#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "developer_conf.h"
#include "trans_level.h"
#include "atcommand.h"
#include "dataflashdrv.h"
#include "hal_system.h"

void u2eth_flash_init(void)
{
	uint8_t mflag;
	print_clear_screen();
	mflag = event_load_active_data(EVENT_BOOT_LOAD); //init_at_model();
	if(mflag == 2){ // DataFlash is empty
	  // NOT ANSI escape code to clear screen, clear scrollback buffer, and move cursor to home position
	  /* Fail, DATA_FLASH is restored~
	   */
	  atm_print("%s _Read_AT_DataFlash() fail, atcmd_restore()\r\n", PER_BOOT_BANNER); //APP_BANNER
	  atcmd_restore();
	}
}
