#include <stdarg.h>
#include <stdlib.h>
#include "dm9051_internal.h"
#include "dm9051.h"
#include "dm9051_phc.h"
//#include "main_control.h"
//#include "trans_level.h"
//#include "dm9051_diag_n.h"

uint16_t dm9051_cspi_tx_len(uint16_t len)
{
  hal_write_register(DM9051_TXPLL, len & 0xff);
  hal_write_register(DM9051_TXPLH, (len >> 8) & 0xff);
  return len;
}

uint16_t dm9051_cspi_tx_packet_len(uint16_t len)
{
  return SET_TXPL(len);
}

void dm9051_cspi_tx_write(uint8_t *buf, uint16_t len)
{
  hal_write_data(buf, PAD_LEN(len));
}

//void tx_pointer_timeout(uint32_t timeout_us)
//{
//	hal_write_register(0x55, 0x02);
//	while (timeout_us) {
//		timeout_us--;
//		hal_sw_delay_us(1);
//		if (!(hal_read_register(0x55) & 0x02))
//			return;
//		if (!timeout_us)
//			DM9051_LOG("tx_chk_timeout(uint32_t timeout_us) -- Check condition!\r\n");
//	}
//}

void tx_compl_timeout(uint8_t tcr_wr, uint32_t timeout_us)
{
	hal_write_register(DM9051_TCR, tcr_wr);
	while (timeout_us) {
		timeout_us--;
		hal_sw_delay_us(1);
		if (!(hal_read_register(DM9051_TCR) & TCR_TXREQ))
			return;
		if (!timeout_us)
			DM9051_LOG("tx_chk_timeout(uint32_t timeout_us) -- Check condition!\r\n");
	}
}
