/**
  ***************************************************************************
  * @file     ticks_f413.h
  * @brief    AT32F413 board environment public API
  ***************************************************************************
  */

#ifndef __AT32F413_TICKS_H
#define __AT32F413_TICKS_H

#ifdef __cplusplus
extern "C" {
#endif

void hw_systick_10ms_init(void);
void hw_tmr_10ms_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __AT32F413_TICKS_H */
