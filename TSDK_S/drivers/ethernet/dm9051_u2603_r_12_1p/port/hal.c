/**
 *******************************************************************************
 * @file    hhal.c
 * @brief   Hardware Abstraction Layer for DM9051 Ethernet Controller
 * 
 * @details This hhal.c file provides functions for API between core and hhal
 * 
 * @version 1.6.1
 * @author  Joseph CHANG
 * @copyright (c) 2023-2026 Davicom Semiconductor, Inc.
 * @date    2026-05-29
 *******************************************************************************
 */
#include <stdio.h>
#include <stdint.h>
#include "dm9051_constants.h"

#define udp_print printf //self declaration!!

/**
 * @brief  Query SPI configuration info by index.
 * @param  index  One of spi_info_idx_t values
 * @return Descriptive string for the requested info
 */
const char *hal_spi_info(int index)
{
	if (index == SPI_INFO_INSTANCE) {
//		udp_print("[SPI Instance]\r\n");
#if defined(DMPLUG_INT)
		udp_print("[SPI Instance] %s / INT\r\n", hhal_spi_info(SPI_INFO_INSTANCE));
#else
		udp_print("[SPI Instance] %s / POL\r\n", hhal_spi_info(SPI_INFO_INSTANCE));
#endif
		return hhal_spi_info(SPI_INFO_INSTANCE);
	}
	if (index == SPI_INFO_PINS) {
//		udp_print("[SPI Pins]\r\n");
//		udp_print(" %s\r\n", hhal_spi_info(SPI_INFO_PINS));
		return hhal_spi_info(SPI_INFO_PINS);
	}
	if (index == SPI_INFO_TYPE) {
		return hhal_spi_info(SPI_INFO_TYPE);
	}
	if (index == SPI_INFO_LABEL) {
		return hhal_spi_info(SPI_INFO_LABEL);
	}
	return hhal_spi_info(SPI_INFO_INSTANCE);
}

void hal_board_spi_info(void)
{
}

void hal_spi_speed_info(void)
{
}

#define DM9051_MRCMD              	(0x72)
#define DM9051_MWCMD              	(0x78)
#define OPC_REG_W       			0x80             // Register Write
#define OPC_REG_R   				0x00

#define REG_REMAP(reg)  			((reg) & 0x7f)

/* Hardware Interface Functions */
uint8_t   hal_read_reg(uint8_t reg)
{
	uint8_t value;

	hal_stdpin_lo();
	hal_transfer_spi_byte(REG_REMAP(reg) | OPC_REG_R);
	value = hal_transfer_spi_byte(0xFF);
	hal_stdpin_hi();
	return value;
}
void      hal_write_reg(uint8_t reg, uint8_t val)
{
	hal_stdpin_lo();
	hal_transfer_spi_byte(REG_REMAP(reg) | OPC_REG_W);
	hal_transfer_spi_byte(val);
	hal_stdpin_hi();
}
/**
 * @brief  Burst-read data from DM9051 internal SRAM via SPI (auto-increment address).
 * @param  buf  Receive buffer pointer
 * @param  len  Number of bytes to read
 */
void      hal_read_mem(uint8_t *buf, uint16_t len)
{
	hal_stdpin_lo();
	hal_transfer_spi_byte(REG_REMAP(DM9051_MRCMD) | OPC_REG_R);
	hal_transfer_spi_buffer(buf, NULL, len);
	hal_stdpin_hi();
}
/**
 * @brief  Burst-write data to DM9051 internal SRAM via SPI (auto-increment address).
 * @param  buf  Transmit buffer pointer
 * @param  len  Number of bytes to write
 */
void      hal_write_mem(uint8_t *buf, uint16_t len)
{
	hal_stdpin_lo();
	hal_transfer_spi_byte(REG_REMAP(DM9051_MWCMD) | OPC_REG_W);
	hal_transfer_spi_buffer(NULL, buf, len);
	hal_stdpin_hi();
}

