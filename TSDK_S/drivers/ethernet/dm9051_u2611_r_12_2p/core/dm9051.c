/* =========================================================================
 * Contents (Phase 7: register map merged in; headers reduced to dm9051.h/config/hal)
 *   1. Private state and version helpers
 *   2. Register and PHY access
 *   3. Lifecycle and reset
 *   4. MAC identity
 *   5. Initialization sequence
 *   6. PHC / PTP
 *   7. RX path
 *   8. TX path
 *   9. Public API
 * ========================================================================= */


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
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "dm9051_config.h"
#include "dm9051_hal.h"
#include "dm9051.h"


/* =========================================================================
 * 1. Private state and version helpers
 * ========================================================================= */

/* Chip register map (merged from dm9051_registers.h in Phase 7). */
#define MAC_ADDR_LENGTH         (6)
typedef uint8_t mac_t[MAC_ADDR_LENGTH];

#define DM9051_NCR                (0x00)
#define DM9051_NSR                (0x01)
#define DM9051_TCR                (0x02)
#define DM9051_TSR1               (0x03)
#define DM9051_TSR2               (0x04)
#define DM9051_RCR                (0x05)
#define DM9051_RSR                (0x06)
#define DM9051_ROCR               (0x07)
#define DM9051_BPTR               (0x08)
#define DM9051_FCTR               (0x09)
#define DM9051_FCR                (0x0A)
#define DM9051_EPCR               (0x0B)
#define DM9051_EPAR               (0x0C)
#define DM9051_EPDRL              (0x0D)
#define DM9051_EPDRH              (0x0E)
#define DM9051_WCR                (0x0F)

#define DM9051_PAR                (0x10)
#define DM9051_MAR                (0x16)

#define DM9051_GPCR               (0x1e)
#define DM9051_GPR                (0x1f)
#define DM9051_TRPAL              (0x22)
#define DM9051_TRPAH              (0x23)
#define DM9051_RWPAL              (0x24)
#define DM9051_RWPAH              (0x25)

#define DM9051_VIDL               (0x28)
#define DM9051_VIDH               (0x29)
#define DM9051_PIDL               (0x2A)
#define DM9051_PIDH               (0x2B)

#define DM9051_CHIPR              (0x2C)
#define DM9051_TCR2               (0x2D)
#define DM9051_OTCR               (0x2E)
#define DM9051_SMCR               (0x2F)

#define DM9051_ATCR               (0x30)
#define DM9051_CSCR               (0x31)
#define DM9051_RCSSR              (0x32)

#define DM9051_PBCR               (0x38)
#define DM9051_INTR               (0x39)
#define DM9051_TXFSSR             (0x3B)
#define DM9051_PPCR               (0x3D)
#define DM9051_IPCOCR             (0x54)
#define DM9051_MPCR               (0x55)
#define DM9051_LMCR               (0x57)
#define DM9051_MBNDRY             (0x5E)

#define DM9051_MRCMDX             (0x70)
#define DM9051_MRRL               (0x74)
#define DM9051_MRRH               (0x75)
#define DM9051_TXPLL              (0x7C)
#define DM9051_TXPLH              (0x7D)
#define DM9051_ISR                (0x7E)
#define DM9051_IMR                (0x7F)

#define PHY_STATUS_REG            (0x01)
#define CHIPR_DM9051A             (0x19)
#define CHIPR_DM9051B             (0x1B)

#define DM9051_NCR_RESET          (0x01)
#define DM9051_IMR_OFF            (0x80)
#define DM9051_TCR2_SET           (0x90)
#define DM9051_RCR_SET            (0x31)
#define DM9051_BPTR_SET           (0x37)
#define DM9051_FCTR_SET           (0x38)
#define DM9051_FCR_SET            (0x28)

#define NCR_EXT_PHY               (1 << 7)
#define NCR_WAKEEN                (1 << 6)
#define NCR_FCOL                  (1 << 4)
#define NCR_FDX                   (1 << 3)
#define NCR_LBK                   (3 << 1)
#define NCR_RST                   (1 << 0)
#define NCR_DEFAULT               (0x0)

#define NSR_SPEED                 (1 << 7)
#define NSR_LINKST                (1 << 6)
#define NSR_WAKEST                (1 << 5)
#define NSR_TX2END                (1 << 3)
#define NSR_TX1END                (1 << 2)
#define NSR_RXOV                  (1 << 1)
#define NSR_RXRDY                 (1 << 0)
#define NSR_CLR_STATUS            (NSR_WAKEST | NSR_TX2END | NSR_TX1END)

