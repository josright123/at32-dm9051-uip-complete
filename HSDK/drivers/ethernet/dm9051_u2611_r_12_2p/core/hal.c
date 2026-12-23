/**
 *******************************************************************************
 * @file    hal.c
 * @brief   Hardware Abstraction Layer for DM9051 Ethernet Controller
 * 
 * @details Bridges DM9051 core HAL operations to MCU-specific hhal_* APIs.
 * 
 * @version 1.6.1
 * @author  Joseph CHANG
 * @copyright (c) 2023-2026 Davicom Semiconductor, Inc.
 * @date    2026-05-29
 *******************************************************************************
 */
#include <stddef.h>
#include <stdio.h>
#include <stdarg.h>
//#include "dm9051_config.h"
#include "../core/dm9051_hal.h"
#include "../port/dm9051_port.h"

//#define udp_print printf //self declaration!!
//#define atm_print atcmd_printf
//void atcmd_print(const char *format, ...);

struct intl_hal
{
	uint32_t ext_line;
} hal_data = {
	0xffffffff,
};

/**
 * @brief  Query transport configuration info by index.
 * @param  index  One of hal_transport_info_idx_t values
 * @return Descriptive string for the requested info
 */
const char *hal_transport_info(uint8_t index)
{
	if (index == HAL_TRANSPORT_INFO_INSTANCE) {
//#if defined(DMPLUG_INT)
//		udp_print("+$ [SPI Instance] %s / INT\r\n", hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE));
//		atm_print("+$ [SPI Instance] %s / INT\r\n", hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE));
//#else
//		udp_print("+$ [SPI Instance] %s / POL\r\n", hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE));
//		atm_print("+$ [SPI Instance] %s / POL\r\n", hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE));
//#endif
//		udp_print("+$ [SPI Instance] %s\r\n", hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE));
//		atm_print("+$ [SPI Instance] %s\r\n", hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE));
		return hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE);
	}
	if (index == HAL_TRANSPORT_INFO_PINS) {
//		udp_print("[SPI Pins]\r\n");
//		udp_print(" %s\r\n", hhal_transport_info(HAL_TRANSPORT_INFO_PINS));
		return hhal_transport_info(HAL_TRANSPORT_INFO_PINS);
	}
	if (index == HAL_TRANSPORT_INFO_TYPE) {
		return hhal_transport_info(HAL_TRANSPORT_INFO_TYPE);
	}
	if (index == HAL_TRANSPORT_INFO_LABEL) {
		return hhal_transport_info(HAL_TRANSPORT_INFO_LABEL);
	}
	return hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE);
}

void hal_transport_configure_speed(void)
{
	hhal_transport_configure_speed();
}

uint32_t hal_transport_busclk(void)
{
	return hhal_transport_busclk();
}

uint32_t hal_transport_divclk(void)
{
	return hhal_transport_divclk();
}

void hal_transport_print_speed(void)
{
	hhal_transport_print_speed();
}

void hal_active_interrupt_info(void)
{
}

void hal_platform_initialize(void)
{
#if defined(DMPLUG_GPIO_RESET)
	hhal_rst_initialize();
	hhal_rst_hi();
#endif
	hhal_transport_initialize();
#if defined(DMPLUG_INT)
	hal_data.ext_line = hhal_interrupt_initialize(); //hal_interrupt_initialize();
#endif
}

void hal_platform_reset(void)
{
#if defined(DMPLUG_GPIO_RESET)
	hhal_rst_lo();
	hal_sw_delay_us(500);
	hhal_rst_hi();
	hal_sw_delay_us(250);
#endif
}

int hal_interrupt_event_take(void)
{
#if defined(DMPLUG_INT)
	return hhal_interrupt_event_take(hal_data.ext_line);
#else
	return 1;
#endif
}

void hal_interrupt_service_complete(void)
{
#if defined(DMPLUG_INT)
	hhal_interrupt_service_complete(hal_data.ext_line);
#endif
}

void hal_interrupt_event_clear(void)
{
#if defined(DMPLUG_INT)
  hhal_interrupt_event_clear(hal_data.ext_line);
#endif
}

void hal_interrupt_enable(void)
{
#if defined(DMPLUG_INT)
	hhal_interrupt_enable();
#endif
}

#define DM9051_MRCMD              	(0x72)
#define DM9051_MWCMD              	(0x78)
#define OPC_REG_W       			0x80             // Register Write
#define OPC_REG_R   				0x00

#define REG_REMAP(reg)  			((reg) & 0x7f)

/* Hardware Interface Functions */
uint8_t   hal_read_register(uint8_t reg)
{
	uint8_t value;

	hhal_spi_cs_low();
	hhal_spi_transfer_byte(REG_REMAP(reg) | OPC_REG_R);
	value = hhal_spi_transfer_byte(0xFF);
	hhal_spi_cs_high();
	return value;
}
void      hal_write_register(uint8_t reg, uint8_t val)
{
	hhal_spi_cs_low();
	hhal_spi_transfer_byte(REG_REMAP(reg) | OPC_REG_W);
	hhal_spi_transfer_byte(val);
	hhal_spi_cs_high();
}
/**
 * @brief  Burst-read data from DM9051 internal SRAM via SPI (auto-increment address).
 * @param  buf  Receive buffer pointer
 * @param  len  Number of bytes to read
 */
