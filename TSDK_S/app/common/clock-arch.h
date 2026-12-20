/*
 * Compatibility shim for the migrated SSDK tree.
 * The real implementation remains in the original SDK tree.
 */
#ifndef __CLOCK_ARCH_H__
#define __CLOCK_ARCH_H__
#include <stdint.h>

typedef int clock_time_t;

#ifndef SYSTEMTICK_PERIOD_MS10
#define SYSTEMTICK_PERIOD_MS10	10
#endif

#define CLOCK_CONF_SECOND	1000

uint32_t atp_mstick(void);

#endif /* __CLOCK_ARCH_H__ */
