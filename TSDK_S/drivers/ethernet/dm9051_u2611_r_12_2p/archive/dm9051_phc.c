#include <stdlib.h>
//#include "timer.h"

#include "dm9051_internal.h"
//#include "developer_conf.h" //NOT need as //"main_control.h"/"developer_conf.h"
#include "dm9051.h"
#include "dm9051_phc.h"
//#include "atcommand.h"
//#include "etherbridge.h"

#if AT_SHOW_MACRO
extern struct at_funcation at_show;
extern struct eeprom_funcation eeprom_show;
#endif

void phc_ptptime_gettime(struct ptptime_t *timestamp)
{
	int i;
	uint8_t g_time_buf[8];
  // 1. Write MAC register 0x61 to reset index (bit.7=1), Reset Register 68H Index.
  // dm9051_cspi_write_reg(0x61, 0x80);
  // Setup register 0x61 to 0x84, Read PTP Clock Time(bit.2=1)
  // buf[0] = 0x84;
  hal_write_register(0x61, 0x84);

  // Read register 0x68, PTP Clock read data (index 0x0 - index 0x7)
  // for loop 8 times to read 8 bytes
  for(i = 0; i < 8; i++)
  {
    g_time_buf[i] = hal_read_register(0x68);
  }
  timestamp->tv_nsec = (uint32_t)g_time_buf[0] | (uint32_t)g_time_buf[1] << 8 | (uint32_t)g_time_buf[2] << 16 | (uint32_t)g_time_buf[3] << 24;
  timestamp->tv_sec = (uint32_t)g_time_buf[4] | (uint32_t)g_time_buf[5] << 8 | (uint32_t)g_time_buf[6] << 16 | (uint32_t)g_time_buf[7] << 24;

}

void phc_start_clock(void)
{
	#define TIMER_SEC_COUNT		1000 //CLOCK_SECOND
	#define TIMER_MINISEC_COUNT	(TIMER_SEC_COUNT/1000)
	
	if (dm9051_is_dm9051a()) {

		/* dm9051a_init_ptp()= PTP restart sequence */
		hal_write_register(0x60, 0x01); /* PTP restart bit */

		//delay_ms(1);= 
		//	now = clock_time();
		//	while ((clock_time() - now) < (CLOCK_SECOND/1000)) ;
		hal_sw_delay_ms(TIMER_MINISEC_COUNT);

		hal_write_register(0x60, 0x00);

		/* Enable PTP functionality */
		hal_write_register(0x61, 0x01); /* PTP Enable */
	}
}
