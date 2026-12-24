/**
  **************************************************************************
  * @file     at32f413_int.h
  * @brief    header file of main interrupt service routines for at32f413
  **************************************************************************
  */

#ifndef __AT32F413_INT_H
#define __AT32F413_INT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "at32f413.h"

void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SVC_Handler(void);
void DebugMon_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __AT32F413_INT_H */
