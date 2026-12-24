/**
 * SSDK clock API - self-contained copy of the uIP clock interface.
 */
#ifndef __SSDK_CLOCK_H_COMPAT__
#define __SSDK_CLOCK_H_COMPAT__

#include "clock-arch.h"

typedef int clock_time_t;

void clock_init(void);
clock_time_t clock_time(void);

#ifdef CLOCK_CONF_SECOND
#define CLOCK_SECOND CLOCK_CONF_SECOND
#else
#define CLOCK_SECOND (clock_time_t)32
#endif

#endif /* __SSDK_CLOCK_H_COMPAT__ */