#define TCR_RSV_BIT7              (1 << 7)
#define TCR_TJDIS                 (1 << 6)
#define TCR_EXCECM                (1 << 5)
#define TCR_PAD_DIS2              (1 << 4)
#define TCR_CRC_DIS2              (1 << 3)
#define TCR_PAD_DIS1              (1 << 2)
#define TCR_CRC_DIS1              (1 << 1)
#define TCR_TXREQ                 (1 << 0)
#define TCR_DEFAULT               (0x0)

#define TSR_TJTO                  (1 << 7)
#define TSR_LC                    (1 << 6)
#define TSR_NC                    (1 << 5)
#define TSR_LCOL                  (1 << 4)
#define TSR_COL                   (1 << 3)
#define TSR_EC                    (1 << 2)

#define RCR_WTDIS                 (1 << 6)
#define RCR_DIS_LONG              (1 << 5)
#define RCR_DIS_CRC               (1 << 4)
#define RCR_ALL                   (1 << 3)
#define RCR_RUNT                  (1 << 2)
#define RCR_PRMSC                 (1 << 1)
#define RCR_RXEN                  (1 << 0)
#define RCR_DEFAULT               (RCR_DIS_LONG | RCR_DIS_CRC)

#define RSR_RF                    (1 << 7)
#define RSR_MF                    (1 << 6)
#define RSR_LCS                   (1 << 5)
#define RSR_RWTO                  (1 << 4)
#define RSR_PLE                   (1 << 3)
#define RSR_AE                    (1 << 2)
#define RSR_CE                    (1 << 1)
#define RSR_FOE                   (1 << 0)

#define INTR_ACTIVE_LOW           (1 << 0)
#define FCR_TXPEN                 (1 << 5)
#define FCR_BKPA                  (1 << 4)
#define FCR_BKPM                  (1 << 3)
#define FCR_FLCE                  (1 << 0)
#define ATCR_TX_MODE2             (1 << 4)

#define TCSCR_UDPCS_ENABLE        (1 << 2)
#define TCSCR_TCPCS_ENABLE        (1 << 1)
#define TCSCR_IPCS_ENABLE         (1 << 0)

#define RCSSR_UDPS                (1 << 7)
#define RCSSR_TCPS                (1 << 6)
#define RCSSR_IPS                 (1 << 5)
#define RCSSR_UDPP                (1 << 4)
#define RCSSR_TCPP                (1 << 3)
#define RCSSR_IPP                 (1 << 2)
#define RCSSR_RCSEN               (1 << 1)
#define RCSSR_DCSE                (1 << 0)

#define RXB_ERR                   (1 << 1)
#define RXB_RDY                   (1 << 0)
#define PPCR_PAUSE_COUNT          0xF
#define IPCOCR_CLKOUT             (1 << 7)
#define IPCOCR_DUTY_LEN           1
#define LMCR_NEWMOD               (1 << 7)
#define LMCR_TYPED1               (1 << 1)
#define LMCR_TYPED0               (1 << 0)
#define LMCR_MODE1                (LMCR_NEWMOD | LMCR_TYPED0)
#define MBNDRY_WORD               0
#define MBNDRY_BYTE               (1 << 7)
#define ISR_PR                    (1 << 0)
#define IMR_PAR                   (1 << 7)
#define IMR_PRM                   (1 << 0)
#define IMR_INT_DEFAULT           (IMR_PAR | IMR_PRM)
#define IMR_POL_DEFAULT           (IMR_PAR)

#define RSR_ERR_BITS              (RSR_RF | RSR_LCS | RSR_RWTO | \
                                   RSR_AE | RSR_CE | RSR_FOE)
#define BPTR_DEFAULT              (0x3f)
#define FCTR_DEAFULT              (0x38)
#define FCR_DEFAULT               (FCR_TXPEN | FCR_BKPA | FCR_BKPM | FCR_FLCE)
#define SMCR_DEFAULT              (0x0)
#define PBCR_MAXDRIVE             (0x44)

/* Private types and macros (moved from dm9051_internal.h in Phase 3). */
enum dm9051_rx_error_reason {
	DM9051_RX_ERROR_NONE = 0,
	DM9051_RX_ERROR_STATUS,
	DM9051_RX_ERROR_LENGTH,
	DM9051_RX_ERROR_RB_ACCUMULATION,
	DM9051_RX_ERROR_RB_UNEXPECTED
};

struct dm9051_rx_error {
	enum dm9051_rx_error_reason reason;
	uint16_t value;
};

#define DRVBUF_POOL_BUFSIZE        (1514 + 4)
#define TX_CM_HEADLEN              4
#define TIMES_TO_RST               10
#define DM9051_PHY                 (0x40)
#define DM9051_PKT_RDY             (0x01)
#define DM9051_RX_BREAK(expression, handler) \
	do { \
		if ((expression)) { \
			handler; \
		} \
	} while (0)
