#ifndef DM9051_INTERNAL_H
#define DM9051_INTERNAL_H

/* Cross-translation-unit interface inside the DM9051 driver only.
 * Core-private helpers are static in dm9051.c (Phase 3) and are not
 * declared here. Applications include dm9051.h, not this header. */

#include "dm9051_config.h"
#include "dm9051_registers.h"
#include "dm9051_hal.h"

/* Instance configuration defined in dm9051_config.c. */
extern const struct instance_data *dm9051_inf;

/* Defined in dm9051.c, used by dm9051_config.c. */
void dm9051_cspi_phy_write(uint16_t reg, uint16_t value);

/* Defined in dm9051_config.c, used by dm9051.c and in-tree helpers. */
void dm9051_cspi_soft_default(void);
void dm9051_cspi_set_recv(void);
void dm9051_cspi_set_mar(void);
void dm9051_cspi_set_rcr(int force_rcr_all);
void dm9051_cspi_set_fcr(void);
void dm9051_cspi_disable_irq(void);
void dm9051_cspi_enable_irq(uint16_t *isr);
void dm9051_imr_enab(void);
void dm9051_imr_disab(void);
void dm9051_isr_enab(uint16_t *isr);
uint16_t dm9051_cspi_phy_read(uint16_t reg);

/* Diagnostics helpers defined in dm9051.c, kept external for in-tree
 * test/diagnostic code (no in-core caller). */
void tx_pointer_timeout(uint32_t timeout_us);
uint16_t env_evaluate_rxb(uint8_t rxb);
uint16_t env_evaluate_rxb_zero(uint8_t rxbyte);
uint8_t hw_env_rx_ready(void);
uint8_t hw_env_diff_rxptr(void);
uint8_t hw_env_isr_rt(uint16_t *p_isr);

/* Shared macros used by dm9051_config.c. */
#define PHY_ADV_REG                (0x04)
#define BOUND_CONF_BIT             MBNDRY_BYTE
#define SET_RCR()                  dm9051_cspi_set_rcr(dm9051_inf->force_rcr_all)
#define SET_RCR_ALL()              dm9051_cspi_set_rcr(FORCE_RCR_ALL_ON)

#endif
