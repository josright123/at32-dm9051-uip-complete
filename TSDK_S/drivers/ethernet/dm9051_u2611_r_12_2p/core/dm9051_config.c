/**
 *******************************************************************************
 * @file    dm9051_config.c
 * @brief   DM9051 user policy and customization points.
 *
 * @details Chip behavior lives in dm9051.c. This file only holds the
 *          policy instance defaults and internal services for
 *          dm9051.c only (version/mode queries, DM9051_LOG stub).
 *          Applications call the public API in dm9051.h instead.
 *          Edit the PLUG_* and DM9051_CFG_* switches in
 *          dm9051_config.h to adapt the driver to a board.
 *
 * @author  Joseph CHANG
 * @copyright (c) 2023-2026 Davicom Semiconductor, Inc.
 *******************************************************************************
 */
#include <stdarg.h>
#include <stdio.h>
#include "dm9051_config.h"

/* Policy instance: the single source of board policy.
 * dm9051.c reads fields directly as dm9051_policy.<field>; const puts it
 * in .rodata and lets the compiler fold the values at each use site. */
const dm9051_policy_t dm9051_policy = {
	.tx_checksuming = DM9051_CFG_TX_CHECKSUM,
	.rx_checksuming = DM9051_CFG_RX_CHECKSUM,
	.force_flow_control = DM9051_CFG_FORCE_FLOW_CONTROL,
	.force_rcr_all = DM9051_CFG_FORCE_RCR_ALL,
	.force_stop_if_dm9051_not_found = DM9051_CFG_FORCE_STOP_NOT_FOUND,
};

/* ------------------------------------------------------------------ */
/* Version queries (internal: dm9051.c only)                                   */
/* ------------------------------------------------------------------ */
char *internal_get_dm9051_date(void)
{
	return DM9051_SUPPORT_DATE;
}

char *internal_get_dm9051_release_num(void)
{
	return DM9051_RELEASE_NUM;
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
/* Logging hook: PLUG_DM9051_LOG = 1 prints to stdout; 0 is silent.    */
/* ------------------------------------------------------------------ */
void DM9051_LOG(const char *format, ...)
{
#if PLUG_DM9051_LOG
	char log_buf[256];
	va_list args;
	int len, k;

	va_start(args, format);
	len = vsnprintf(log_buf, sizeof(log_buf), format, args);
	va_end(args);

	if (len > (int)sizeof(log_buf) - 1)
		len = (int)sizeof(log_buf) - 1;
	for (k = 0; k < len; k++)
		fputc(log_buf[k], stdout);
	//or
	//hal_uart_at_trans_write(at_tmpstr, txlen);
#else
	(void)format;
#endif
}