#define NEQ_TIMES_RXPTR_HINT_TO_RST  3
#define SET_TXPL(l)                cspi_tx_len(l)
#define PAD_LEN(len)               len
#define PHY_ADV_REG                (0x04)
#define BOUND_CONF_BIT             MBNDRY_BYTE
#define SET_RCR()                  cspi_set_rcr(dm9051_inf->force_rcr_all)

/* User policy instance, defined in dm9051_config.c. */
extern const struct instance_data *dm9051_inf;

/* Diagnostics helpers defined in this file (kept external for test code). */
void tx_pointer_timeout(uint32_t timeout_us);
uint16_t env_evaluate_rxb(uint8_t rxb);
uint16_t env_evaluate_rxb_zero(uint8_t rxbyte);
uint8_t hw_env_rx_ready(void);
uint8_t hw_env_diff_rxptr(void);
uint8_t hw_env_isr_rt(uint16_t *p_isr);

#define BUS_SETUP1(f)
#define BUS_OPS1(f, bf, l)

/* Forward declarations for core-private helpers. */
static int validate_macaddr(const uint8_t *adr);
static uint8_t *identified_eth_mac(void);
static uint8_t *identify_eth_mac(const mac_t param);
static void check_force_stop(void);
static void cspi_phycore_on(uint16_t nms);
static void cspi_ncr_reset(uint16_t nms);
static void cspi_core_reset(void);
static const uint8_t *cspi_macaddr_process(const uint8_t *param_adr);
static void cspi_core_start1(void);
static void init_phc_random(void);
static const uint8_t *init_setup(const uint8_t *adr);
static const uint8_t *init_setup_mac(const uint8_t *adr);
static uint16_t cspi_get_chipid(void);
static void cspi_get_par(uint8_t *adr);
static void cspi_set_par(const uint8_t *adr);
static uint16_t cspi_get_rwpa(void);
static uint16_t cspi_get_mrrl(void);
static void dm9051_read_rx_pointers(uint16_t *rwpa_wt, uint16_t *mdra_rd);
static void cspi_set_tier1_reset(uint8_t flg);
static void tx_compl_timeout(uint8_t tcr_wr, uint32_t timeout_us);
static int dm9051_rx_error_take(struct dm9051_rx_error *error);
static int rx_pointers_equ(uint16_t dummy_rwpa, uint16_t rd_now);
static uint16_t rx_head_takelen(uint8_t *receivedata);
static uint16_t cspi_rx_head(void);
static uint16_t cspi_rx_read(uint8_t *buff, uint16_t rx_len);
static uint16_t cspi_tx_len(uint16_t len);
static uint16_t cspi_tx_packet_len(uint16_t len);
static void cspi_tx_write(uint8_t *buf, uint16_t len);
static uint8_t cspi_read_rxb(void);
static int cspi_rx_ready(void);

static int dm9051_dev_found = DMS_NETCARD_NOT_YET;

static mac_t final_mac = {0, 0, 0, 0, 0, 0};

static struct dm9051_rx_error rx_error;

static uint8_t tier1_rst;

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

/* Moved from dm9051_config.c in Phase 6 (defined in Chapters 5 and 9). */
static void cspi_soft_default(void);
static void cspi_set_recv(void);
static void cspi_set_rcr(int force_rcr_all);
static void cspi_disable_irq(void);
void cspi_enable_irq(uint16_t *isr);

/* =========================================================================
 * 2. Register and PHY access
 * ========================================================================= */

static void cspi_write_regs(uint8_t reg, const uint8_t *buf, uint16_t len)
{
  uint16_t i;

  for (i = 0; i < len; i++, reg++)
  {
    hal_write_register(reg, buf[i]);
  }
}

static void cspi_read_regs(uint8_t reg, uint8_t *buf, uint16_t len)
{
  uint16_t i;

  for (i = 0; i < len; i++, reg++)
  {
    buf[i] = hal_read_register(reg);
  }
}

static uint16_t cspi_get_chipid(void)
{
  uint8_t buff[2];

  cspi_read_regs(DM9051_PIDL, buff, 2);
  return buff[0] | buff[1] << 8;
}

static void cspi_phy_write(uint16_t reg, uint16_t value)
{
  int w = 0;

  hal_write_register(DM9051_EPAR, DM9051_PHY | reg);
  hal_write_register(DM9051_EPDRL, (value & 0xff));
  hal_write_register(DM9051_EPDRH, ((value >> 8) & 0xff));
  hal_write_register(DM9051_EPCR, 0xa);
  hal_sw_delay_us(1);

  while (hal_read_register(DM9051_EPCR) & 0x1)
  {
    hal_sw_delay_us(1);
    if (++w >= 500)
      break; // Timeout
  }

  hal_write_register(DM9051_EPCR, 0x0);
}

static void cspi_get_par(uint8_t *adr)
{
  cspi_read_regs(DM9051_PAR, adr, 6);
}

