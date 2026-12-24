/**
 * SSDK timer API - self-contained copy of the uIP timer interface.
 */
#ifndef __SSDK_TIMER_H_COMPAT__
#define __SSDK_TIMER_H_COMPAT__

#include "clock.h"

struct timer {
  clock_time_t start;
  clock_time_t interval;
};

void timer_set(struct timer *t, clock_time_t interval);
void timer_reset(struct timer *t);
void timer_restart(struct timer *t);
int timer_expired(struct timer *t);
void uip_timer_delay_ms(clock_time_t ms);
clock_time_t timer_get_current_exhaust(struct timer *t);
clock_time_t timer_get_current_start(struct timer *t);
clock_time_t timer_get_current_interval(struct timer *t);

#endif /* __SSDK_TIMER_H_COMPAT__ */
