#include <stdint.h>
#include <stdlib.h>
//#include "timer.h"

#include "dm9051.h"
//#include "developer_conf.h" //NOT need as //"main_control.h"/"developer_conf.h"
//#include "dm9051_phc.h"
//#include "atcommand.h"
//#include "etherbridge.h"

#if JOSRANDOM || 1
uint32_t netdev_low_level_random(void) //org. dm9051_phc_random
{
	uint32_t rand_value;
	struct ptptime_t ts;
	int32_t i, enu;
		
		phc_ptptime_gettime(&ts);
		enu = ts.tv_nsec;
		enu &= 0xfff;
		
		rand_value = (uint32_t) ts.tv_nsec;
		//atm_print("first rand_value 0x%06x, enu 0x%06x\r\n", rand_value, enu);
		
		for (i = 0; i < enu; i++) {
			phc_ptptime_gettime(&ts);
			rand_value += (uint32_t) ts.tv_nsec;
		}

		//rand_value = (uint32_t) rand();
	return rand_value;
}
#endif
