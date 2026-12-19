/* define to prevent recursive inclusion -------------------------------------*/
#ifndef __DM9051_H
#define __DM9051_H

#ifdef __cplusplus
extern "C" {
#endif
#include <stdio.h>
#include <stdbool.h>

/* =========================================================================
 * Chip Identification
 * ========================================================================= */
#define DM9051_VID              0x0A46UL
#define DM9051_PID              0x9051UL
#define DM9058_VID              0x0A46UL
#define DM9058_PID              0x9058UL
#define DM9000_VID              0x0A46UL
#define DM9000_PID              0x9000UL
#define DM9006_VID              0x0A46UL
#define DM9006_PID              0x9006UL

/* =========================================================================
 * Core API
 * ========================================================================= */
int dm9051_conf(void);
const uint8_t *dm9051_init(const uint8_t *adr);
uint16_t dm9051_rx(uint8_t *buf);
void dm9051_tx(uint8_t *buf, uint16_t len);
uint16_t dm9051_status(void);
uint16_t dm9051_link_update(void);
uint16_t dm9_get_chipid(void);
void dm9051_igmp_ctrl(const uint32_t group, int op_action);
void dm9051_rx_rcr_all(void);
void dm9051_read_regs_info(uint8_t *stat);

/* =========================================================================
 * HAL Info & Interrupt
 * ========================================================================= */
char *hal_get_dm9051_date(void);
char *hal_get_dm9051_release_num(void);
int hal_active_interrupt_mode(void);
const char *hal_active_interrupt_desc(void);
void dm9051_interrupt_set(uint32_t exint_line);
int dm9051_interrupt_get(void);
void dm9051_interrupt_reset(void);

/* =========================================================================
 * Boot-stage & Timing
 * ========================================================================= */
void tstamp_rxb_init(void);
//void tstamp_rxb_zero(void);
void ncr_compl_timeout(uint32_t timeout_ms);
void tx_pointer_timeout(uint32_t timeout_us);

/* =========================================================================
 * Debug / Diagnostic
 * ========================================================================= */

/**
 * @brief  Dump packet data for debug logging.
 *         Call as dump_data(NULL, 0) to reset the internal counter.
 * @param  packet_data  Pointer to packet buffer (NULL to reset)
 * @param  packet_len   Length of packet data (0 to reset)
 * @return 1 if dump was printed, 0 if suppressed by log limit
 */
int dump_data(const uint8_t *packet_data, uint16_t packet_len);

#ifdef __cplusplus
}
#endif

#endif /* __DM9051_H */
