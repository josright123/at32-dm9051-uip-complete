/**
 *******************************************************************************
 * @file    dm9051_config.c
 * @brief   DM9051 user policy and customization points
 *
 * @details Chip behavior lives in dm9051.c. This file only holds the
 *          policy instance defaults, version strings, interrupt mode
 *          queries, and the DM9051_LOG stub for the user to fill in.
 *          Edit the defaults below (and PLUG_* switches in
 *          dm9051_config.h) to adapt the driver to a board.
 *
 * @author  Joseph CHANG
 * @copyright (c) 2023-2026 Davicom Semiconductor, Inc.
 *******************************************************************************
 */
#include <stdarg.h>
#include "dm9051_config.h"

typedef enum {
	DM9051_REV = 0,
	DM9051A_REV = 1
} Rev_Type;

/* Policy instance defaults. */
static const instance_data_t dm9051_def_inf = {
	.tx_checksuming = DEFAULT_TX_CHECKSUM_ON,
	.rx_checksuming = DEFAULT_RX_CHECKSUM_OFF,
	.force_mode_10m = FORCE_MODE_10M_OFF,
	.force_flow_control = FORCE_FLOW_CONTROL_ON,
	.force_rcr_all = FORCE_RCR_ALL_OFF,
	.force_stop_if_dm9051_not_found = FORCE_STOP_IF_DM9051_NOT_FOUND_ON,
	.tapdev = DM9051_REV,
};

const struct instance_data *dm9051_inf = &dm9051_def_inf;

/* Version strings (defined in dm9051_config.h). */
char *internal_get_dm9051_date(void)
{
	return dm9051_support_date;
}

char *internal_get_dm9051_release_num(void)
{
	return dm9051_release_num;
}

int dm9051_is_dm9051a(void)
{
#if defined(DMPLUG_DM9051A)
	return 1;
#else
	return dm9051_inf->tapdev == DM9051A_REV;
#endif
}

const char *internal_active_interrupt_desc(void)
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

int internal_active_interrupt_mode(void)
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

/* Logging hook: fill in with printf/UART output if driver logs are wanted. */
void DM9051_LOG(const char *format, ...)
{
	(void)format;
}
