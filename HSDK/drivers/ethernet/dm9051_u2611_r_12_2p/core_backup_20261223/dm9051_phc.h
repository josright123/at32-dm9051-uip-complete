#ifndef __DM9051_PHC_H__
#define __DM9051_PHC_H__

#include <stdint.h>

struct ptptime_t {
	int32_t tv_sec;
	int32_t tv_nsec;
};

void phc_ptptime_gettime(struct ptptime_t *timestamp);
void phc_ptptime_settime(struct ptptime_t *timestamp);
void phc_start_clock(void);

#endif
