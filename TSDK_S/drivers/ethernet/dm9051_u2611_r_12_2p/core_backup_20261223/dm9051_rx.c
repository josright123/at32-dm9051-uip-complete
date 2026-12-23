#include <stdarg.h>
#include <stdlib.h>
#include "dm9051_internal.h"
#include "dm9051.h"
#include "dm9051_phc.h"
//#include "main_control.h"
//#include "trans_level.h"
//#include "dm9051_diag_n.h"

static struct dm9051_rx_error rx_error;
static uint8_t tier1_rst;

void dm9051_cspi_set_tier1_reset(uint8_t flg)
{
	tier1_rst = flg;
}

uint8_t dm9051_tier1_reset(void)
{
	return tier1_rst;
}

void tx_pointer_timeout(uint32_t timeout_us)
{
	hal_write_register(0x55, 0x02);
	while (timeout_us) {
		timeout_us--;
		hal_sw_delay_us(1);
		if (!(hal_read_register(0x55) & 0x02))
			return;
		if (!timeout_us)
			DM9051_LOG("tx_chk_timeout(uint32_t timeout_us) -- Check condition!\r\n");
	}
}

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

static uint16_t dm9051_rx_report_error(enum dm9051_rx_error_reason reason,
						       uint16_t value)
{
	rx_error.reason = reason;
	rx_error.value = value;

	switch (reason) {
	case DM9051_RX_ERROR_STATUS:
		DM9051_LOG("_dm9051f rx_status error : 0x%02x\r\n", value);
		break;
	case DM9051_RX_ERROR_LENGTH:
		DM9051_LOG("_dm9051f rx_len error : %u\r\n", value);
		break;
	case DM9051_RX_ERROR_RB_ACCUMULATION:
		DM9051_LOG("_dm9051f rxb error accumulation times : %u\r\n", value);
		break;
	case DM9051_RX_ERROR_RB_UNEXPECTED:
		DM9051_LOG("dm9 impossible path error times : %u\r\n", value);
		break;
	default:
		break;
	}
	return 0;
}

int dm9051_rx_error_take(struct dm9051_rx_error *error)
{
	if (rx_error.reason == DM9051_RX_ERROR_NONE)
		return 0;

	*error = rx_error;
	rx_error.reason = DM9051_RX_ERROR_NONE;
	rx_error.value = 0;
	return 1;
}

int rx_pointers_equ(uint16_t dummy_rwpa, uint16_t rd_now)
{
  return dummy_rwpa == rd_now;
}

uint16_t rx_head_takelen(uint8_t *receivedata)
{
  uint16_t rx_len;
  uint8_t rx_status;

  rx_status = receivedata[1];
  rx_len = receivedata[2] + (receivedata[3] << 8);

  DM9051_RX_BREAK((rx_status & RSR_ERR_BITS),
		  return dm9051_rx_report_error(DM9051_RX_ERROR_STATUS,
						 rx_status));
  DM9051_RX_BREAK((rx_len > DRVBUF_POOL_BUFSIZE),
		  return dm9051_rx_report_error(DM9051_RX_ERROR_LENGTH,
						 rx_len));
  return rx_len;
}

uint16_t dm9051_cspi_rx_head(void)
{
  uint8_t receivedata[4];
  hal_read_data(receivedata, 4);
  hal_write_register(DM9051_ISR, 0x80);

//.
//  memcpy(rx_header, receivedata, 4); //#if APP_DM9006_RAW_CAPTURE//#endif
//dm_reserve_input_head_and_time(receivedata);

  return rx_head_takelen(receivedata);
}

uint16_t dm9051_cspi_rx_read(uint8_t *buff, uint16_t rx_len)
{
  if (rx_len)
  {
    hal_read_data(buff, PAD_LEN(rx_len));
    hal_write_register(DM9051_ISR, 0x80);
    BUS_OPS1(bus_work, buff, PAD_LEN(rx_len));

//#if APP_DM9006_RAW_CAPTURE//#endif
//if (dm9006_capture_matches(buff, rx_len, rx_len)) { //dummy now, no check now
//  dm_reserve_input_hexdump(buff, rx_len); //'uip_buf'
//}
    return rx_len;
  }
  return 0;
}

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

uint8_t dm9051_cspi_read_rxb(void)
{
  hal_read_register(DM9051_MRCMDX);
  return hal_read_register(DM9051_MRCMDX);
}

int dm9051_cspi_rx_ready(void)
{
  uint8_t rxbyte; //= 0x25;

  /* Read and validate RX byte */
  rxbyte = dm9051_cspi_read_rxb();

  if (dm9051_inf->rx_checksuming)
  {
    DM9051_RX_BREAK(((rxbyte & 0x03) != DM9051_PKT_RDY && rxbyte != 0), // Need a suitable value instead.
                    return env_evaluate_rxb(rxbyte));
  }
  else
    DM9051_RX_BREAK((rxbyte != DM9051_PKT_RDY && rxbyte != 0),
                    return env_evaluate_rxb(rxbyte));

  DM9051_RX_BREAK((rxbyte == 0),
                  return env_evaluate_rxb_zero(rxbyte));

  return 1;
}