static void cspi_set_par(const uint8_t *adr)
{
  cspi_write_regs(DM9051_PAR, adr, 6);
}

static uint16_t cspi_get_rwpa(void) // wt
{
  return (uint16_t)hal_read_register(DM9051_RWPAL) |     /* 0x24 */
         (uint16_t)hal_read_register(DM9051_RWPAH) << 8; /* 0x25 */
}

static uint16_t cspi_get_mrrl(void) // rd
{
  return (uint16_t)hal_read_register(DM9051_MRRL) |     /* 0x74 */
         (uint16_t)hal_read_register(DM9051_MRRH) << 8; /* 0x75 */
}

static void dm9051_read_rx_pointers(uint16_t *rwpa_wt, uint16_t *mdra_rd)
{
  *rwpa_wt = cspi_get_rwpa();
  *mdra_rd = cspi_get_mrrl();
}

/* =========================================================================
 * 3. Lifecycle and reset
 * ========================================================================= */

void dm9051_force_stop(void)
{
	if (!dm9051_dev_found)
		check_force_stop();
}

/* run_data.core.dev_found, v.s.
 * dm9051_inf->force_stop_if_dm9051_not_found
 */
static void check_force_stop(void)
{
  if (dm9051_inf->force_stop_if_dm9051_not_found)
  {
    while (1)
      ; /* System halt — DM9051 not found */
  }
}

static void cspi_phycore_on(uint16_t nms)
{
  hal_write_register(DM9051_GPR, 0x00); /* Power on PHY */
  hal_sw_delay_ms(nms);
}

static void ncr_compl_timeout(uint32_t timeout_ms)
{
	while (timeout_ms)
	{
		timeout_ms--;
		hal_sw_delay_ms(1);
		if (!(hal_read_register(DM9051_NCR) & DM9051_NCR_RESET))
			return;
		if (!timeout_ms)
			DM9051_LOG("ncr_compl_timeout(uint32_t timeout_ms) -- Check condition!\r\n");
	}
}

static void cspi_ncr_reset(uint16_t nms)
{
  hal_write_register(DM9051_NCR, DM9051_NCR_RESET);
  ncr_compl_timeout(nms);
}

static void cspi_core_reset(void)
{
  cspi_phycore_on(25);
  cspi_ncr_reset(5);
  cspi_soft_default();
}

static void cspi_core_start1(void)
{
  cspi_set_recv();
}

static void cspi_set_tier1_reset(uint8_t flg)
{
	tier1_rst = flg;
}

uint8_t dm9051_tier1_reset(void)
{
	return tier1_rst;
}

/* =========================================================================
 * 4. MAC identity
 * ========================================================================= */

static int is_zero_ether_addr(const uint8_t *addr)
{
	return (*(const uint16_t *)(addr + 0) |
		*(const uint16_t *)(addr + 2) |
		*(const uint16_t *)(addr + 4)) == 0;
}

static int validate_macaddr(const uint8_t *adr)
{
	return (!(0x01 & adr[0]) && !is_zero_ether_addr(adr));
}

#define trace_print_eth_mac(s, adr)                          \
  DM9051_LOG("%s mac address %02x:%02x:%02x:%02x:%02x:%02x\r\n", \
         s, adr[0], adr[1], adr[2], adr[3], adr[4], adr[5])
#define trace_identified_eth_mac(head)                                                 \
  do                                                                              \
  {                                                                               \
    uint8_t addr[6];                                                              \
    memcpy(addr, identified_eth_mac(), MAC_ADDR_LENGTH); /*only for a trace log*/ \
    trace_print_eth_mac(head, addr);                                              \
  } while (0)

static uint8_t *identified_eth_mac(void) // dr_mget_final_mac()
{
  return final_mac;
}

static uint8_t *identify_eth_mac(const mac_t param) // dr_mset_final_mac()
{
//  if (param)
    memcpy(final_mac, param, MAC_ADDR_LENGTH);
//  else
//  {
//    /* random to chip */
//	uint32_t rand_val;
//	if (tapdev == DM9051A_REV) {
//		rand_val = phc_generate_random_number();
//	} else {
//		rand_val = //(rand() & 0xff) << 16 + (rand() & 0xff) << 8 + (rand() & 0xff);
//					phc_generate_random_number();
//	}

//    final_mac[0] = 0x00;
//    final_mac[1] = 0x60;
//    final_mac[2] = 0x6e;
//    final_mac[3] = (rand_val >> 16) & 0xff; //(uint8_t)rand() + 0; /*need real random*/
//    final_mac[4] = (rand_val >> 8) & 0xff; //(uint8_t)rand() + 1; /*need real random*/
//    final_mac[5] = rand_val & 0xff; //(uint8_t)rand() + 2; /*need real random*/
////DM9051_LOG("NON DM9051A_REV, identify_eth_mac.s1 (rand_val >> 16) & 0xff = %x\r\n", (rand_val >> 16) & 0xff);
////DM9051_LOG("NON DM9051A_REV, identify_eth_mac.s2 (rand_val >> 8) & 0xff = %x\r\n", (rand_val >> 8) & 0xff);
////DM9051_LOG("NON DM9051A_REV, identify_eth_mac.s3 (rand_val >> 0) & 0xff = %x\r\n", rand_val & 0xff);
////DM9051_LOG(" #-------------- identify_eth_mac(if to Pre-fetch); random mac %02x%02x%02x %02x%02x%02x ---\r\n",
////    final_mac[0], final_mac[1], final_mac[2], final_mac[3], final_mac[4], final_mac[5]);
//  }
  return final_mac;
}

