#ifndef DM9051_H
#define DM9051_H

/* Public DM9051 API for network adapters and applications. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DM9051_VID              0x0A46UL
#define DM9051_PID              0x9051UL
#define DM9058_VID              0x0A46UL
#define DM9058_PID              0x9058UL
#define DM9000_VID              0x0A46UL
#define DM9000_PID              0x9000UL
#define DM9006_VID              0x0A46UL
#define DM9006_PID              0x9006UL

/* Device identity and configuration. */
char *dm9051_info(void);
const char *dm9051_transport_info(void);
void dm9051_spi_speed_conf(void);
int dm9051_conf(void);
uint32_t dm9051_spi_busclk(void);
uint32_t dm9051_spi_divclk(void);
void dm9051_spi_speed_print(void);

/* Device lifecycle and Ethernet frame I/O. */
//void dm9051_ticks_reset_init(void);
//int dm9051_ticks_candi_generation(void); //org: dm9051_ticks_check
uint16_t dm9051_probe(void);
void dm9051_force_stop(void);
void dm9051_phc_start_clock(void);
const uint8_t *dm9051_init(const uint8_t *adr);
const uint8_t *dm9051_setup_mac(const uint8_t *adr);
/* Deprecated alias of dm9051_setup_mac(); generates no random MAC. */
const uint8_t *dm9051_setup_random(const uint8_t *adr);
uint16_t dm9051_rx(uint8_t *buf);
void dm9051_tx(uint8_t *buf, uint16_t len);

/* Address, link, PHY, interrupt, and optional diagnostics APIs. */
void dm9051_igmp_ctrl(const uint32_t group, int op_action);
int dm9051_set_mac(const uint8_t *mac);
int dm9051_get_mac(uint8_t *mac);
int dm9051_rx_rdy_reg(void);
uint16_t dm9051_status(void);
/* NSR_LINKST in the upper byte returned by dm9051_status(). */
#define DM9051_STATUS_LINK_UP_MASK (1U << 14)
void dm9051_phy_write(uint16_t reg, uint16_t value);
int dm9051_interrupt_get(void);
void dm9051_interrupt_reset(void);
void dm9051_interrupt_mask(void);
void dm9051_interrupt_line_enable(void);
uint8_t dm9051_tier1_reset(void);

/* PHC / PTP (merged from dm9051_phc.h in Phase 7). */
struct ptptime_t {
	int32_t tv_sec;
	int32_t tv_nsec;
};
void phc_ptptime_gettime(struct ptptime_t *timestamp);
/* phc_ptptime_settime() is not implemented; declaration removed in Phase 4. */
void phc_start_clock(void);

#ifdef __cplusplus
}
#endif

#endif
