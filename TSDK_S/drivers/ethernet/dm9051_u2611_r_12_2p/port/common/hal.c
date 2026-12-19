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
#include <stdarg.h>
#include <stdio.h>
#include "dm9051_config.h"
#include "dm9051_hal.h"
#include "dm9051_port.h"

//#define udp_print printf //self declaration!!
//#define atm_print atcmd_printf
//void atcmd_print(const char *format, ...);

struct intl_hal
{
	uint32_t ext_line;
} hal_data = {
	0xffffffff,
};

/* ver.c */
char *hal_get_dm9051_date(void)
{
	return dm9051_support_date;
}

char *hal_get_dm9051_release_num(void)
{
	return dm9051_release_num;
}

/**
 * @brief  Query transport configuration info by index.
 * @param  index  One of hal_transport_info_idx_t values
 * @return Descriptive string for the requested info
 */
const char *hal_transport_info(hal_transport_info_idx_t index)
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
	return hhal_busclk();
}

uint32_t hal_transport_divclk(void)
{
	return hhal_divclk();
}

void hal_transport_print_speed(void)
{
	hhal_transport_print_speed();
}

void hal_active_interrupt_info(void)
{
}

int hal_active_interrupt_mode(void)
{
#if defined(DMPLUG_INT)
	#if defined(INT_CLKOUT)
	return INPUT_MODE_INTERRUPT_CLKOUT;
	#else
	return INPUT_MODE_INTERRUPT;
	#endif
#else
	return INPUT_MODE_POLL;
#endif
}

const char *hal_active_interrupt_desc(void)
{
#if defined(DMPLUG_INT)
	#if defined(INT_CLKOUT)
	return "INT CLKOUT";
	#else
	return "INT";
	#endif
#else
	return "POL";
#endif
}

void hal_platform_initialize(void)
{
	hhal_rst_initialize();
	hhal_rst_hi();
	hhal_transport_initialize();
	hal_data.ext_line = hhal_interrupt_initialize(); //hal_interrupt_initialize();
}

void hal_platform_reset(void)
{
	hhal_rst_lo();
	hal_delay_us(500);
	hhal_rst_hi();
	hal_delay_us(250);
}

int hal_interrupt_event_take(void)
{
	return hhal_interrupt_event_take(hal_data.ext_line);
}

void hal_interrupt_service_complete(void)
{
	hhal_interrupt_service_complete(hal_data.ext_line);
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
void      hal_write_data(uint8_t *buf, uint16_t len)
{
	hhal_spi_cs_low();
	hhal_spi_transfer_byte(REG_REMAP(DM9051_MWCMD) | OPC_REG_W);
	hhal_spi_transfer_buffer(NULL, buf, len);
	hhal_spi_cs_high();
}

#if APP_MCU_HW_DELAY
void hal_mcu_delay_init(void)
{
	hhal_hw_delay_init();
}

void hal_mcu_delay_us(uint32_t nus)
{
	hhal_hw_delay_us(nus);
}

void hal_mcu_delay_ms(uint16_t nms)
{
	hhal_hw_delay_ms(nms);
}
#endif

void hal_delay_us(uint32_t nus)
{
#if APP_MCU_HW_DELAY
	hhal_hw_delay_us(nus);
#else
	hhal_sw_delay_us(nus);
#endif
}

void hal_delay_ms(uint16_t nms)
{
#if APP_MCU_HW_DELAY
	hhal_hw_delay_ms(nms);
#else
	hhal_sw_delay_ms(nms);
#endif
}

uint32_t hal_sw_tickcount(void)
{
	return hhal_sw_tickcount();
}

void hal_system_delay_init(void)
{
#if APP_MCU_HW_DELAY
	hal_mcu_delay_init();
	hal_mcu_delay_ms(300);
#endif
	hal_sw_count_delay_preset();
	hhal_sw_delay_ms(300);
	hal_sw_count_delay_init();
}

void hal_system_delay_ms(uint16_t nms)
{
	hal_delay_ms(nms);
}

void hal_sw_count_delay_preset(void)
{
	HHAL_SW_DELAY_PRESET(); //=hhal_sw_delay_preset
}

void hal_sw_count_delay_init(void)
{
	HHAL_SW_DELAY_SETUP(); //=hhal_sw_delay_setup
//	HHAL_SW_DELAY_SETUP(); //repeat 1, is ok
//	HHAL_SW_DELAY_SETUP(); //repeat 2, is ok
	
//	hal_print("[TEST END]\r\n");
//	while (1) ;
}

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

void hal_print(const char *format, ...)
{
	//hhal_print(format, ...);=
	char at_tmpstr[256];
	va_list args;
	uint16_t txlen;

	va_start(args, format);
	txlen = vsnprintf(at_tmpstr, sizeof(at_tmpstr), format, args);
	va_end(args);

	if (txlen > sizeof(at_tmpstr) - 1) {
		txlen = sizeof(at_tmpstr) - 1;
	}

	hhal_board_print((const uint8_t *)at_tmpstr, txlen);
}

void null_hal_print(const char *format, ...)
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

void DM9051_LOG(const char *format, ...)
{
}