static const uint8_t *cspi_macaddr_process(const uint8_t *param_adr)
{
  //uint8_t *p = 
//  identify_eth_mac(NULL);
//  DM9051_LOG(" #-------------- random gen mac %02x%02x%02x %02X%02X%02X ---\r\n",
//	final_mac[0], final_mac[1], final_mac[2], final_mac[3], final_mac[4], final_mac[5]);
//  DM9051_LOG(" #-------------- random gen mac %02x%02x%02x %02X%02X%02X ---\r\n",
//	final_mac[0], final_mac[1], final_mac[2], final_mac[3], final_mac[4], final_mac[5]);

  if (param_adr) {
    DM9051_LOG(" #-------------- init_setup(); eeprom mac %02x%02x%02x %02x%02x%02x ---\r\n",
      param_adr[0], param_adr[1], param_adr[2],
      param_adr[3], param_adr[4], param_adr[5]);

    //if (validate_macaddr(param_adr))
    //{
    //  identify_eth_mac(param_adr);
    //  cspi_set_par(identified_eth_mac());
    //  return;
    //}
	if (dm9051_set_mac(param_adr)) {
		identify_eth_mac(param_adr);
		return param_adr;
	}
  }

  do {
	  uint8_t c_adr[6];
	  uint8_t valid = dm9051_get_mac(c_adr);
	  DM9051_LOG(" #-------------- init_setup(); efuse mac %02x%02x%02x %02x%02x%02x ---\r\n",
		c_adr[0], c_adr[1], c_adr[2],
		c_adr[3], c_adr[4], c_adr[5]);
	  if (valid) {
		identify_eth_mac(c_adr);
		return identified_eth_mac();
	  }
	  trace_print_eth_mac("invalid.mac.s", c_adr);
  } while(0);
  
  return NULL;
//  //already is:
//  //final_mac[0] = 0x00;
//  //final_mac[1] = 0x60;
//  //final_mac[2] = 0x6e;
//  //final_mac[3] = (init_random_number >> 16) & 0xff;
//  //final_mac[4] = (init_random_number >> 8) & 0xff;
//  //final_mac[5] = init_random_number & 0xff;

//  DM9051_LOG(" #-------------- init_setup(); finally random mac %02x%02x%02x %02x%02x%02x ---\r\n",
//    final_mac[0], final_mac[1], final_mac[2],
//    final_mac[3], final_mac[4], final_mac[5]);

//  trace_identified_eth_mac("random.mac.e");

//  //cspi_set_par(identified_eth_mac());
//  //dm9051_set_mac(identified_eth_mac());
//  dm9051_set_mac(final_mac);
}

/* =========================================================================
 * 5. Initialization sequence
 * ========================================================================= */

static const uint8_t *init_setup(const uint8_t *adr)
{
  //run_data.core.dev_found = DMS_NETCARD_FOUND;
  cspi_core_reset();
  phc_start_clock();
  if (!cspi_macaddr_process(adr))
	return NULL;
  hal_interrupt_event_clear();
  hal_interrupt_enable();
  cspi_core_start1();
  return identified_eth_mac();
}

static const uint8_t *init_setup_mac(const uint8_t *adr)
{
  cspi_macaddr_process(adr);
  hal_interrupt_event_clear();
  hal_interrupt_enable();
  cspi_core_start1();
  return identified_eth_mac();
}

/* Register defaults and receive setup (moved from dm9051_config.c, Phase 6). */

static void cspi_soft_default(void)
{
  hal_write_register(DM9051_MBNDRY, BOUND_CONF_BIT);
  hal_write_register(DM9051_PPCR, PPCR_PAUSE_COUNT);
  hal_write_register(DM9051_LMCR, LMCR_MODE1);
  hal_write_register(DM9051_INTR, INTR_ACTIVE_LOW);
  if (dm9051_inf->tx_checksuming)
	hal_write_register(DM9051_CSCR, TCSCR_IPCS_ENABLE | TCSCR_UDPCS_ENABLE | TCSCR_TCPCS_ENABLE);
  if (dm9051_inf->rx_checksuming)
	hal_write_register(DM9051_RCSSR, RCSSR_RCSEN | RCSSR_DCSE);
  #if defined(INT_CLKOUT)
    hal_write_register(DM9051_IPCOCR, IPCOCR_CLKOUT | IPCOCR_DUTY_LEN);
  #endif
}