void      hal_read_data(uint8_t *buf, uint16_t len)
{
	hhal_spi_cs_low();
	hhal_spi_transfer_byte(REG_REMAP(DM9051_MRCMD) | OPC_REG_R);
	hhal_spi_transfer_buffer(buf, NULL, len);
	hhal_spi_cs_high();
}
/**
 * @brief  Burst-write data to DM9051 internal SRAM via SPI (auto-increment address).
 * @param  buf  Transmit buffer pointer
 * @param  len  Number of bytes to write
 */
void      hal_write_data(const uint8_t *buf, uint16_t len)
{
	hhal_spi_cs_low();
	hhal_spi_transfer_byte(REG_REMAP(DM9051_MWCMD) | OPC_REG_W);
	hhal_spi_transfer_buffer(NULL, buf, len);
	hhal_spi_cs_high();
}

//#if APP_MCU_HW_DELAY
//void hal_mcu_delay_init(void)
//{
//	hhal_hw_delay_init();
//}

//void hal_mcu_delay_us(uint32_t nus)
//{
//	hhal_hw_delay_us(nus);
//}

//void hal_mcu_delay_ms(uint16_t nms)
//{
//	hhal_hw_delay_ms(nms);
//}
//#endif

void hal_sw_delay_init(void)
{
//#if APP_MCU_HW_DELAY
//	hal_mcu_delay_init();
//	hal_mcu_delay_ms(300);
//#endif
	hhal_sw_delay_init();
}

void hal_sw_delay_us(uint32_t nus) //hal_delay_us
{
//#if APP_MCU_HW_DELAY
//	hhal_hw_delay_us(nus);
//#else
	hhal_sw_delay_us(nus);
//#endif
}

void hal_sw_delay_ms(uint16_t nms) //hal_delay_ms
{
//#if APP_MCU_HW_DELAY
//	hhal_hw_delay_ms(nms);
//#else
	hhal_sw_delay_ms(nms);
//#endif
}

uint32_t hal_sw_tickcount(void)
{
	return hhal_sw_tickcount();
}

//void hal_system_delay_ms(uint16_t nms)
//{
//	hal_sw_delay_ms(nms);
//}

//void hal_sw_count_delay_preset(void)
//{
//	hhal_sw_delay_preset(); //HHAL_SW_DELAY_PRESET(); //=hhal_sw_delay_preset
//}

//void hal_sw_count_delay_init(void)
//{
//	hhal_sw_delay_setup(); //HHAL_SW_DELAY_SETUP(); //=hhal_sw_delay_setup
////	HHAL_SW_DELAY_SETUP(); //repeat 1, is ok
////	HHAL_SW_DELAY_SETUP(); //repeat 2, is ok
//	
////	hal_drv_print("[TEST END]\r\n");
////	while (1) ;
//}

#if 0
/* Called by
 * SysTick_Handler()
 */
void hal_board_mstick_handler(uint32_t period_ms)
{
	hhal_board_mstick_handler(period_ms);
}

uint32_t hal_board_mstick(void)
{
	return hhal_board_mstick();
}
#endif

void hhal_sw_delay_init(void)
{
	hhal_sw_delay_preset(); //hal_sw_count_delay_preset();
	hhal_sw_delay_ms(300);
	hhal_sw_delay_setup(); //hal_sw_count_delay_init();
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

//#include "dm9051_JJ222.c"
uint32_t driver_increase_cardonality = DRIVER_INCREASE_MODE_CARDINALITY; //= 10000;

// ------------------------------------------------------------------------------
// DAVICOM_HalTicks increase by SysTick_Handler or added by dm9051 driver itself.
// Both are OK.
//
// If by SysTick_Handler, davicom_haltick() cyclic called,
// ------------------------------------------------------------------------------
static uint32_t DAVICOM_HalTicks = 0;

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

void hal_drv_print(const char *format, ...)
{
	//void hal_print(const char *format, ...); //#include "hal_system.h" function of "hhal_board_print_f413.c", ...
	//hal_print(format); //The function outside DM9051 driver, used as to MCU dependent implement source code, ...
//printf(format);
	char at_tmpstr[256];
	va_list args;
	uint16_t txlen;
	uint16_t k ;

	va_start(args, format);
	txlen = vsnprintf(at_tmpstr, sizeof(at_tmpstr), format, args);
	va_end(args);

	if (txlen > sizeof(at_tmpstr) - 1) {
		txlen = sizeof(at_tmpstr) - 1;
	}
	
	for (k = 0; k < txlen; k++) {
		fputc(at_tmpstr[k], stdout);
	}
}

void hal_null_print(const char *format, ...)
{
}
