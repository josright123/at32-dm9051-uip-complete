#include <stdio.h>
//void Delay_Init(void); 
//void delay_init(void); //#include "delay/delay.h"          /* MCU-specific — replace when porting */
#include "dm9051_hal.h" //for hal_drv_print, hal_null_print
#include "dm9051_port.h"

/* -----------------------------------------------------------------------
 * Delay layer for MH2203 (MH22xx).
 *
 * To port to another MCU, replace this file only:
 *   hhal_delay_init() — call your platform's delay init (e.g. SysTick config)
 *   hhal_delay_ms()   — call your platform's millisecond delay
 * ----------------------------------------------------------------------- */

/* -----------------------------------------------------------------------
 * Delay initialisation — call once at startup before any HAL_delay_ms use.
 * ----------------------------------------------------------------------- */
/* -----------------------------------------------------------------------
 * Millisecond blocking delay.
 * ----------------------------------------------------------------------- */
//#define HAL_delay_init			 hhal_delay_init
//#define HAL_delay_ms(ms)		 hhal_delay_ms(ms)
//void hal_delay_init(void);
//void hal_delay_ms(uint32_t ms);

//void hal_delay_init(void)
//{
//	udp_print("[hal_delay_init] Delay init\n");
//	Delay_Init();
//	delay_init();
//}

//void hal_delay_ms(uint32_t ms)
//{
//	Delay_Ms((uint16_t)ms);
//}

//#include "dm9051_JJ222.c"
uint32_t driver_increase_cardonality = DRIVER_INCREASE_MODE_CARDINALITY; //= 10000;

// ------------------------------------------------------------------------------
// DAVICOM_HalTicks increase by SysTick_Handler or added by dm9051 driver itself.
// Both are OK.
//
// If by SysTick_Handler, davicom_haltick() cyclic called,
// ------------------------------------------------------------------------------
static uint32_t DAVICOM_HalTicks = 0;

//#define __DRIVER_INCREASE_MODE_CARDINALITY 10000 // 1000000 NG //100000 ok now
//#define __DRIVER_INCREASE_MODE_CARDINALITY 10000
//#define __HAL_davicom_clock_count __hhal_sw_tickcount
//uint32_t __hhal_sw_tickcount(void);
uint32_t hhal_sw_tickcount(void)
{
  static uint32_t hal_tick_count = 0;

  /*[Not only by SysTick counting][if take this, experiment to get 1000000 correction with your system.]*/
  //hal_tick_count++; Too small //Adjustable, Lab. got 32 or less, or more. That increase accuraty.
  hal_tick_count += DRIVER_INCREASE_MODE_CARDI_RATIO;
  if (hal_tick_count >= driver_increase_cardonality /*DRIVER_INCREASE_MODE_CARDINALITY*/)
  {
    hal_tick_count = 0;
    DAVICOM_HalTicks++;
  }
  return DAVICOM_HalTicks;
}

// ---------------
/* Delay Functions
 */
void hhal_sw_delay_us(uint32_t nus) //davicom_delay_us
{
  uint32_t start = HHAL_SW_TICK_COUNT();
  while ((HHAL_SW_TICK_COUNT() - start) < ((nus + 999) / 1000))
    ;
}

