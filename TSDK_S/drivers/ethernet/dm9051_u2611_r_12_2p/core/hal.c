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
 *            5. Software tick and delay calibration
 *            6. Print services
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
#include "dm9051_config.h"
#include "dm9051_hal.h"
#include "../port/dm9051_port.h"

/* ------------------------------------------------------------------ */
/* Software tick calibration selection                                */
/*                                                                    */
/* hal_sw_delay_* is a busy-wait on a software millisecond tick:      */
/* each hal_tick_count() call adds HAL_TICK_RATIO to an accumulator;  */
/* every hal_tick_divisor accumulated counts advance the tick by      */
/* 1 ms. Calibration (preset/setup in hal_sw_delay_init) tunes the    */
/* divisor so that HAL_TICK_SAMPLE_COUNT calls span ~1 tick, making   */
/* the delay accurate at any core clock without SysTick.              */
/* ------------------------------------------------------------------ */
#ifndef HAL_TICK_RATIO
#define HAL_TICK_RATIO          32
#endif
#ifndef HAL_TICK_SAMPLE_COUNT
#define HAL_TICK_SAMPLE_COUNT   2000
#endif
#define HAL_TICK_CARDINALITY    (HAL_TICK_RATIO * HAL_TICK_SAMPLE_COUNT)

/* ------------------------------------------------------------------ */
/* 1. Platform lifecycle                                              */
/* ------------------------------------------------------------------ */

#if PLUG_ENABLE_INT
static uint32_t hal_interrupt_line = 0xffffffffUL; /* EXTI line from port */
#endif

void hal_platform_initialize(void)
{
#if PLUG_GPIO_RESET
	hhal_rst_initialize();
	hhal_rst_hi();
#endif
	hhal_transport_initialize();
#if PLUG_ENABLE_INT
	hal_interrupt_line = hhal_interrupt_initialize();
#endif
}

void hal_platform_reset(void)
{
#if PLUG_GPIO_RESET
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
#if PLUG_ENABLE_INT
	return hhal_interrupt_event_take(hal_interrupt_line);
#else
	return 1;   /* polling mode: always ready */
#endif
}

void hal_interrupt_event_clear(void)
{
#if PLUG_ENABLE_INT
	hhal_interrupt_event_clear(hal_interrupt_line);
#endif
}

void hal_interrupt_service_complete(void)
{
#if PLUG_ENABLE_INT
	hhal_interrupt_service_complete(hal_interrupt_line);
#endif
}

void hal_interrupt_enable(void)
{
#if PLUG_ENABLE_INT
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
/* 5. Software tick and delay calibration                             */
/*                                                                    */
/* Calibration constants: see selection block at file top.            */
/* ------------------------------------------------------------------ */

uint32_t hal_tick_divisor = HAL_TICK_CARDINALITY;
static uint32_t hal_ticks = 0;

static uint32_t hal_tick_count(void)
{
	static uint32_t hal_tick_accum = 0;

	hal_tick_accum += HAL_TICK_RATIO;
	if (hal_tick_accum >= hal_tick_divisor) {
		hal_tick_accum = 0;
		hal_ticks++;
	}
	return hal_ticks;
}

void hal_sw_delay_us(uint32_t nus)
{
	uint32_t start = hal_tick_count();
	while ((hal_tick_count() - start) < ((nus + 999) / 1000))
		;
}

void hal_sw_delay_ms(uint16_t nms)
{
	uint32_t start = hal_tick_count();
	while ((hal_tick_count() - start) < nms)
		;
}

static uint32_t hal_tick_reset_init(void)
{
	uint32_t startHALTicks;

	/* Clear the accumulator inside hal_tick_count(). */
	hal_tick_divisor = 0;
	startHALTicks = hal_tick_count();
	hal_tick_divisor = HAL_TICK_CARDINALITY;
	return startHALTicks;
}

/* Returns nonzero tick stamp once cardinality is calibrated. */
static uint32_t hal_tick_calibrate_step(void)
{
	static uint8_t g_History_check_state = 0;
	uint32_t n, heartbeat_start_stamp = hal_tick_count();

	n = HAL_TICK_SAMPLE_COUNT;
	while (n--)
		hal_tick_count();

	n = hal_tick_count() - heartbeat_start_stamp;
	if (n == 0) {
		hal_null_print("[[[%s: %u%s, inc cardi %lu (almost)]]]\r\n",
			       "[HEARTBEAT INFO]", n, " !",
			       hal_tick_divisor);
	}

	if (n == 1) {
		if (g_History_check_state) {
			g_History_check_state = 0;
			return hal_tick_count();
		}
		g_History_check_state = 1;
		hal_null_print("n=%lu, cardinality %lu gives N=1, verify once\r\n",
			       n, hal_tick_divisor);
		return 0UL;
	}

	g_History_check_state = 0;
	if (n == 0) {
		hal_null_print("n=%lu, near hit... descrease cardinality: %lu too large, put it %lu\r\n",
			       n, hal_tick_divisor,
			       hal_tick_divisor - (hal_tick_divisor / 10));
		hal_tick_divisor -= hal_tick_divisor / 10;
		return 0UL;
	}

	hal_null_print("n=%lu, increase cardinality: %lu large enough, make it larger %lu\r\n",
		       n, hal_tick_divisor,
		       hal_tick_divisor * n);
	hal_tick_divisor *= n;
	return 0UL;
}

static void hal_tick_preset(void)
{
	hal_tick_reset_init();
	while (!hal_tick_calibrate_step())
		;   /* repeat until calibrated */
}

static void hal_tick_setup(void)
{
	uint32_t startHALTicks, endHALTicks;

	startHALTicks = hal_tick_reset_init();
	printf("hal_sw_delay_setup [POWER-ON - System...].start HALTicks\r\n");
	printf("hal_sw_delay_setup [reset init cardinality: start HALTicks %lu] (only grow from power-on, for reference)\r\n",
	       startHALTicks);

	do {
		endHALTicks = hal_tick_calibrate_step();
	} while (!endHALTicks);

	printf("hal_sw_delay_setup [generate cardinality: end HALTicks %lu] (stepping cardinality: complete, accept %lu)\r\n",
	       endHALTicks, hal_tick_divisor);
}

void hal_sw_delay_init(void)
{
	hal_tick_preset();
	hal_sw_delay_ms(300);
	hal_tick_setup();
}

/* ------------------------------------------------------------------ */
/* 6. Print services                                                  */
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
	//or
	//hal_uart_at_trans_write(at_tmpstr, txlen);
}

void hal_null_print(const char *format, ...)
{
	(void)format;
}