static void cspi_isr_enab(uint16_t *isr)
{
  *isr = hal_read_register(DM9051_ISR);
  hal_write_register(DM9051_ISR, (uint8_t)*isr);
}

static void cspi_imr_disab(void)
{
  hal_write_register(DM9051_IMR, IMR_PAR);
}

static void cspi_imr_enab(void)
{
  hal_write_register(DM9051_IMR, internal_active_interrupt_mode() == INPUT_MODE_POLL ? IMR_POL_DEFAULT : IMR_INT_DEFAULT);
}

static void cspi_disable_irq(void)
{
  cspi_imr_disab();
}

void cspi_enable_irq(uint16_t *isr)
{
  cspi_isr_enab(isr);
  cspi_imr_enab(); // dm9051_cspi_set_imr()
}

static void cspi_set_mar(void)
{
  int i;

  for (i = 0; i < 8; i++)
  {
    hal_write_register(DM9051_MAR + i, (i == 7) ? 0x80 : 0x00);
  }
}

static void cspi_set_rcr(int force_rcr_all)
{
  uint8_t val = RCR_DEFAULT | RCR_RXEN;

  hal_write_register(DM9051_RCR,
                force_rcr_all ? (val | RCR_ALL | RCR_PRMSC) : val);
}

static void cspi_set_fcr(void)
{
  if (dm9051_inf->force_flow_control)
  {
    hal_write_register(DM9051_FCR, FCR_DEFAULT);       //_FCR_DEFAULT1
    cspi_phy_write(PHY_ADV_REG, 0x0400 | 0x01e1); // phy_write(04, flow)
  }
}

static void cspi_set_recv(void)
{
  /* Configure multicast addresses */
  cspi_set_mar();

  cspi_set_fcr();

  /* Configure interrupt settings */
  cspi_imr_enab(); //~dm9051_cspi_set_imr(); directly

  /* Configure receive settings */
  SET_RCR();
}

/* =========================================================================
 * 6. PHC / PTP
 * ========================================================================= */

void dm9051_phc_start_clock(void)
{
	init_phc_random();
}


static void init_phc_random(void)
{
  cspi_core_reset();
  phc_start_clock();
}

void phc_ptptime_gettime(struct ptptime_t *timestamp)
{
	int i;
	uint8_t g_time_buf[8];
  // 1. Write MAC register 0x61 to reset index (bit.7=1), Reset Register 68H Index.
  // dm9051_cspi_write_reg(0x61, 0x80);
  // Setup register 0x61 to 0x84, Read PTP Clock Time(bit.2=1)
  // buf[0] = 0x84;
  hal_write_register(0x61, 0x84);

  // Read register 0x68, PTP Clock read data (index 0x0 - index 0x7)
  // for loop 8 times to read 8 bytes
  for(i = 0; i < 8; i++)
  {
    g_time_buf[i] = hal_read_register(0x68);
  }
  timestamp->tv_nsec = (uint32_t)g_time_buf[0] | (uint32_t)g_time_buf[1] << 8 | (uint32_t)g_time_buf[2] << 16 | (uint32_t)g_time_buf[3] << 24;
  timestamp->tv_sec = (uint32_t)g_time_buf[4] | (uint32_t)g_time_buf[5] << 8 | (uint32_t)g_time_buf[6] << 16 | (uint32_t)g_time_buf[7] << 24;

}

void phc_start_clock(void)
{
	#define TIMER_SEC_COUNT		1000 //CLOCK_SECOND
	#define TIMER_MINISEC_COUNT	(TIMER_SEC_COUNT/1000)
	
	if (dm9051_is_dm9051a()) {

		/* dm9051a_init_ptp()= PTP restart sequence */
		hal_write_register(0x60, 0x01); /* PTP restart bit */

		//delay_ms(1);= 
		//	now = clock_time();
		//	while ((clock_time() - now) < (CLOCK_SECOND/1000)) ;
		hal_sw_delay_ms(TIMER_MINISEC_COUNT);

		hal_write_register(0x60, 0x00);

		/* Enable PTP functionality */
		hal_write_register(0x61, 0x01); /* PTP Enable */
	}
}

/* =========================================================================
 * 7. RX path
 * ========================================================================= */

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

static int dm9051_rx_error_take(struct dm9051_rx_error *error)
{
	if (rx_error.reason == DM9051_RX_ERROR_NONE)
		return 0;

	*error = rx_error;
	rx_error.reason = DM9051_RX_ERROR_NONE;
	rx_error.value = 0;
	return 1;
}

