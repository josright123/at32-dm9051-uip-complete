/**
 * @file     dm9051.c
 * @brief    DM9051 Ethernet Controller Driver for uip, LWIP TCP/IP Stack
 * @version  V1.6.1
 * @date     2025-02-27
 *
 * @author   Joseph CHANG <joseph_chang@davicom.com.tw>
 * @copyright (c) 2023-2026 Davicom Semiconductor, Inc.
 *
 * @details
 *   This driver implements the hardware abstraction layer for the DM9051
 *   Ethernet controller, providing initialization, transmit, and receive
 *   functionality integrated with the LWIP TCP/IP stack.
 *
 *   Key Features:
 *   - Full integration with uip and LWIP TCP/IP stack
 *   - Support for interrupt and polling modes
 *   - Configurable MAC address handling
 *   - Error detection and recovery mechanisms
 *
 * @note    First verification: AT32F415
 */
#include <stdio.h>
#include <string.h>
#include "dm9051_internal.h"
#include "dm9051.h"

/* =========================================================================
 * Version Information
 * ========================================================================= */

static void ver_string_get(char *ver_buf, char *path_info)
{
  int found = 0;
  int i, j = 0, n = strlen(path_info);

  for (i = 0; i < n; i++)
  {
    if (found && path_info[i] == '\\')
      break;
    if (path_info[i] == 'v' && path_info[i - 1] == '_')
    {
      found = 1;
      j = 0;
      ver_buf[j++] = path_info[i];
      continue;
    }
    ver_buf[j++] = path_info[i];
  }
  ver_buf[j++] = 0;
}

//#define DRIVER_VERSION "dm9051_edriver %s"
static char *dm_version_info(void)
{
  static char version_string[92];
  char path_info[62]; //[42];
  sprintf(path_info, "%s", __FILE__);
  do {
    char ver_buf[72]; //[12];
    ver_string_get(ver_buf, path_info);
    sprintf(version_string, "%s", ver_buf);
  } while(0);
  DM9051_LOG("[DRIVER ver] %s\r\n", version_string);
  return version_string;
}

static void dm_porting_info(void)
{
  DM9051_LOG("[Porting File] %s\r\n", __FILE__);
}

char *dm9051_info(void)
{
  char *str = dm_version_info();
  dm_porting_info();
  return str; //NULL;
}

const char *dm9051_transport_info(void)
{
  return hal_transport_info(HAL_TRANSPORT_INFO_INSTANCE);
}

/**
 * @brief  Core spi and interrupt initialization
 *
 */
int dm9051_conf(void)
{
  hal_transport_info(HAL_TRANSPORT_INFO_INSTANCE);
  hal_transport_info(HAL_TRANSPORT_INFO_PINS);

  hal_platform_initialize();

  hal_active_interrupt_info();
  return internal_active_interrupt_mode();
}

uint16_t dm9051_probe(void)
{
	hal_sw_delay_init(); //hal_delay_init() //hal_sw_delay_init() //hal_system_delay_init()
	hal_platform_reset();
	
	do {
		//uint8_t rev = hal_read_register(0x5c);
		uint16_t pid = dm9051_cspi_get_chipid();
//hal_drv_print("[dm9051_probe] Test.1. hal_sw_delay_init()\r\n");
//hal_drv_print("[dm9051_probe] Test.2. hal_platform_reset()\r\n");
//hal_drv_print("[dm9051_probe] Test.3. dm9051_cspi_get_chipid() %04x\r\n", pid);
		
		if (pid == 0x9051)
			dm9051_dev_found = DMS_NETCARD_FOUND;
		
		return pid;
	} while(0);
}

/**
 * @brief  Core initialization implementation
 *
 * @param  adr  MAC address to configure
 * @return      Pointer to configured MAC address
 * @note   This function performs complete initialization of the DM9051 including
 *         MAC address configuration and basic setup
 */
//const uint8_t *dm9051_init(const uint8_t *adr)
//{ 
//	hal_platform_reset();

//  if (init_check()) {
//	run_data.core.dev_found = DMS_NETCARD_FOUND;
//	return init_setup(adr);
//  }

//  return NULL;
//}

const uint8_t *dm9051_init(const uint8_t *adr)
{ 
  hal_transport_info(HAL_TRANSPORT_INFO_TYPE);
  return init_setup(adr);
//#if 0
//  if (init_check()) {
//	run_data.core.dev_found = DMS_NETCARD_FOUND;
//	return init_setup(adr);
//  }

//  return NULL;
//#endif
}

const uint8_t *dm9051_setup_random(const uint8_t *adr)
{
	return init_setup_mac(adr);
}

/**
 * @brief  Receive packet from DM9051
 *
 * @param  buff  Buffer to store received packet
 * @return       Length of received packet or 0 if no packet
 *
 * @note   This function handles the complete receive process including
 *         error checking and buffer management
 */
uint16_t dm9051_rx(uint8_t *buf)
{
  uint16_t rx_len;
  struct dm9051_rx_error rx_error;
//  if (dm9051_interrupt_get()) {

  dm9051_cspi_set_tier1_reset(0);
  if (dm9051_rx_error_take(&rx_error))
    goto recover_rx;

  if (dm9051_cspi_rx_ready()) {
    rx_len = dm9051_cspi_rx_head();
    if (dm9051_rx_error_take(&rx_error))
      goto recover_rx;
    return dm9051_cspi_rx_read(buf, rx_len);
  }

  if (dm9051_rx_error_take(&rx_error))
    goto recover_rx;
  return 0;

recover_rx:
  dm9051_cspi_core_reset();
  hal_interrupt_event_clear();
  hal_interrupt_enable();
  dm9051_cspi_core_start1();
  return 0;
//#if defined(DMPLUG_INT)
//#else
//  if (toolbox_rx_ready()) //Only support polling
//    return dm9051_cspi_rx_read(buf, dm9051_cspi_rx_head());
//  return 0;
//#endif

//  }
}

/**
 * @brief  Transmit packet through DM9051
 *
 * @param  buf   Buffer containing packet to transmit
 * @param  len   Length of packet
 *
 * @note   This function handles the transmit process
 *         Yicheng55 recommand, delay check in advance, if not ready Don't send.
 */
void dm9051_tx(uint8_t *buf, uint16_t len)
{
  len = dm9051_cspi_tx_packet_len(len);
  if (len) {
	dm9051_cspi_tx_write(buf, len);
	tx_compl_timeout(TCR_TXREQ, 500);
  }
}

int dm9051_rx_rdy_reg(void)
{
  return hal_read_register(DM9051_NSR) & NSR_RXRDY;
}

uint16_t dm9051_status(void)
{
  uint8_t buff[2], reg = DM9051_NCR;
  uint16_t i;
  for (i = 0; i < 2; i++, reg++)
  {
    buff[i] = hal_read_register(reg);
  }
  return buff[0] | buff[1] << 8;
}
