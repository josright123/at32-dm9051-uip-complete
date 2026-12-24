/**
 *******************************************************************************
 * @file    dm9051_config.c
 * @brief   DM9051 user policy and customization points.
 *
 * @details Chip behavior lives in dm9051.c. This file only holds the
 *          policy instance defaults and internal services for
 *          dm9051.c only (version/mode queries, DM9051_LOG stub).
 *          Applications call the public API in dm9051.h instead.
 *          Edit the policy selection block below (and the PLUG_*
 *          switches in dm9051_config.h) to adapt the driver to a board.
 *
 * @author  Joseph CHANG
 * @copyright (c) 2023-2026 Davicom Semiconductor, Inc.
 *******************************************************************************
 */
#include <stdarg.h>
#include "dm9051_config.h"

/* ------------------------------------------------------------------ */
/* Policy selection: change this block only.                           */
/* Each item may also be overridden from the project preprocessor      */
/* settings; the defaults below match the reference configuration.     */
/* ------------------------------------------------------------------ */
#ifndef DM9051_CFG_TX_CHECKSUM
#define DM9051_CFG_TX_CHECKSUM          DEFAULT_TX_CHECKSUM_ON
#endif
#ifndef DM9051_CFG_RX_CHECKSUM
#define DM9051_CFG_RX_CHECKSUM          DEFAULT_RX_CHECKSUM_OFF
#endif
#ifndef DM9051_CFG_FORCE_MODE_10M
#define DM9051_CFG_FORCE_MODE_10M       FORCE_MODE_10M_OFF
#endif
#ifndef DM9051_CFG_FORCE_FLOW_CONTROL
#define DM9051_CFG_FORCE_FLOW_CONTROL   FORCE_FLOW_CONTROL_ON
#endif
#ifndef DM9051_CFG_FORCE_RCR_ALL
#define DM9051_CFG_FORCE_RCR_ALL        FORCE_RCR_ALL_OFF
#endif
#ifndef DM9051_CFG_FORCE_STOP_NOT_FOUND
#define DM9051_CFG_FORCE_STOP_NOT_FOUND FORCE_STOP_IF_DM9051_NOT_FOUND_ON
#endif

/* Policy instance: the single source of board policy.
 * dm9051.c reads fields directly as dm9051_policy.<field>; const puts it
 * in .rodata and lets the compiler fold the values at each use site. */
const dm9051_policy_t dm9051_policy = {
	.tx_checksuming = DM9051_CFG_TX_CHECKSUM,
	.rx_checksuming = DM9051_CFG_RX_CHECKSUM,
	.force_mode_10m = DM9051_CFG_FORCE_MODE_10M,
	.force_flow_control = DM9051_CFG_FORCE_FLOW_CONTROL,
	.force_rcr_all = DM9051_CFG_FORCE_RCR_ALL,
	.force_stop_if_dm9051_not_found = DM9051_CFG_FORCE_STOP_NOT_FOUND,
};

/* ------------------------------------------------------------------ */
/* Version queries (internal: dm9051.c only)                                   */
/* ------------------------------------------------------------------ */
char *internal_get_dm9051_date(void)
{
	return dm9051_support_date;
}

char *internal_get_dm9051_release_num(void)
{
	return dm9051_release_num;
}

/* ------------------------------------------------------------------ */
/* Interrupt mode queries (internal: dm9051.c only)        */
/* ------------------------------------------------------------------ */
const char *internal_active_interrupt_desc(void)
{
#if PLUG_ENABLE_INT
# if PLUG_INT_CLKOUT
	return "INT CLKOUT";
# else
	return "INT";
# endif
#else
	return "POL";
#endif
}

int internal_active_interrupt_mode(void)
{
#if PLUG_ENABLE_INT
# if PLUG_INT_CLKOUT
	return INPUT_MODE_INTERRUPT_CLKOUT;
# else
	return INPUT_MODE_INTERRUPT;
# endif
#else
	return INPUT_MODE_POLL;
#endif
}

/* ------------------------------------------------------------------ */
/* Logging hook: fill in with printf/UART output if logs are wanted.   */
/* Empty by default, so driver logs produce no output.                 */
/* ------------------------------------------------------------------ */
void DM9051_LOG(const char *format, ...)
{
	(void)format;
}