static void dm9051_show_rxbstatistic(uint8_t *htc, int n)
{
  int i;

  DM9051_LOG("SHW rxbStatistic, 254 wrngs\r\n");

  for (i = 0; i < (n + 2); i++)
  {
    if (!(i % 32) && i)
      DM9051_LOG("\r\n");
    if (!(i % 32) || !(i % 16))
      DM9051_LOG("%02x:", i);
    if (!(i % 8))
      DM9051_LOG(" ");
    if (i == 0 || i == 1)
    {
      DM9051_LOG("  ");
      continue;
    }

    /* (drv_print && PRINT_SEMA == SEMA_ON)? */
    DM9051_LOG("%d ", htc[i - 2]);
  }
  DM9051_LOG("\r\n");
}

static uint8_t ret_fire_time(uint8_t *histc, int csize, int i, uint8_t rxb)
{
  DM9051_LOG(" _dm9051f rxb %02x (times %2d)%c\r\n",
         rxb, histc[i],
         (histc[i] == 2) ? '*' : ' ');

  if (histc[i] >= TIMES_TO_RST)
  {
    dm9051_show_rxbstatistic(histc, csize);
    histc[i] = 1;
    return TIMES_TO_RST;
  }

  return 0;
}

uint16_t env_evaluate_rxb(uint8_t rxb)
{
  int i;
  static uint8_t histc[254] = {0};
  uint8_t times = 1;

  for (i = 0; i < sizeof(histc); i++)
  {
    if (rxb == (i + 2))
    {
      histc[i]++;
      times = ret_fire_time(histc, sizeof(histc), i, rxb);

      if (times == 0)
        return 0;

      return dm9051_rx_report_error(DM9051_RX_ERROR_RB_ACCUMULATION,
					     times);
    }
  }

  return dm9051_rx_report_error(DM9051_RX_ERROR_RB_UNEXPECTED, times);
}

uint16_t env_evaluate_rxb_zero(uint8_t rxbyte)
{
  uint16_t dummy_rwpa, rd_now;

  dm9051_read_rx_pointers(&dummy_rwpa, &rd_now);
  if (rx_pointers_equ(dummy_rwpa, rd_now))
	  return 0;
  return 0;
}

uint8_t hw_env_rx_ready(void)
{
	uint16_t isrs = 0x80;
	//uint16_t imrs;
	if (dm9051_cspi_rx_ready()) {
//		histc_by_rxb++;
		isrs = hal_read_register(DM9051_ISR);
		//imrs = hal_read_register(DM9051_IMR);
		if (isrs != 0x80) {
			  uint16_t dummy_rwpa, rd_now;
			  dm9051_read_rx_pointers(&dummy_rwpa, &rd_now);
			
			//if (!(histc_by_rxb % 50)) { //!(histc_by_rxb % 300)
			if (rx_pointers_equ(dummy_rwpa, rd_now))
				DM9051_LOG("_rx_extra [.][by rxb,] [CHK x/%d][isr %02x] fnd (rxptrs %04x/%04x) Also call to dm9051_rx()\r\n",
					/*histc_by_rxb,*/ NEQ_TIMES_RXPTR_HINT_TO_RST, isrs, dummy_rwpa, rd_now);
			return 1; //return;
			//}
		}
	}
	return 0; //return;
}

static void atm_print_known(const char *format, ...)
{
}

uint8_t hw_env_diff_rxptr(void)
{
	uint16_t isrs = 0x80;
	//uint16_t imrs;
	uint16_t dummy_rwpa, rd_now;
	dm9051_read_rx_pointers(&dummy_rwpa, &rd_now);
	if (!rx_pointers_equ(dummy_rwpa, rd_now)) {
		//histc_by_ptrs_nequ++;
		isrs = hal_read_register(DM9051_ISR);
		//imrs = hal_read_register(DM9051_IMR);
		/* fnd, very early
		 */
		if (/*(!(histc_by_ptrs_nequ % 100) && (histc_by_ptrs_nequ != histc_by_ptrs_nequ_save)) ||*/ isrs != 0x80) {
			//histc_by_ptrs_nequ_save = histc_by_ptrs_nequ;
			if (isrs & 0x01) {
				atm_print_known("rx_extra_task [..] So call to dm9051_rx()\r\n");
				//has_diff_rxptr = 1;
				return 1;
			}
		}
	}
	return 0; //return;
}

uint8_t hw_env_isr_rt(uint16_t *p_isr)
{
	*p_isr = hal_read_register(DM9051_ISR);
//	imrs = hal_read_register(DM9051_IMR);
	
	//if ((isrs & 0x7f) & 0x01) 
	if ((*p_isr & 0x81) == 0x81) 
	{
		return 1;
	}
	return 0;
}