static int rx_pointers_equ(uint16_t dummy_rwpa, uint16_t rd_now)
{
  return dummy_rwpa == rd_now;
}

static uint16_t rx_head_takelen(uint8_t *receivedata)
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

static uint16_t cspi_rx_head(void)
{
  uint8_t receivedata[4];
  hal_read_data(receivedata, 4);
  hal_write_register(DM9051_ISR, 0x80);

//.
//  memcpy(rx_header, receivedata, 4); //#if APP_DM9006_RAW_CAPTURE//#endif
//dm_reserve_input_head_and_time(receivedata);

  return rx_head_takelen(receivedata);
}

static uint16_t cspi_rx_read(uint8_t *buff, uint16_t rx_len)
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

static uint8_t cspi_read_rxb(void)
{
  hal_read_register(DM9051_MRCMDX);
  return hal_read_register(DM9051_MRCMDX);
}

static int cspi_rx_ready(void)
{
  uint8_t rxbyte; //= 0x25;

  /* Read and validate RX byte */
  rxbyte = cspi_read_rxb();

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
	if (cspi_rx_ready()) {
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

/* =========================================================================
 * 8. TX path
 * ========================================================================= */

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

static void tx_compl_timeout(uint8_t tcr_wr, uint32_t timeout_us)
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

static uint16_t cspi_tx_len(uint16_t len)
{
  hal_write_register(DM9051_TXPLL, len & 0xff);
  hal_write_register(DM9051_TXPLH, (len >> 8) & 0xff);
  return len;
}

static uint16_t cspi_tx_packet_len(uint16_t len)
{
  return SET_TXPL(len);
}

static void cspi_tx_write(uint8_t *buf, uint16_t len)
{
  hal_write_data(buf, PAD_LEN(len));
}

/* =========================================================================
 * 9. Interrupt API and multicast (IGMP)
 * (moved from dm9051_config.c in Phase 6)
 * ========================================================================= */

int dm9051_interrupt_get(void)
{
#if defined(DMPLUG_INT)
  if (hal_interrupt_event_take()) {
    cspi_disable_irq();
    return 1;
  }
  return 0;
#else
  return 1;
#endif
}

void dm9051_interrupt_reset(void)
{
#if defined(DMPLUG_INT)
	uint16_t isrs;
	cspi_enable_irq(&isrs);
	hal_interrupt_service_complete();
#endif
}

void dm9051_interrupt_mask(void)
{
	cspi_disable_irq();
}

void dm9051_interrupt_line_enable(void)
{
	hal_interrupt_enable();
}

static void ip_to_mac_multicast(uint32_t ip_addr, uint8_t *mac_addr)
{
	mac_addr[0] = 0x01;
	mac_addr[1] = 0x00;
	mac_addr[2] = 0x5E;
	mac_addr[3] = (uint8_t)((ip_addr >> 8) & 0x7F);
	mac_addr[4] = (uint8_t)((ip_addr >> 16) & 0xFF);
	mac_addr[5] = (uint8_t)((ip_addr >> 24) & 0xFF);
}

static uint32_t ether_crc(int length, const unsigned char *data)
{
	int i, j;
	uint32_t crc = 0xFFFFFFFF;

	for (j = 0; j < length; j++) {
		crc ^= data[j];
		for (i = 0; i < 8; i++) {
			if (crc & 1)
				crc = (crc >> 1) ^ 0xEDB88320;
			else
				crc >>= 1;
		}
	}
	return crc;
}

static uint8_t MacHash(const uint8_t *Mac)
{
	return ether_crc(6, Mac) & 0x3F;
}

static void Dm9051_Multicast_Modify_add(const unsigned char hash_value)
{
	unsigned char hash_group = hash_value / 8;
	unsigned char hash_bit = hash_value % 8;
	uint8_t mcast_hash[8];
	int i;

	for (i = 0; i < 8; i++)
		mcast_hash[i] = hal_read_register(DM9051_MAR + i);

	mcast_hash[hash_group] |= (1 << hash_bit);
	hal_write_register(DM9051_MAR + hash_group, mcast_hash[hash_group]);

	for (i = 0; i < 8; i++)
		mcast_hash[i] = hal_read_register(DM9051_MAR + i);

	DM9051_LOG("      OUT HASH: %02x %02x %02x %02x  %02x %02x %02x %02x\r\n",
		   mcast_hash[0], mcast_hash[1], mcast_hash[2], mcast_hash[3],
		   mcast_hash[4], mcast_hash[5], mcast_hash[6], mcast_hash[7]);
}

static void Dm9051_Multicast_Modify_del(const unsigned char hash_value)
{
	unsigned char hash_group = hash_value / 8;
	unsigned char hash_bit = hash_value % 8;
	uint8_t mcast_hash[8];
	int i;

	for (i = 0; i < 8; i++)
		mcast_hash[i] = hal_read_register(DM9051_MAR + i);

	mcast_hash[hash_group] &= ~(1 << hash_bit);
	hal_write_register(DM9051_MAR + hash_group, mcast_hash[hash_group]);

	for (i = 0; i < 8; i++)
		mcast_hash[i] = hal_read_register(DM9051_MAR + i);

	DM9051_LOG("      OUT HASH: %02x %02x %02x %02x  %02x %02x %02x %02x\r\n",
		   mcast_hash[0], mcast_hash[1], mcast_hash[2], mcast_hash[3],
		   mcast_hash[4], mcast_hash[5], mcast_hash[6], mcast_hash[7]);
}

static void dm9051_rx_mode_add_hash(const uint32_t ip_addr)
{
	uint8_t mac[6];
	uint8_t hash_val;

	ip_to_mac_multicast(ip_addr, mac);
	DM9051_LOG("[PTPD] ip_to_mac_multicast: ip %d.%d.%d.%d to mac %02x:%02x:%02x:%02x:%02x:%02x\r\n",
		   (ip_addr >> 0) & 0xff, (ip_addr >> 8) & 0xff,
		   (ip_addr >> 16) & 0xff, ip_addr >> 24,
		   mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
	hash_val = MacHash(mac);
	DM9051_LOG("     .MAC HASH: %02x:%02x:%02x:%02x:%02x:%02x= hash_val %u\r\n",
		   mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], hash_val);
	Dm9051_Multicast_Modify_add(hash_val);
}

static void dm9051_rx_mode_del_hash(const uint32_t ip_addr)
{
	uint8_t mac[6];
	uint8_t hash_val;

	ip_to_mac_multicast(ip_addr, mac);
	hash_val = MacHash(mac);
	DM9051_LOG("     .MAC HASH: %02x:%02x:%02x:%02x:%02x:%02x= hash_val %u\r\n",
		   mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], hash_val);
	Dm9051_Multicast_Modify_del(hash_val);
}

void dm9051_igmp_ctrl(const uint32_t group, int op_action)
{
	switch (op_action) {
	case 1:
		dm9051_rx_mode_add_hash(group);
		break;
	case 0:
		dm9051_rx_mode_del_hash(group);
		break;
	}
}

/* =========================================================================
 * 10. Public API
 * ========================================================================= */

void dm9051_spi_speed_conf(void)
{
	hal_transport_configure_speed();
}

uint32_t dm9051_spi_busclk(void)
{
	return hal_transport_busclk();
}

uint32_t dm9051_spi_divclk(void)
{
	return hal_transport_divclk();
}

void dm9051_spi_speed_print(void)
{
	hal_transport_print_speed();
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
		uint16_t pid = cspi_get_chipid();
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
const uint8_t *dm9051_init(const uint8_t *adr)
{ 
  hal_transport_info(HAL_TRANSPORT_INFO_TYPE);
  return init_setup(adr);
}

/* Set up MAC and start receiving without a core reset.
 * (Formerly dm9051_setup_random(); it never generated a random MAC.) */
const uint8_t *dm9051_setup_mac(const uint8_t *adr)
{
	return init_setup_mac(adr);
}

/* Deprecated alias kept for compatibility; use dm9051_setup_mac(). */
const uint8_t *dm9051_setup_random(const uint8_t *adr)
{
	return dm9051_setup_mac(adr);
}

void dm9051_phy_write(uint16_t reg, uint16_t value)
{
	cspi_phy_write(reg, value);
}

int dm9051_set_mac(const uint8_t *mac)
{
	if (!validate_macaddr(mac))
		return 0;

	cspi_set_par(mac);
	return 1;
}

int dm9051_get_mac(uint8_t *mac)
{
	cspi_get_par(mac);
	return validate_macaddr(mac);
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

  cspi_set_tier1_reset(0);
  if (dm9051_rx_error_take(&rx_error))
    goto recover_rx;

  if (cspi_rx_ready()) {
    rx_len = cspi_rx_head();
    if (dm9051_rx_error_take(&rx_error))
      goto recover_rx;
    return cspi_rx_read(buf, rx_len);
  }

  if (dm9051_rx_error_take(&rx_error))
    goto recover_rx;
  return 0;

recover_rx:
  cspi_core_reset();
  hal_interrupt_event_clear();
  hal_interrupt_enable();
  cspi_core_start1();
  return 0;
//#if defined(DMPLUG_INT)
//#else
//  if (toolbox_rx_ready()) //Only support polling
//    return cspi_rx_read(buf, cspi_rx_head());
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
  len = cspi_tx_packet_len(len);
  if (len) {
	cspi_tx_write(buf, len);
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
