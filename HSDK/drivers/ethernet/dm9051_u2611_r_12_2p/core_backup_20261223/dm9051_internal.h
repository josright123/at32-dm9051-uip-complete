#ifndef DM9051_INTERNAL_H
#define DM9051_INTERNAL_H

/* Private chip-core and in-tree helper declarations; not an app or port API. */

#include "dm9051_config.h"
#include "dm9051_registers.h"
#include "dm9051_hal.h"

/* Shared core state and initialization helpers. */
//void atcmd_printf(const char *format, ...);
//#define DM9051_LOG(...) atcmd_printf(__VA_ARGS__)

extern const struct instance_data *dm9051_inf;
extern int dm9051_dev_found;

uint8_t init_check(void);
void init_phc_random(void);
const uint8_t *init_setup(const uint8_t *adr);
const uint8_t *init_setup_mac(const uint8_t *adr);
//int env_chip_id_and_ticks(void);
void check_force_stop(void);
uint8_t *identified_eth_mac(void);
uint8_t *identify_eth_mac(const mac_t param);
//void dm9051_conf_spi(void);
int validate_macaddr(const uint8_t *adr);
void tx_pointer_timeout(uint32_t timeout_us);
void dm9051_imr_enab(void);
void dm9051_imr_disab(void);

/* Register and PHY helpers used by core modules. */
void dm9051_cspi_core_reset(void);
void dm9051_cspi_core_start1(void);
uint16_t dm9051_cspi_get_chipid(void);
uint16_t dm9051_cspi_get_status(void);
uint16_t dm9051_cspi_get_rwpa(void);
uint16_t dm9051_cspi_get_mrrl(void);
void dm9051_cspi_write_regs(uint8_t reg, const uint8_t *buf, uint16_t len);
void dm9051_cspi_read_regs(uint8_t reg, uint8_t *buf, uint16_t len);
void dm9051_cspi_soft_default(void);
uint16_t dm9051_cspi_phy_read(uint16_t reg);
void dm9051_cspi_phy_write(uint16_t reg, uint16_t value);
void dm9051_cspi_get_par(uint8_t *adr);
void dm9051_cspi_set_par(const uint8_t *adr);

/* RX/TX helpers and internal RX error reporting. */
void dm9051_cspi_disble_irq(void);
void dm9051_cspi_enable_irq(uint16_t *isr);
void dm9051_cspi_set_mar(void);
void dm9051_cspi_set_rcr(int force_rcr_all);
void dm9051_cspi_set_fcr(void);
void dm9051_cspi_set_recv(void);
void dm9051_cspi_set_tier1_reset(uint8_t flg);
uint8_t dm9051_cspi_read_rxb(void);
int dm9051_cspi_rx_ready(void);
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

int dm9051_rx_error_take(struct dm9051_rx_error *error);
uint16_t dm9051_cspi_rx_head(void);
uint16_t dm9051_cspi_rx_read(uint8_t *buff, uint16_t rx_len);
void dm9051_read_rx_pointers(uint16_t *rwpa_wt, uint16_t *mdra_rd);
uint16_t dm9051_cspi_tx_len(uint16_t len);
uint16_t dm9051_cspi_tx_packet_len(uint16_t len);
void dm9051_cspi_tx_write(uint8_t *buf, uint16_t len);
uint16_t env_evaluate_rxb(uint8_t rxb);
uint16_t env_evaluate_rxb_zero(uint8_t rxbyte);
int rx_pointers_equ(uint16_t dummy_rwpa, uint16_t rd_now);
uint16_t rx_head_takelen(uint8_t *receivedata);
uint8_t hw_env_rx_ready(void);
uint8_t hw_env_diff_rxptr(void);
uint8_t hw_env_isr_rt(uint16_t *p_isr);
int rx_monitor_drain(void);
void tx_compl_timeout(uint8_t tcr_wr, uint32_t timeout_us);
void dm9051_isr_enab(uint16_t *isr);
int dump_data(const uint8_t *packet_data, uint16_t packet_len);
uint16_t toolbox_rx(uint8_t *buf);

#define DRVBUF_POOL_BUFSIZE        (1514 + 4)
#define TX_CM_HEADLEN              4
#define TIMES_TO_RST               10
#define PHY_ADV_REG                (0x04)
#define DM9051_PHY                 (0x40)
#define DM9051_PKT_RDY             (0x01)
#define DM9051_RX_BREAK(expression, handler) \
	do { \
		if ((expression)) { \
			handler; \
		} \
	} while (0)
#define NEQ_TIMES_RXPTR_HINT_TO_RST  3
#define BOUND_CONF_BIT             MBNDRY_BYTE
#define BUS_SETUP1(f)
#define BUS_OPS1(f, bf, l)
#define SET_RCR()                  dm9051_cspi_set_rcr(dm9051_inf->force_rcr_all)
#define SET_RCR_ALL()              dm9051_cspi_set_rcr(FORCE_RCR_ALL_ON)
#define SET_TXPL(l)                dm9051_cspi_tx_len(l)
#define PAD_LEN(len)               len

#endif
