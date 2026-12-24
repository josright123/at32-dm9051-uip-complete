/**
  ***************************************************************************
  * @file     ticks_2203.h (f403a)
  * @brief    MH2203 board environment public API (f403a)
  ***************************************************************************
  */

#ifndef __MH2203_ENV_H
#define __MH2203_ENV_H

#ifdef __cplusplus
extern "C" {
#endif

void hw_systick_10ms_init(void);
void hw_tmr_10ms_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __MH2203_ENV_H */