void hhal_sw_delay_ms(uint16_t nms) //davicom_delay_ms
{
  uint32_t start = HHAL_SW_TICK_COUNT();
  while ((HHAL_SW_TICK_COUNT() - start) < nms)
    ;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - -
//void _hhal_sw_delay_init(void) Should Top pos
//- - - - - - - - - - - - - - - - - - - - - - - - - -

/* Using hal_null_print, or hal_drv_print
 * Relaese: hal_null_print (no print)
 * Research: hal_drv_print (print for understanding check)
 */
//extern uint32_t driver_increase_cardonality;

static uint32_t dm9051_ticks_reset_init(void)
{
	uint32_t startHALTicks;
	/* reset init */
	driver_increase_cardonality = 0; //clear 'static uint32_t hal_tick_count' in 'hhal_sw_tickcount'
	startHALTicks = HHAL_SW_TICK_COUNT(); //clear 'static uint32_t hal_tick_count' in 'hhal_sw_tickcount'
	
	driver_increase_cardonality = DRIVER_INCREASE_MODE_CARDINALITY;
	return startHALTicks;
}

static uint32_t dm9051_ticks_candi_generation(void)
{
  static uint8_t g_History_check_state = 0;
  uint32_t n, heartbeat_start_stamp = HHAL_SW_TICK_COUNT();

  n = DRIVER_INCREASE_MODE_SAMPLE_COUNT;
  while (n--)
    HHAL_SW_TICK_COUNT();

  n = HHAL_SW_TICK_COUNT() - heartbeat_start_stamp;
  if (n == 0) {
    hal_null_print("[[[%s: %u%s, inc cardi %lu (almost)]]]\r\n",
           "[HEARTBEAT INFO]",
           n,
           " !",
           driver_increase_cardonality);
  }

  if (n == 1) {
    if (g_History_check_state) {
      g_History_check_state = 0;
      return /*endHALTicks = */ HHAL_SW_TICK_COUNT();
    }

    g_History_check_state = 1;
    hal_null_print("n=%lu, cardinality %lu gives N=1, verify once\r\n",
        n, driver_increase_cardonality);
    return 0UL;
  }

  g_History_check_state = 0;
  if (n == 0) {
    hal_null_print("n=%lu, near hit... descrease cardinality: %lu too large, put it %lu\r\n",
        n, driver_increase_cardonality,
        driver_increase_cardonality - (driver_increase_cardonality / 10));
    driver_increase_cardonality -= driver_increase_cardonality / 10;
    return 0UL;
  }

  hal_null_print("n=%lu, increase cardinality: %lu large enough, make it larger %lu\r\n",
      n, driver_increase_cardonality,
      driver_increase_cardonality * n);
  driver_increase_cardonality *= n;
  return 0UL;
}

void hhal_sw_delay_preset(void)
{
	dm9051_ticks_reset_init();
	while (!dm9051_ticks_candi_generation()) ; //here repeat until it return true!
}

void hhal_sw_delay_setup(void)
{
	uint32_t startHALTicks, endHALTicks;
	startHALTicks = dm9051_ticks_reset_init();
#if 0
	hal_drv_print("\r\n");
	hal_drv_print("POWER-ON - System...\r\n");
	hal_drv_print("[POWER-ON].start HALTicks\r\n");
	hal_drv_print("[reset init cardinality: start HALTicks %lu] (only grow from power-on, for reference)\r\n",
					startHALTicks);
#else
	//printf("\r\n");
	//printf("POWER-ON - System...\r\n");
	printf("_sw_delay_setup [POWER-ON - System...].start HALTicks\r\n");
	printf("_sw_delay_setup [reset init cardinality: start HALTicks %lu] (only grow from power-on, for reference)\r\n",
					startHALTicks);
#endif
	//while (!(endHALTicks = dm9051_ticks_candi_generation())) ; //here repeat until it return true!
	do {
		endHALTicks = dm9051_ticks_candi_generation();
	} while(!endHALTicks); //here repeat until it return true!
#if 0
	hal_drv_print("[generate cardinality: end HALTicks %lu] (stepping cardinality: complete, accept %lu)\r\n",
	  endHALTicks, driver_increase_cardonality);
#else
	printf("_sw_delay_setup [generate cardinality: end HALTicks %lu] (stepping cardinality: complete, accept %lu)\r\n",
	  endHALTicks, driver_increase_cardonality);
#endif
}

void hhal_sw_delay_init(void)
{
	hhal_sw_delay_preset(); //hal_sw_count_delay_preset();
	hhal_sw_delay_ms(300);
	hhal_sw_delay_setup(); //hal_sw_count_delay_init();
}

void hal_drv_print(const char *format, ...)
{
	void hal_print(const char *format, ...); //#include "hal_system.h" function of "hhal_board_print_f413.c", ...
	//hal_print(format); //The function outside DM9051 driver, used as to MCU dependent implement source code, ...
	printf(format);
}

void hal_null_print(const char *format, ...)
{
//	char at_tmpstr[256];
//	va_list args;
//	uint16_t txlen;

//	va_start(args, format);
//	txlen = vsnprintf(at_tmpstr, sizeof(at_tmpstr), format, args);
//	va_end(args);

//	if (txlen > sizeof(at_tmpstr) - 1) {
//		txlen = sizeof(at_tmpstr) - 1;
//	}

//	hhal_board_print((const uint8_t *)"TMP: ", 5);
//	hhal_board_print((const uint8_t *)at_tmpstr, txlen);
}
