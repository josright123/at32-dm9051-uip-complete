/**
 *******************************************************************************
 * @file    hal.c
 * @brief   Hardware Abstraction Layer for DM9051 Ethernet Controller
 *
 * @details Bridges DM9051 core HAL operations to MCU-specific hhal_* APIs
 *          provided by the selected port/ implementation.
 *
 *          Contents:
 *            1. Platform lifecycle (init / reset)
 *            2. Transport information and speed
 *            3. Interrupt services
 *            4. Register and data access (SPI opcodes)
 *            5. Delay services (hal_* wrappers)
 *            6. Software tick and delay calibration (hhal_sw_*)
 *            7. Print services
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
#include "../core/dm9051_hal.h"
#include "../port/dm9051_port.h"

/* ------------------------------------------------------------------ */
/* 1. Platform lifecycle                                              */
/* ------------------------------------------------------------------ */

struct intl_hal {
	uint32_t ext_line;   /* EXTI line from port */
} hal_data = { 0xffffffffUL };

void hal_platform_initialize(void)
{
#if defined(DMPLUG_GPIO_RESET)
	hhal_rst_initialize();
	hhal_rst_hi();
#endif
	hhal_transport_initialize();
#if defined(DMPLUG_INT)
	hal_data.ext_line = hhal_interrupt_initialize();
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

/* ------------------------------------------------------------------ */
/* 2. Transport information and speed                                 */
/* ------------------------------------------------------------------ */

const char *hal_transport_info(uint8_t index)
{
	switch (index) {
	case HAL_TRANSPORT_INFO_PINS:
	case HAL_TRANSPORT_INFO_TYPE:
	case HAL_TRANSPORT_INFO_LABEL:
		return hhal_transport_info(index);
	default:   /* HAL_TRANSPORT_INFO_INSTANCE and unknown index */
		return hhal_transport_info(HAL_TRANSPORT_INFO_INSTANCE);
	}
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

/* ------------------------------------------------------------------ */
/* 3. Interrupt services                                              */
/* ------------------------------------------------------------------ */

void hal_active_interrupt_info(void)
{
}

int hal_interrupt_event_take(void)
{
#if defined(DMPLUG_INT)
	return hhal_interrupt_event_take(hal_data.ext_line);
#else
	return 1;   /* polling mode: always ready */
#endif
}

void hal_interrupt_event_clear(void)
{
#if defined(DMPLUG_INT)
	hhal_interrupt_event_clear(hal_data.ext_line);
#endif
}

void hal_interrupt_service_complete(void)
{
#if defined(DMPLUG_INT)
	hhal_interrupt_service_complete(hal_data.ext_line);
#endif
}

void hal_interrupt_enable(void)
{
#if defined(DMPLUG_INT)
	hhal_interrupt_enable();
#endif
}

/* ------------------------------------------------------------------ */
/* 4. Register and data access                                        */
/* ------------------------------------------------------------------ */

#define DM9051_MRCMD	(0x72)   /* memory read command  */
#define DM9051_MWCMD	(0x78)   /* memory write command */
#define OPC_REG_W	0x80     /* register write opcode */
#define OPC_REG_R	0x00     /* register read opcode  */
#define REG_REMAP(reg)	((reg) & 0x7f)

uint8_t hal_read_register(uint8_t reg)
{
	uint8_t value;

	hhal_spi_cs_low();
	hhal_spi_transfer_byte(REG_REMAP(reg) | OPC_REG_R);
	value = hhal_spi_transfer_byte(0xFF);
	hhal_spi_cs_high();
	return value;
}

void hal_write_register(uint8_t reg, uint8_t val)
{
	hhal_spi_cs_low();
	hhal_spi_transfer_byte(REG_REMAP(reg) | OPC_REG_W);
	hhal_spi_transfer_byte(val);
	hhal_spi_cs_high();
}

/**
 * @brief  Burst-read data from DM9051 internal SRAM (auto-increment).
 */
void hal_read_data(uint8_t *buf, uint16_t len)
{
	hhal_spi_cs_low();
	hhal_spi_transfer_byte(REG_REMAP(DM9051_MRCMD) | OPC_REG_R);
	hhal_spi_transfer_buffer(buf, NULL, len);
	hhal_spi_cs_high();
}

/**
 * @brief  Burst-write data to DM9051 internal SRAM (auto-increment).
 */
void hal_write_data(const uint8_t *buf, uint16_t len)
{
	hhal_spi_cs_low();
	hhal_spi_transfer_byte(REG_REMAP(DM9051_MWCMD) | OPC_REG_W);
	hhal_spi_transfer_buffer(NULL, buf, len);
	hhal_spi_cs_high();
}

/* ------------------------------------------------------------------ */
/* 5. Delay services                                                  */
/* ------------------------------------------------------------------ */

void hal_sw_delay_init(void)
{
	hhal_sw_delay_init();
}

void hal_sw_delay_us(uint32_t nus)
{
	hhal_sw_delay_us(nus);
}

void hal_sw_delay_ms(uint16_t nms)
{
	hhal_sw_delay_ms(nms);
}

uint32_t hal_sw_tickcount(void)
{
	return hhal_sw_tickcount();
}

/* ------------------------------------------------------------------ */
/* 6. Software tick and delay calibration                             */
/*                                                                    */
/* DAVICOM_HalTicks is advanced by hhal_sw_tickcount() itself: each   */
/* call adds DRIVER_INCREASE_MODE_CARDI_RATIO to an accumulator;     */
/* every driver_increase_cardonality accumulated counts advance the  */
/* tick by 1 ms. Calibration (preset/setup) tunes the cardinality    */
/* so that DRIVER_INCREASE_MODE_SAMPLE_COUNT calls span ~1 tick.     */
/* ------------------------------------------------------------------ */

uint32_t driver_increase_cardonality = DRIVER_INCREASE_MODE_CARDINALITY;
static uint32_t DAVICOM_HalTicks = 0;

uint32_t hhal_sw_tickcount(void)
{
	static uint32_t hal_tick_count = 0;

	hal_tick_count += DRIVER_INCREASE_MODE_CARDI_RATIO;
	if (hal_tick_count >= driver_increase_cardonality) {
		hal_tick_count = 0;
		DAVICOM_HalTicks++;
	}
	return DAVICOM_HalTicks;
}

void hhal_sw_delay_us(uint32_t nus)
{
	uint32_t start = HHAL_SW_TICK_COUNT();
	while ((HHAL_SW_TICK_COUNT() - start) < ((nus + 999) / 1000))
		;
}

void hhal_sw_delay_ms(uint16_t nms)
{
	uint32_t start = HHAL_SW_TICK_COUNT();
	while ((HHAL_SW_TICK_COUNT() - start) < nms)
		;
}

static uint32_t dm9051_ticks_reset_init(void)
{
	uint32_t startHALTicks;

	/* Clear the accumulator inside hhal_sw_tickcount(). */
	driver_increase_cardonality = 0;
	startHALTicks = HHAL_SW_TICK_COUNT();
	driver_increase_cardonality = DRIVER_INCREASE_MODE_CARDINALITY;
	return startHALTicks;
}

/* Returns nonzero tick stamp once cardinality is calibrated. */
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
			       "[HEARTBEAT INFO]", n, " !",
			       driver_increase_cardonality);
	}

	if (n == 1) {
		if (g_History_check_state) {
			g_History_check_state = 0;
			return HHAL_SW_TICK_COUNT();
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
	while (!dm9051_ticks_candi_generation())
		;   /* repeat until calibrated */
}

void hhal_sw_delay_setup(void)
{
	uint32_t startHALTicks, endHALTicks;

	startHALTicks = dm9051_ticks_reset_init();
	printf("_sw_delay_setup [POWER-ON - System...].start HALTicks\r\n");
	printf("_sw_delay_setup [reset init cardinality: start HALTicks %lu] (only grow from power-on, for reference)\r\n",
	       startHALTicks);

	do {
		endHALTicks = dm9051_ticks_candi_generation();
	} while (!endHALTicks);

	printf("_sw_delay_setup [generate cardinality: end HALTicks %lu] (stepping cardinality: complete, accept %lu)\r\n",
	       endHALTicks, driver_increase_cardonality);
}

void hhal_sw_delay_init(void)
{
	hhal_sw_delay_preset();
	hhal_sw_delay_ms(300);
	hhal_sw_delay_setup();
}

/* ------------------------------------------------------------------ */
/* 7. Print services                                                  */
/* ------------------------------------------------------------------ */

void hal_drv_print(const char *format, ...)
{
	char at_tmpstr[256];
	va_list args;
	uint16_t txlen, k;

	va_start(args, format);
	txlen = vsnprintf(at_tmpstr, sizeof(at_tmpstr), format, args);
	va_end(args);

	if (txlen > sizeof(at_tmpstr) - 1)
		txlen = sizeof(at_tmpstr) - 1;

	for (k = 0; k < txlen; k++)
		fputc(at_tmpstr[k], stdout);
}

void hal_null_print(const char *format, ...)
{
	(void)format;
}
