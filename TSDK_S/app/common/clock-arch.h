/*
 * Compatibility shim for the migrated SSDK tree.
 * The real implementation remains in the original SDK tree.
 */
#ifndef __CLOCK_ARCH_H__
#define __CLOCK_ARCH_H__
#include <stdint.h>

typedef int clock_time_t;

/* System Timer Source Options */
#define PRIMARY_TIMER_SRC_TMR5            	0  /* 0: TMR5 */
#define PRIMARY_TIMER_SRC_SYSTICK         	1  /* 1: SYSTICK */
//#define CFG_PRIMARY_TIMER_SRC   					PRIMARY_TIMER_SRC_SYSTICK  /* 0: TMR5, 1: SYSTICK */

/* Timer identity */
typedef enum {
    TIMER_SRC_TMR5    = PRIMARY_TIMER_SRC_TMR5,
    TIMER_SRC_SYSTICK = PRIMARY_TIMER_SRC_SYSTICK
} sys_timer_id_t;

#ifndef SYSTEMTICK_PERIOD_MS10
#define SYSTEMTICK_PERIOD_MS10	10
#endif

#define CLOCK_CONF_SECOND	1000

void time_update(sys_timer_id_t caller_id);
uint32_t atp_mstick(void);

#endif /* __CLOCK_ARCH_H__ */
