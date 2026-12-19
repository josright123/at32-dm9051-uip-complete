/**
  **************************************************************************
  * @file     net_runtime_loop.c
  * @version  v1.0
  * @date     2026-09-10
  * @brief    READY-phase runtime loop split from main_control.c
  **************************************************************************
  */
#include "developer_conf.h"
#include "atcommand.h"
#include "net_port_uip_boundary.h"
#include "etherbridge.h"
#include "uip_keepalive.h"
#include "dm9051_config.h"

/* READY phase is the only point where live traffic processing is allowed.
 * All other states are handled by project_net_loop; skip silently here.
 */
void project_ready_loop(void)
{
	if (g_net_state != NET_STATE_READY)
		return;

//	u2eth_rx_pop_pending();
	if (link_down_poll())
		return;
#if defined(DMPLUG_SIMULATE_POLL) || !defined(DMPLUG_INT)
	netdev_process_rx_poll_simu(); ............................. dmv lmvs............
#else
	netdev_process_rx_new();  /* AS INT/Polling... */
#endif
	netdev_process_timers();
	if ((atcmd_flag & ATCMD_FLAG_TRANS_DATA) && on_trans_out_mode()) {
		netdev_flush_tx_app();
	}
	bridge_init();
	uip_keepalive_poll(); /* keepalive checks run after RX/periodic processing, when uip_buf is free */
//	at_cmdProcess();
//	atcmd_handle_deferred_reset();
}

