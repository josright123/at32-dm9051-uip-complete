#include <stdio.h>
//void Delay_Init(void); 
//void delay_init(void); //#include "delay/delay.h"          /* MCU-specific — replace when porting */
#include "dm9051_constants.h"

/* -----------------------------------------------------------------------
 * Delay layer for MH2203 (MH22xx).
 *
 * To port to another MCU, replace this file only:
 *   hal_delay_init() — call your platform's delay init (e.g. SysTick config)
 *   hal_delay_ms()   — call your platform's millisecond delay
 * ----------------------------------------------------------------------- */

/* -----------------------------------------------------------------------
 * Delay initialisation — call once at startup before any HAL_delay_ms use.
 * ----------------------------------------------------------------------- */
void hal_delay_init(void)
{
//	udp_print("[hal_delay_init] Delay init\n");
//	Delay_Init();
//	delay_init();
}

/* -----------------------------------------------------------------------
 * Millisecond blocking delay.
 * ----------------------------------------------------------------------- */
//void hal_delay_ms(uint32_t ms)
//{
//	Delay_Ms((uint16_t)ms);
//}

//#include "dm9051_JJ222.c"

// ------------------------------------------------------------------------------
// DAVICOM_HalTicks increase by SysTick_Handler or added by dm9051 driver itself.
// Both are OK.
//
// If by SysTick_Handler, davicom_haltick() cyclic called,
// ------------------------------------------------------------------------------
//#define DRIVER_INCREASE_MODE_CARDINALITY 10000 // 1000000 NG //100000 ok now
static uint32_t DAVICOM_HalTicks = 0;

uint32_t davicom_haltickcount(void)
{
  static uint32_t hal_tick_count = 0;

  /*[Not only by SysTick counting][if take this, experiment to get 1000000 correction with your system.]*/
  hal_tick_count++;
  if (hal_tick_count >= DRIVER_INCREASE_MODE_CARDINALITY)
  {
    hal_tick_count = 0;
    DAVICOM_HalTicks++;
  }
  return DAVICOM_HalTicks;
}

// ---------------
/* Delay Functions
 */
void davicom_delay_us(uint32_t nus)
{
  uint32_t start = HAL_davicom_clock_count();
  while ((HAL_davicom_clock_count() - start) < ((nus + 999) / 1000))
    ;
}

void davicom_delay_ms(uint16_t nms)
{
  uint32_t start = HAL_davicom_clock_count();
  while ((HAL_davicom_clock_count() - start) < nms)
    ;
}

